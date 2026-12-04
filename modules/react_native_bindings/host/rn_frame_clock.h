#pragma once

#include "servers/display/display_server_enums.h"

#include <cstdint>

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

		static Display current();
	};

	// What a frame keeps for rendering after the frame wait, beyond its measured render time.
	static constexpr uint64_t RENDER_MARGIN_USEC = 1000;

	static bool presents(bool p_can_draw, DisplayServerEnums::VSyncMode p_mode);
	static uint64_t period_usec(double p_refresh_rate);
	// The period that paces the loop, or 0 when the loop runs again at once.
	static uint64_t target_period_usec(const Display &p_display, int p_max_fps);
	// How long after the frame's start the frame wait may last, or 0 when it may not wait.
	static uint64_t wait_budget_usec(uint64_t p_period_usec, double p_max_frame_wait, uint64_t p_render_usec);
	bool tick(uint64_t p_now_usec, const Display &p_display);
};

// The longest of the last frames' render times.
class RNRenderTimes {
	static constexpr int FRAMES = 8;
	uint64_t frames_usec[FRAMES] = {};
	int next = 0;

public:
	void record(uint64_t p_usec);
	uint64_t longest_usec() const;
};
