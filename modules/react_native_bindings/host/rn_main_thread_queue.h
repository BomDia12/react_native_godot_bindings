#pragma once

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
	};

	mutable std::mutex mutex;
	std::condition_variable task_added;
	std::deque<Task> tasks;
	std::thread::id main_thread;
	bool closed = false;
	bool woken = false;
	std::shared_ptr<RNRuntimeTelemetry> telemetry;

public:
	RNMainThreadQueue();

	bool is_main_thread() const { return std::this_thread::get_id() == main_thread; }
	void post(std::function<void()> p_work);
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
	// Set before any other thread uses the queue.
	void set_telemetry(std::shared_ptr<RNRuntimeTelemetry> p_telemetry) { telemetry = std::move(p_telemetry); }
};
