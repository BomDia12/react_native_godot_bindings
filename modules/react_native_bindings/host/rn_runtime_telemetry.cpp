#include "rn_runtime_telemetry.h"

#include <react/renderer/telemetry/TransactionTelemetry.h>

#include <chrono>

using namespace facebook::react;

namespace {

uint64_t microseconds_between(TelemetryTimePoint p_start, TelemetryTimePoint p_end) {
	return uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(p_end - p_start).count());
}

} // namespace

void RNDurationTotals::record(uint64_t p_usec) {
	count.fetch_add(1, std::memory_order_relaxed);
	total_usec.fetch_add(p_usec, std::memory_order_relaxed);
	uint64_t longest = max_usec.load(std::memory_order_relaxed);
	while (p_usec > longest && !max_usec.compare_exchange_weak(longest, p_usec, std::memory_order_relaxed)) {
	}
}

uint64_t RNDurationTotals::take_max() {
	return max_usec.exchange(0, std::memory_order_relaxed);
}

Dictionary RNDurationTotals::take_stats() {
	Dictionary stats;
	stats["count"] = int64_t(count.load(std::memory_order_relaxed));
	stats["total_usec"] = int64_t(total_usec.load(std::memory_order_relaxed));
	stats["max_usec"] = int64_t(take_max());
	return stats;
}

void RNRuntimeTelemetry::record(const TransactionTelemetry &p_transaction) {
	commit.record(microseconds_between(p_transaction.getCommitStartTime(), p_transaction.getCommitEndTime()));
	layout.record(microseconds_between(p_transaction.getLayoutStartTime(), p_transaction.getLayoutEndTime()));
	mount.record(microseconds_between(p_transaction.getMountStartTime(), p_transaction.getMountEndTime()));
}

void RNRuntimeTelemetry::record_frame_wait(uint64_t p_usec, bool p_settled) {
	frame_wait.record(p_usec);
	if (!p_settled) {
		frame_waits_expired.fetch_add(1, std::memory_order_relaxed);
	}
}

Dictionary RNRuntimeTelemetry::take_stats() {
	Dictionary stats;
	stats["commit"] = commit.take_stats();
	stats["layout"] = layout.take_stats();
	stats["mount"] = mount.take_stats();
	stats["main_thread_drain"] = main_thread_drain.take_stats();
	stats["sync_call_wait"] = sync_call_wait.take_stats();
	stats["frame_wait"] = frame_wait.take_stats();
	stats["frame_waits_expired"] = int64_t(frame_waits_expired.load(std::memory_order_relaxed));
	stats["text_shapes"] = int64_t(text_shapes.load(std::memory_order_relaxed));
	stats["rich_text_measures"] = int64_t(rich_text_measures.load(std::memory_order_relaxed));
	stats["pointer_events"] = int64_t(pointer_events.load(std::memory_order_relaxed));
	stats["scene_conversions"] = int64_t(scene_conversions.load(std::memory_order_relaxed));
	return stats;
}
