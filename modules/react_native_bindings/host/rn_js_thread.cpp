#include "rn_js_thread.h"

#include "rn_main_thread_queue.h"

RNJSThread::RNJSThread(std::shared_ptr<RNMainThreadQueue> p_main_thread) :
		main_thread(std::move(p_main_thread)) {
}

// The token is released when the runnable is destroyed, whether it ran or the
// thread discarded it on quit, so the count can't get stuck.
std::function<void()> RNJSThread::_counted(std::function<void()> &&p_runnable) {
	pending.fetch_add(1);
	std::shared_ptr<void> token(nullptr, [this](void *) {
		if (pending.fetch_sub(1) == 1) {
			main_thread->wake();
		}
	});
	return [token = std::move(token), runnable = std::move(p_runnable)] { runnable(); };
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
