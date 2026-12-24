#pragma once

#include "rn_js_activity.h"

#include <cxxreact/MessageQueueThread.h>
#include <react/threading/TaskDispatchThread.h>

#include <cstdint>
#include <memory>
#include <mutex>

class RNMainThreadQueue;

// The JavaScript thread's queue, which tells the main thread when it runs dry.
// Everything JavaScript runs, timers and microtasks included, runs inside a
// posted runnable, so a thread with nothing posted is idle.
class RNJSThread : public facebook::react::MessageQueueThread {
	mutable std::mutex mutex;
	uint64_t pending = 0;
	bool marked = false;
	RNJSActivity activity;
	std::shared_ptr<RNMainThreadQueue> main_thread;
	// Declared last, so it stops before the members its runnables use go away.
	facebook::react::TaskDispatchThread thread{ "ReactNativeJS" };

	std::function<void()> _counted(std::function<void()> &&p_runnable);
	void _finished();

public:
	explicit RNJSThread(std::shared_ptr<RNMainThreadQueue> p_main_thread);
	void runOnQueue(std::function<void()> &&p_runnable) override;
	void runOnQueueSync(std::function<void()> &&p_runnable) override;
	void quitSynchronous() override;
	RNJSActivity get_activity() const;
	// Watches for the next time JavaScript goes idle. On an idle thread, that is when it went idle.
	void mark();
	bool is_idle() const { return get_activity().idle; }
};
