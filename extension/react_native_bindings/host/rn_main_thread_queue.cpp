#include "rn_main_thread_queue.h"

#include "../godot_compat.h"
#include "rn_runtime_telemetry.h"

#include "core/error/error_macros.h"
#include "core/profiling/profiling.h"
#include "core/variant/variant.h"

#include <algorithm>
#include <chrono>

namespace {

// A sync call blocks JS until the main thread answers, so a loop of them would
// otherwise get one answer per frame. The main thread briefly waits for the next
// one, never for longer than the budget.
constexpr std::chrono::microseconds NEXT_SYNC_CALL_WAIT(200);
constexpr std::chrono::milliseconds SYNC_CALLS_BUDGET(4);

uint64_t microseconds_since(std::chrono::steady_clock::time_point p_start) {
	return uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - p_start).count());
}

// Tasks read JavaScript values with accessors that throw, and nothing above the
// queue catches them.
bool run_task(const std::function<void()> &p_work) {
	try {
		p_work();
		return true;
	} catch (const std::exception &error) {
		ERR_PRINT(vformat("A React Native main-thread task failed: %s", error.what()));
		return false;
	}
}

} // namespace

RNMainThreadQueue::RNMainThreadQueue() :
		main_thread(std::this_thread::get_id()) {
}

void RNMainThreadQueue::post(std::function<void()> p_work) {
	std::lock_guard lock(mutex);
	if (closed) {
		return;
	}
	tasks.push_back({ std::move(p_work), nullptr, {} });
	task_added.notify_one();
}

void RNMainThreadQueue::post_next_frame(std::function<void()> p_work) {
	std::lock_guard lock(mutex);
	if (!closed) {
		next_frame.push_back({ std::move(p_work), nullptr, {} });
	}
}

bool RNMainThreadQueue::run_sync(std::function<void()> p_work) {
	if (is_main_thread()) {
		return !is_closed() && run_task(p_work);
	}
	auto completion = std::make_shared<std::promise<bool>>();
	std::future<bool> completed = completion->get_future();
	const auto queued = std::chrono::steady_clock::now();
	{
		std::lock_guard lock(mutex);
		if (closed) {
			return false;
		}
		tasks.push_back({ std::move(p_work), completion, queued });
		task_added.notify_one();
	}
	const bool ran = completed.get();
	if (telemetry) {
		telemetry->sync_call_wait.record(microseconds_since(queued));
	}
	return ran;
}

bool RNMainThreadQueue::run_queued() {
	std::deque<Task> pending;
	{
		std::lock_guard lock(mutex);
		pending.swap(tasks);
	}
	bool answered_sync_call = false;
	for (Task &task : pending) {
		if (task.completion) {
			sync_queued.fetch_add(microseconds_since(task.queued));
		}
		const bool ran = !is_closed() && run_task(task.work);
		if (task.completion) {
			task.completion->set_value(ran);
			answered_sync_call = true;
		}
	}
	return answered_sync_call;
}

void RNMainThreadQueue::drain() {
	GodotProfileZone("RNMainThreadQueue::drain");
	const auto started = std::chrono::steady_clock::now();
	const auto deadline = started + SYNC_CALLS_BUDGET;
	{
		std::lock_guard lock(mutex);
		std::move(next_frame.begin(), next_frame.end(), std::back_inserter(tasks));
		next_frame.clear();
	}
	while (run_queued()) {
		const auto wait_until = std::min(std::chrono::steady_clock::now() + NEXT_SYNC_CALL_WAIT, deadline);
		std::unique_lock lock(mutex);
		if (!task_added.wait_until(lock, wait_until, [this] { return closed || !tasks.empty(); }) || closed) {
			break;
		}
	}
	if (telemetry) {
		telemetry->main_thread_drain.record(microseconds_since(started));
	}
}

void RNMainThreadQueue::wait(std::chrono::steady_clock::time_point p_deadline) {
	std::unique_lock lock(mutex);
	task_added.wait_until(lock, p_deadline, [this] { return closed || woken || !tasks.empty(); });
	woken = false;
}

void RNMainThreadQueue::wake() {
	std::lock_guard lock(mutex);
	woken = true;
	task_added.notify_all();
}

void RNMainThreadQueue::close() {
	std::lock_guard lock(mutex);
	closed = true;
	for (Task &task : tasks) {
		if (task.completion) {
			task.completion->set_value(false);
		}
	}
	tasks.clear();
	next_frame.clear();
	task_added.notify_all();
}

size_t RNMainThreadQueue::size() const {
	std::lock_guard lock(mutex);
	return tasks.size();
}

bool RNMainThreadQueue::is_closed() const {
	std::lock_guard lock(mutex);
	return closed;
}
