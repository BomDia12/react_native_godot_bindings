#pragma once

#include <cstdint>

// Whether JavaScript has work, and when it first went idle after RNJSThread::mark().
struct RNJSActivity {
	bool idle = true;
	uint64_t busy_since_usec = 0;
	uint64_t idle_since_usec = 0;
	// 0 until JavaScript goes idle after the last mark().
	uint64_t idle_after_mark_usec = 0;
	// The main-thread queue's sync_queued_usec() at that moment.
	uint64_t sync_queued_at_idle_usec = 0;
};
