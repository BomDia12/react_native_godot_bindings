#pragma once

#include "rn_display_readings.h"
#include "rn_js_activity.h"

#include "core/typedefs.h"
#include "servers/display/display_server_enums.h"

#include <algorithm>
#include <cstdint>
#include <optional>

// Decides on the main thread, once per Godot frame, whether the frame is a
// display frame for requestAnimationFrame. A loop that V-Sync paces presents
// every frame. Otherwise, as headless or with V-Sync off, ticks keep the
// refresh rate on average whatever the loop rate.
class RNFrameClock {
	uint64_t next_usec = 0;

public:
	struct Display {
		bool presented = false;
		double refresh_rate = 0;

		static Display from(const RNDisplayReadings::Values &p_readings, DisplayServerEnums::VSyncMode p_mode);
	};

	// What a frame keeps for rendering after the frame wait, beyond its measured render time.
	static constexpr uint64_t RENDER_MARGIN_USEC = 1000;

	static bool presents(bool p_can_draw, DisplayServerEnums::VSyncMode p_mode);
	static uint64_t period_usec(double p_refresh_rate);
	// The period that paces the loop, or 0 when the loop runs again at once.
	static uint64_t target_period_usec(const Display &p_display, int p_max_fps);
	// How long after the frame's start the frame wait may last, or 0 when it may not wait.
	static uint64_t wait_budget_usec(uint64_t p_period_usec, double p_max_frame_wait, uint64_t p_reserved_usec);
	// Whether V-Sync sets the period: a frame that finishes before the vblank is presented on time.
	static bool vsync_paces(const Display &p_display, int p_max_fps);
	bool tick(uint64_t p_now_usec, const Display &p_display);
};

// Godot routes buffered input right before a frame, or before each physics
// step with agile event flushing, so a frame starts at the first of its input
// events, physics steps and process step.
class RNFrameStart {
	uint64_t frame = UINT64_MAX;
	uint64_t start_usec = 0;

public:
	void reached(uint64_t p_frame, uint64_t p_now_usec) {
		if (p_frame != frame) {
			frame = p_frame;
			start_usec = p_now_usec;
		}
	}
	uint64_t usec() const { return start_usec; }
};

// The last SIZE recorded times.
template <int SIZE>
class RNRecentTimes {
	uint64_t times_usec[SIZE] = {};
	int next = 0;
	int count = 0;

public:
	void record(uint64_t p_usec) {
		times_usec[next] = p_usec;
		next = (next + 1) % SIZE;
		count = MIN(count + 1, SIZE);
	}
	int size() const { return count; }
	// The p_rank-th longest, from 0, of those recorded, or 0 when fewer are.
	uint64_t longest_usec(int p_rank = 0) const {
		if (p_rank >= count) {
			return 0;
		}
		uint64_t sorted[SIZE];
		std::copy(times_usec, times_usec + count, sorted);
		std::nth_element(sorted, sorted + p_rank, sorted + count, [](uint64_t a, uint64_t b) { return a > b; });
		return sorted[p_rank];
	}
};

// How long after a frame's start JavaScript finished the work the frame handed it.
class RNJavaScriptAnswers {
	static constexpr uint64_t MARGIN_USEC = 500;
	// The slowest recent answers the limit ignores.
	static constexpr int IGNORED = 2;

	struct Stopped {
		uint64_t frame_start_usec = 0;
		uint64_t stopped_usec = 0;
		uint64_t budget_usec = 0;
		uint64_t sync_queued_usec = 0;
	};
	RNRecentTimes<32> answers;
	std::optional<Stopped> stopped;

	void _record(uint64_t p_answer_usec, uint64_t p_budget_usec);

public:
	// Whether a frame's wait measures an answer: JavaScript is busy with work that began in the frame.
	static bool owns(const RNJSActivity &p_activity, uint64_t p_frame_start_usec);
	// How long after its start a frame may wait.
	uint64_t wait_limit_usec(uint64_t p_budget_usec, bool p_vsync_paces) const;
	// A wait that settled p_settled_usec after its frame's start.
	void settled(uint64_t p_settled_usec, uint64_t p_budget_usec);
	// A wait that stopped at its limit, after which the frame marked the JS thread.
	void stopped_at_limit(uint64_t p_frame_start_usec, uint64_t p_stopped_usec, uint64_t p_budget_usec, uint64_t p_sync_queued_usec);
	// Records a stopped frame's answer once JavaScript has gone idle.
	void resolve(const RNJSActivity &p_now);
	uint64_t answer_usec() const { return answers.longest_usec(IGNORED); }
};
