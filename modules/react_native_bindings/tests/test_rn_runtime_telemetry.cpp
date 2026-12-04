#include "../host/rn_runtime_telemetry.h"
#include "support/rn_upstream_test_macros.h"

#include <react/renderer/telemetry/TransactionTelemetry.h>

namespace TestRNRuntimeTelemetry {

using namespace facebook::react;

TEST_CASE("[ReactNativeBindings][Telemetry] duration totals sum, count and reset their maximum") {
	RNDurationTotals totals;
	totals.record(30);
	totals.record(120);
	totals.record(50);
	CHECK(totals.count == 3);
	CHECK(totals.total_usec == 200);
	CHECK(totals.take_max() == 120);
	CHECK(totals.take_max() == 0);
	totals.record(10);
	const Dictionary stats = totals.take_stats();
	CHECK(int64_t(stats["count"]) == 4);
	CHECK(int64_t(stats["total_usec"]) == 210);
	CHECK(int64_t(stats["max_usec"]) == 10);
}

TEST_CASE("[ReactNativeBindings][Telemetry] a transaction's commit, layout and mount times are recorded") {
	TelemetryTimePoint now{};
	TransactionTelemetry transaction([&now] { return now; });
	transaction.willCommit();
	transaction.willLayout();
	now += std::chrono::microseconds(400);
	transaction.didLayout();
	now += std::chrono::microseconds(100);
	transaction.didCommit();
	transaction.willMount();
	now += std::chrono::microseconds(250);
	transaction.didMount();

	RNRuntimeTelemetry telemetry;
	telemetry.record(transaction);
	CHECK(telemetry.commit.total_usec == 500);
	CHECK(telemetry.layout.total_usec == 400);
	CHECK(telemetry.mount.total_usec == 250);
	CHECK(telemetry.mount.count == 1);
	const Dictionary stats = telemetry.take_stats();
	CHECK(int64_t(Dictionary(stats["mount"])["max_usec"]) == 250);
}

TEST_CASE("[ReactNativeBindings][Telemetry] frame waits record their blocked time and count the ones that expired") {
	RNRuntimeTelemetry telemetry;
	telemetry.record_frame_wait(300, true);
	telemetry.record_frame_wait(100, true);
	telemetry.record_frame_wait(900, false);
	const Dictionary stats = telemetry.take_stats();
	const Dictionary wait = stats["frame_wait"];
	CHECK(int64_t(wait["count"]) == 3);
	CHECK(int64_t(wait["total_usec"]) == 1300);
	CHECK(int64_t(wait["max_usec"]) == 900);
	CHECK(int64_t(stats["frame_waits_expired"]) == 1);
}

} // namespace TestRNRuntimeTelemetry

void rn_force_link_runtime_telemetry_tests() {}
