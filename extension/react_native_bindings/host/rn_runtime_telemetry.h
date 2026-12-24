#pragma once

#include "core/variant/variant.h"

#include <atomic>
#include <cstdint>

namespace facebook::react {
class TransactionTelemetry;
} // namespace facebook::react

// Durations of one kind of work. The JS thread and the main thread both
// record, so every field is atomic.
struct RNDurationTotals {
	std::atomic<uint64_t> count = 0;
	std::atomic<uint64_t> total_usec = 0;
	// The longest duration since the last take_max().
	std::atomic<uint64_t> max_usec = 0;

	void record(uint64_t p_usec);
	uint64_t take_max();
	Dictionary take_stats();
};

// What one runtime spends its frames on, for get_service_stats(), the
// Performance monitors and the performance budgets.
struct RNRuntimeTelemetry {
	RNDurationTotals commit;
	RNDurationTotals layout;
	RNDurationTotals mount;
	RNDurationTotals main_thread_drain;
	RNDurationTotals sync_call_wait;
	// The time frames spend blocked waiting for React work they started.
	RNDurationTotals frame_wait;
	std::atomic<uint64_t> frame_waits_expired = 0;
	std::atomic<uint64_t> text_shapes = 0;
	std::atomic<uint64_t> rich_text_measures = 0;
	std::atomic<uint64_t> pointer_events = 0;
	// Scene changes converted for JavaScript.
	std::atomic<uint64_t> scene_conversions = 0;

	void record(const facebook::react::TransactionTelemetry &p_transaction);
	void record_frame_wait(uint64_t p_usec, bool p_settled);
	Dictionary take_stats();
};
