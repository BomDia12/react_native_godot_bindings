#include "rn_js_thread.h"

#include "../rn_godot.h"
#include "rn_main_thread_queue.h"

#include <godot_cpp/classes/time.hpp>

RNJSThread::RNJSThread(std::shared_ptr<RNMainThreadQueue> p_main_thread) :
		main_thread(std::move(p_main_thread)) {
}

// The token is released when the runnable is destroyed, whether it ran or the
// thread discarded it on quit, so the count can't get stuck.
std::function<void()> RNJSThread::_counted(std::function<void()> &&p_runnable) {
	{
		std::lock_guard lock(mutex);
		if (pending++ == 0) {
			activity.idle = false;
			activity.busy_since_usec = Time::get_singleton()->get_ticks_usec();
		}
	}
	std::shared_ptr<void> token(nullptr, [this](void *) { _finished(); });
	return [token = std::move(token), runnable = std::move(p_runnable)] { runnable(); };
}

void RNJSThread::_finished() {
	{
		std::lock_guard lock(mutex);
		if (--pending > 0) {
			return;
		}
		activity.idle = true;
		activity.idle_since_usec = Time::get_singleton()->get_ticks_usec();
		if (marked) {
			marked = false;
			activity.idle_after_mark_usec = activity.idle_since_usec;
			activity.sync_queued_at_idle_usec = main_thread->sync_queued_usec();
		}
	}
	main_thread->wake();
}

RNJSActivity RNJSThread::get_activity() const {
	std::lock_guard lock(mutex);
	return activity;
}

void RNJSThread::mark() {
	std::lock_guard lock(mutex);
	marked = !activity.idle;
	activity.idle_after_mark_usec = activity.idle ? activity.idle_since_usec : 0;
	activity.sync_queued_at_idle_usec = activity.idle ? main_thread->sync_queued_usec() : 0;
}

void RNJSThread::runOnQueue(std::function<void()> &&p_runnable) {
	thread.runAsync(_counted(std::move(p_runnable)));
}

void RNJSThread::runOnQueueSync(std::function<void()> &&p_runnable) {
	if (thread.isOnThread()) {
		p_runnable();
	} else {
		thread.runSync(_counted(std::move(p_runnable)));
	}
}

void RNJSThread::quitSynchronous() {
	thread.quit();
}
