#pragma once

#include <cxxreact/MessageQueueThread.h>
#include <react/threading/TaskDispatchThread.h>

#include <atomic>
#include <cstdint>
#include <memory>

class RNMainThreadQueue;

// The JavaScript thread's queue, which tells the main thread when it runs dry.
// Everything JavaScript runs, timers and microtasks included, runs inside a
// posted runnable, so a thread with nothing posted is idle.
class RNJSThread : public facebook::react::MessageQueueThread {
	std::atomic<uint64_t> pending = 0;
	std::shared_ptr<RNMainThreadQueue> main_thread;
	// Declared last, so it stops before the members its runnables use go away.
	facebook::react::TaskDispatchThread thread{ "ReactNativeJS" };

	std::function<void()> _counted(std::function<void()> &&p_runnable);

public:
	explicit RNJSThread(std::shared_ptr<RNMainThreadQueue> p_main_thread);
	void runOnQueue(std::function<void()> &&p_runnable) override;
	void runOnQueueSync(std::function<void()> &&p_runnable) override;
	void quitSynchronous() override;
	bool is_idle() const { return pending.load() == 0; }
};
