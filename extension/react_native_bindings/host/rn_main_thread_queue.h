#pragma once

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <thread>

struct RNRuntimeTelemetry;

class RNMainThreadQueue {
	struct Task {
		std::function<void()> work;
		std::shared_ptr<std::promise<bool>> completion;
		std::chrono::steady_clock::time_point queued;
	};

	mutable std::mutex mutex;
	std::condition_variable task_added;
	std::deque<Task> tasks;
	std::deque<Task> next_frame;
	std::thread::id main_thread;
	bool closed = false;
	bool woken = false;
	// Only the JS thread makes sync calls, so this is how long JavaScript waited for its turn.
	std::atomic<uint64_t> sync_queued = 0;
	std::shared_ptr<RNRuntimeTelemetry> telemetry;

public:
	RNMainThreadQueue();

	bool is_main_thread() const { return std::this_thread::get_id() == main_thread; }
	void post(std::function<void()> p_work);
	// Runs at the next drain. Work that repeats every frame would otherwise keep the queue from
	// emptying, which frames wait for.
	void post_next_frame(std::function<void()> p_work);
	bool run_sync(std::function<void()> p_work);
	// Runs the tasks queued so far, in order. Returns whether one was a sync call.
	bool run_queued();
	// Runs the queued tasks, then keeps answering a loop of sync calls for a while.
	void drain();
	// Returns when a task is queued, wake() was called since the last wait, or p_deadline passes.
	void wait(std::chrono::steady_clock::time_point p_deadline);
	void wake();
	void close();
	bool is_closed() const;
	size_t size() const;
	// The total time sync calls have spent queued before the main thread ran them.
	uint64_t sync_queued_usec() const { return sync_queued.load(); }
	// Set before any other thread uses the queue.
	void set_telemetry(std::shared_ptr<RNRuntimeTelemetry> p_telemetry) { telemetry = std::move(p_telemetry); }
};
