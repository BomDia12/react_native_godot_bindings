#pragma once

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
	size_t queued_sync_calls = 0;
	std::thread::id main_thread;
	bool closed = false;
	std::shared_ptr<RNRuntimeTelemetry> telemetry;

public:
	RNMainThreadQueue();

	bool is_main_thread() const { return std::this_thread::get_id() == main_thread; }
	void post(std::function<void()> p_work);
	bool run_sync(std::function<void()> p_work);
	void drain();
	// A synchronous call waits in the queue, so the JS thread waits too.
	bool has_sync_call() const;
	void close();
	bool is_closed() const;
	size_t size() const;
	// Set before any other thread uses the queue.
	void set_telemetry(std::shared_ptr<RNRuntimeTelemetry> p_telemetry) { telemetry = std::move(p_telemetry); }
};
