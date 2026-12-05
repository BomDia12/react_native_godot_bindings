#include "../host/rn_js_thread.h"
#include "../host/rn_main_thread_queue.h"
#include "support/rn_upstream_test_macros.h"

#include <atomic>
#include <chrono>
#include <future>
#include <thread>

namespace TestRNJSThread {

using namespace std::chrono;

// Whether the queue was woken since the last call, without waiting.
bool woken(RNMainThreadQueue &r_queue) {
	const auto started = steady_clock::now();
	r_queue.wait(started + milliseconds(50));
	return steady_clock::now() - started < milliseconds(40);
}

bool becomes_idle(const RNJSThread &p_thread, RNMainThreadQueue &r_queue) {
	const auto deadline = steady_clock::now() + seconds(5);
	while (!p_thread.is_idle() && steady_clock::now() < deadline) {
		r_queue.wait(deadline);
	}
	return p_thread.is_idle();
}

TEST_CASE("[ReactNativeBindings][JSThread] the thread is idle only once a runnable and the runnables it posted have run") {
	auto queue = std::make_shared<RNMainThreadQueue>();
	RNJSThread thread(queue);
	CHECK(thread.is_idle());
	std::promise<void> release;
	std::shared_future<void> released = release.get_future().share();
	std::atomic<bool> nested_ran = false;
	thread.runOnQueue([&] {
		released.wait();
		thread.runOnQueue([&] {
			std::this_thread::sleep_for(milliseconds(20));
			nested_ran = true;
		});
	});
	CHECK_FALSE(thread.is_idle());
	release.set_value();
	CHECK(becomes_idle(thread, *queue));
	CHECK(nested_ran);
	thread.quitSynchronous();
}

TEST_CASE("[ReactNativeBindings][JSThread] the main-thread queue is woken when the thread goes idle, not while it stays idle") {
	auto queue = std::make_shared<RNMainThreadQueue>();
	RNJSThread thread(queue);
	thread.runOnQueueSync([&] {
		thread.runOnQueue([] {});
		thread.runOnQueue([] {});
	});
	const auto deadline = steady_clock::now() + seconds(5);
	while (!thread.is_idle() && steady_clock::now() < deadline) {
		std::this_thread::sleep_for(milliseconds(1));
	}
	CHECK(woken(*queue));
	CHECK_FALSE(woken(*queue));
	thread.runOnQueueSync([] {});
	CHECK(woken(*queue));
	thread.quitSynchronous();
}

TEST_CASE("[ReactNativeBindings][JSThread] runnables discarded on quit leave the thread idle") {
	auto queue = std::make_shared<RNMainThreadQueue>();
	RNJSThread thread(queue);
	std::promise<void> release;
	std::shared_future<void> released = release.get_future().share();
	std::atomic<int> ran = 0;
	thread.runOnQueue([&] {
		released.wait();
		ran.fetch_add(1);
		thread.quitSynchronous();
	});
	thread.runOnQueue([&] { ran.fetch_add(1); });
	release.set_value();
	CHECK(becomes_idle(thread, *queue));
	thread.runOnQueue([&] { ran.fetch_add(1); });
	CHECK(ran == 1);
	CHECK(thread.is_idle());
}

TEST_CASE("[ReactNativeBindings][JSThread] activity reports when work began and when the thread first went idle after a mark") {
	auto queue = std::make_shared<RNMainThreadQueue>();
	RNJSThread thread(queue);
	std::promise<void> release;
	std::shared_future<void> released = release.get_future().share();
	thread.runOnQueue([&] { released.wait(); });
	const RNJSActivity busy = thread.get_activity();
	CHECK_FALSE(busy.idle);
	CHECK(busy.busy_since_usec > 0);
	thread.runOnQueue([] { std::this_thread::sleep_for(milliseconds(2)); });
	CHECK(thread.get_activity().busy_since_usec == busy.busy_since_usec);
	thread.mark();
	CHECK(thread.get_activity().idle_after_mark_usec == 0);
	release.set_value();
	CHECK(becomes_idle(thread, *queue));
	const RNJSActivity idle = thread.get_activity();
	CHECK(idle.idle_after_mark_usec == idle.idle_since_usec);
	CHECK(idle.idle_after_mark_usec >= busy.busy_since_usec + 2000);
	thread.runOnQueue([] { std::this_thread::sleep_for(milliseconds(2)); });
	CHECK(becomes_idle(thread, *queue));
	CHECK(thread.get_activity().idle_after_mark_usec == idle.idle_after_mark_usec);
	CHECK(thread.get_activity().idle_since_usec > idle.idle_since_usec);
	thread.quitSynchronous();
}

TEST_CASE("[ReactNativeBindings][JSThread] a mark on a busy thread takes the queue's sync time when the thread goes idle") {
	auto queue = std::make_shared<RNMainThreadQueue>();
	RNJSThread thread(queue);
	std::promise<void> release;
	std::shared_future<void> released = release.get_future().share();
	thread.runOnQueue([&] {
		released.wait();
		queue->run_sync([] {});
	});
	thread.mark();
	release.set_value();
	while (queue->size() == 0) {
		std::this_thread::yield();
	}
	std::this_thread::sleep_for(milliseconds(5));
	queue->run_queued();
	CHECK(becomes_idle(thread, *queue));
	const RNJSActivity idle = thread.get_activity();
	CHECK(idle.sync_queued_at_idle_usec == queue->sync_queued_usec());
	CHECK(idle.sync_queued_at_idle_usec >= 4000);
	thread.quitSynchronous();
}

TEST_CASE("[ReactNativeBindings][JSThread] a mark on an idle thread takes when it went idle and the queue's sync time") {
	auto queue = std::make_shared<RNMainThreadQueue>();
	RNJSThread thread(queue);
	thread.runOnQueueSync([] {});
	std::thread caller([&] { queue->run_sync([] {}); });
	while (queue->size() == 0) {
		std::this_thread::yield();
	}
	std::this_thread::sleep_for(milliseconds(5));
	queue->run_queued();
	caller.join();
	thread.mark();
	const RNJSActivity activity = thread.get_activity();
	CHECK(activity.idle_after_mark_usec == activity.idle_since_usec);
	CHECK(activity.idle_after_mark_usec > 0);
	CHECK(activity.sync_queued_at_idle_usec == queue->sync_queued_usec());
	CHECK(queue->sync_queued_usec() >= 4000);
	thread.quitSynchronous();
}

} // namespace TestRNJSThread

void rn_force_link_js_thread_tests() {}
