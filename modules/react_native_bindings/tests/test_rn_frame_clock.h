#pragma once

#include "../host/rn_frame_clock.h"

#include "scene/main/node.h"
#include "tests/test_macros.h"

namespace TestRNFrameClock {

int ticks_between(RNFrameClock &r_clock, double p_start_msec, double p_end_msec, double p_loop_msec, const RNFrameClock::Display &p_display) {
	int ticks = 0;
	for (double now = p_start_msec; now < p_end_msec; now += p_loop_msec) {
		ticks += r_clock.tick(uint64_t(now * 1000), p_display);
	}
	return ticks;
}

double average_rate(double p_loop_msec) {
	RNFrameClock clock;
	return ticks_between(clock, 0, 10000, p_loop_msec, { false, 60 }) / 10.0;
}

TEST_CASE("[ReactNativeBindings][FrameClock] only V-Sync that waits for the display presents every frame") {
	CHECK(RNFrameClock::presents(true, DisplayServerEnums::VSYNC_ENABLED));
	CHECK(RNFrameClock::presents(true, DisplayServerEnums::VSYNC_ADAPTIVE));
	CHECK_FALSE(RNFrameClock::presents(true, DisplayServerEnums::VSYNC_MAILBOX));
	CHECK_FALSE(RNFrameClock::presents(true, DisplayServerEnums::VSYNC_DISABLED));
	// Headless Godot cannot draw, whatever its V-Sync mode.
	CHECK_FALSE(RNFrameClock::presents(false, DisplayServerEnums::VSYNC_ENABLED));

	RNFrameClock clock;
	CHECK(ticks_between(clock, 0, 100, 1, { true, 60 }) == 100);
}

TEST_CASE("[ReactNativeBindings][FrameClock] an unknown refresh rate paces at 60 Hz") {
	CHECK(RNFrameClock::period_usec(0) == RNFrameClock::period_usec(60));
	CHECK(RNFrameClock::period_usec(-1) == RNFrameClock::period_usec(60));
	CHECK(RNFrameClock::period_usec(120) == 8333);
}

TEST_CASE("[ReactNativeBindings][FrameClock] an unpaced loop ticks at the refresh rate on average") {
	CHECK(Math::abs(average_rate(1) - 60) < 0.5);
	CHECK(Math::abs(average_rate(6.9) - 60) < 0.5);
	// A loop slower than the display ticks on every frame.
	CHECK(Math::abs(average_rate(20) - 50) < 0.5);
}

TEST_CASE("[ReactNativeBindings][FrameClock] a stall resynchronizes instead of catching up") {
	RNFrameClock clock;
	const RNFrameClock::Display display{ false, 60 };
	ticks_between(clock, 0, 1000, 6.9, display);
	CHECK(clock.tick(1500 * 1000, display));
	CHECK(ticks_between(clock, 1506.9, 1600, 6.9, display) <= 6);
}

TEST_CASE("[ReactNativeBindings][FrameClock] the target period follows a presented display, max_fps or the slower of both") {
	CHECK(RNFrameClock::target_period_usec({ true, 60 }, 0) == 16666);
	CHECK(RNFrameClock::target_period_usec({ false, 60 }, 20) == 50000);
	CHECK(RNFrameClock::target_period_usec({ true, 60 }, 20) == 50000);
	CHECK(RNFrameClock::target_period_usec({ true, 60 }, 240) == 16666);
	CHECK(RNFrameClock::target_period_usec({ false, 60 }, 0) == 0);
}

TEST_CASE("[ReactNativeBindings][FrameClock] the wait budget is capped by max_frame_wait and leaves the frame its render time") {
	CHECK(RNFrameClock::wait_budget_usec(16000, 0.5, 2000) == 8000);
	CHECK(RNFrameClock::wait_budget_usec(16000, 0.5, 9000) == 6000);
	CHECK(RNFrameClock::wait_budget_usec(16000, 0.5, 14000) == 1000);
	CHECK(RNFrameClock::wait_budget_usec(16000, 0.5, 15000) == 0);
	CHECK(RNFrameClock::wait_budget_usec(16000, 0, 0) == 0);
	CHECK(RNFrameClock::wait_budget_usec(0, 0.5, 0) == 0);
}

TEST_CASE("[ReactNativeBindings][FrameClock] V-Sync paces the loop unless max_fps is slower than the refresh") {
	CHECK(RNFrameClock::vsync_paces({ true, 60 }, 0));
	CHECK(RNFrameClock::vsync_paces({ true, 60 }, 240));
	CHECK_FALSE(RNFrameClock::vsync_paces({ true, 60 }, 20));
	CHECK_FALSE(RNFrameClock::vsync_paces({ false, 60 }, 60));
	CHECK_FALSE(RNFrameClock::vsync_paces({ false, 60 }, 0));
}

TEST_CASE("[ReactNativeBindings][FrameClock] recent times keep the last ones and rank them") {
	RNRecentTimes<8> times;
	CHECK(times.size() == 0);
	CHECK(times.longest_usec() == 0);
	times.record(5000);
	times.record(3000);
	CHECK(times.size() == 2);
	CHECK(times.longest_usec() == 5000);
	CHECK(times.longest_usec(1) == 3000);
	CHECK(times.longest_usec(2) == 0);
	for (int i = 0; i < 6; ++i) {
		times.record(1000);
	}
	CHECK(times.longest_usec() == 5000);
	times.record(1000);
	CHECK(times.size() == 8);
	CHECK(times.longest_usec() == 3000);
	times.record(1000);
	CHECK(times.longest_usec() == 1000);
}

// An activity busy with work that began p_since µs after the start of a frame
// at 100000 µs.
RNJSActivity busy(uint64_t p_since) {
	RNJSActivity activity;
	activity.idle = false;
	activity.busy_since_usec = 100000 + p_since;
	return activity;
}

// What the JS thread reports once it went idle p_idle µs into the frame, with
// p_queued µs of sync-call queueing in total.
RNJSActivity idle_after_mark(uint64_t p_idle, uint64_t p_queued = 0) {
	RNJSActivity activity;
	activity.idle_after_mark_usec = 100000 + p_idle;
	activity.sync_queued_at_idle_usec = p_queued;
	return activity;
}

TEST_CASE("[ReactNativeBindings][FrameClock] the frame wait's limit is the budget until three answers, then the third-longest plus a margin") {
	RNJavaScriptAnswers answers;
	answers.settled(1000, 8000);
	answers.settled(3000, 8000);
	CHECK(answers.wait_limit_usec(8000, false) == 8000);
	CHECK(answers.answer_usec() == 0);
	answers.settled(2000, 8000);
	CHECK(answers.answer_usec() == 1000);
	CHECK(answers.wait_limit_usec(8000, false) == 1500);
	CHECK(answers.wait_limit_usec(1200, false) == 1200);
	answers.settled(9000, 8000);
	CHECK(answers.wait_limit_usec(8000, false) == 1500);
}

TEST_CASE("[ReactNativeBindings][FrameClock] a frame that V-Sync paces may wait its whole budget") {
	RNJavaScriptAnswers answers;
	for (uint64_t answer : { 1000, 2000, 3000 }) {
		answers.settled(answer, 8000);
	}
	CHECK(answers.wait_limit_usec(8000, true) == 8000);
	CHECK(answers.wait_limit_usec(8000, false) == 1500);
}

TEST_CASE("[ReactNativeBindings][FrameClock] a frame starts at its first input event, physics step or process step") {
	RNFrameStart start;
	start.reached(7, 1000);
	start.reached(7, 4000);
	start.reached(7, 9000);
	CHECK(start.usec() == 1000);
	start.reached(8, 20000);
	CHECK(start.usec() == 20000);
}

TEST_CASE("[ReactNativeBindings][FrameClock] only work that began in the frame makes an answer") {
	CHECK(RNJavaScriptAnswers::owns(busy(0), 100000));
	CHECK(RNJavaScriptAnswers::owns(busy(500), 100000));
	CHECK_FALSE(RNJavaScriptAnswers::owns(RNJSActivity(), 100000));
	RNJSActivity carried_over;
	carried_over.idle = false;
	carried_over.busy_since_usec = 99000;
	CHECK_FALSE(RNJavaScriptAnswers::owns(carried_over, 100000));
}

TEST_CASE("[ReactNativeBindings][FrameClock] a frame that stopped waiting records when JavaScript went idle, without sync-call queueing") {
	RNJavaScriptAnswers answers;
	for (int i = 0; i < 3; ++i) {
		answers.stopped_at_limit(100000, 101000, 8000, 0);
		answers.resolve(RNJSActivity());
		answers.resolve(idle_after_mark(3000 + i, 0));
	}
	CHECK(answers.answer_usec() == 3000);

	RNJavaScriptAnswers queued;
	for (int i = 0; i < 3; ++i) {
		queued.stopped_at_limit(100000, 101000, 8000, 500);
		// Blocked from 1.5 ms until the next frame's drain at 16.7 ms, then idle at 18 ms.
		queued.resolve(idle_after_mark(18000, 500 + 15200));
	}
	CHECK(queued.answer_usec() == 2800);
}

TEST_CASE("[ReactNativeBindings][FrameClock] a stopped frame's answer is never below the time it stopped") {
	RNJavaScriptAnswers answers;
	for (int i = 0; i < 3; ++i) {
		answers.stopped_at_limit(100000, 102000, 8000, 0);
		answers.resolve(idle_after_mark(1500));
	}
	CHECK(answers.answer_usec() == 2000);
}

TEST_CASE("[ReactNativeBindings][FrameClock] a stopped frame records nothing when JavaScript went idle past the budget") {
	RNJavaScriptAnswers late;
	for (int i = 0; i < 3; ++i) {
		late.stopped_at_limit(100000, 101000, 8000, 0);
		late.resolve(idle_after_mark(9000));
	}
	CHECK(late.answer_usec() == 0);

	RNJavaScriptAnswers waiting_on_godot;
	for (int i = 0; i < 3; ++i) {
		waiting_on_godot.stopped_at_limit(100000, 101000, 8000, 0);
		// Blocked on a sync call queued for 11 ms, then idle 13 ms into the frame.
		waiting_on_godot.resolve(RNJSActivity());
		waiting_on_godot.resolve(idle_after_mark(13000, 11000));
	}
	CHECK(waiting_on_godot.answer_usec() == 2000);
}

TEST_CASE("[ReactNativeBindings][FrameClock] display readings are read again only when invalidated or a second later") {
	int reads = 0;
	RNDisplayReadings readings([&reads] {
		RNDisplayReadings::Values values;
		values.refresh_rate = ++reads;
		return values;
	});
	CHECK(readings.get(5000).refresh_rate == 1);
	for (uint64_t now = 5000; now < 5000 + RNDisplayReadings::REFRESH_USEC; now += 16667) {
		readings.get(now);
	}
	CHECK(reads == 1);
	CHECK(readings.get(5000 + RNDisplayReadings::REFRESH_USEC).refresh_rate == 2);
	readings.invalidate();
	CHECK(readings.get(5000 + RNDisplayReadings::REFRESH_USEC + 1).refresh_rate == 3);
	CHECK(readings.get(5000 + RNDisplayReadings::REFRESH_USEC + 2).refresh_rate == 3);
	CHECK(readings.get(5000 + RNDisplayReadings::REFRESH_USEC).refresh_rate == 3);
	CHECK(readings.reads() == 3);
}

TEST_CASE("[ReactNativeBindings][FrameClock] window, focus and pause notifications invalidate display readings") {
	for (int notification : { Node::NOTIFICATION_WM_POSITION_CHANGED, Node::NOTIFICATION_WM_DPI_CHANGE, Node::NOTIFICATION_WM_WINDOW_FOCUS_IN, Node::NOTIFICATION_WM_WINDOW_FOCUS_OUT,
				 Node::NOTIFICATION_APPLICATION_FOCUS_IN, Node::NOTIFICATION_APPLICATION_FOCUS_OUT, Node::NOTIFICATION_APPLICATION_PAUSED, Node::NOTIFICATION_APPLICATION_RESUMED }) {
		CHECK(RNDisplayReadings::invalidated_by(notification));
	}
	CHECK_FALSE(RNDisplayReadings::invalidated_by(Node::NOTIFICATION_PROCESS));
	CHECK_FALSE(RNDisplayReadings::invalidated_by(Node::NOTIFICATION_WM_CLOSE_REQUEST));
}

TEST_CASE("[ReactNativeBindings][FrameClock] a display presents from its readings only when it can draw with V-Sync") {
	RNDisplayReadings::Values readings;
	readings.refresh_rate = 144;
	CHECK(RNFrameClock::Display::from(readings, DisplayServerEnums::VSYNC_ENABLED).presented);
	CHECK(RNFrameClock::Display::from(readings, DisplayServerEnums::VSYNC_ADAPTIVE).presented);
	CHECK_FALSE(RNFrameClock::Display::from(readings, DisplayServerEnums::VSYNC_DISABLED).presented);
	CHECK(RNFrameClock::Display::from(readings, DisplayServerEnums::VSYNC_ENABLED).refresh_rate == 144);
	readings.can_draw = false;
	CHECK_FALSE(RNFrameClock::Display::from(readings, DisplayServerEnums::VSYNC_ENABLED).presented);
}

} // namespace TestRNFrameClock
