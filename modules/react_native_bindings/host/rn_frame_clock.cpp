#include "rn_frame_clock.h"

#include "servers/display/display_server.h"

RNFrameClock::Display RNFrameClock::Display::current() {
	const DisplayServer *display = DisplayServer::get_singleton();
	return { presents(display->window_can_draw(), display->window_get_vsync_mode(DisplayServerEnums::MAIN_WINDOW_ID)), display->screen_get_refresh_rate() };
}

// Mailbox replaces frames the display has not shown yet, so it does not pace the loop.
bool RNFrameClock::presents(bool p_can_draw, DisplayServerEnums::VSyncMode p_mode) {
	return p_can_draw && (p_mode == DisplayServerEnums::VSYNC_ENABLED || p_mode == DisplayServerEnums::VSYNC_ADAPTIVE);
}

uint64_t RNFrameClock::period_usec(double p_refresh_rate) {
	return uint64_t(1e6 / (p_refresh_rate > 0 ? p_refresh_rate : 60));
}

uint64_t RNFrameClock::target_period_usec(const Display &p_display, int p_max_fps) {
	const uint64_t presented = p_display.presented ? period_usec(p_display.refresh_rate) : 0;
	const uint64_t limited = p_max_fps > 0 ? uint64_t(1e6 / p_max_fps) : 0;
	return MAX(presented, limited);
}

uint64_t RNFrameClock::wait_budget_usec(uint64_t p_period_usec, double p_max_frame_wait, uint64_t p_render_usec) {
	const uint64_t reserved = p_render_usec + RENDER_MARGIN_USEC;
	if (p_period_usec <= reserved) {
		return 0;
	}
	return MIN(uint64_t(p_period_usec * p_max_frame_wait), p_period_usec - reserved);
}

bool RNFrameClock::tick(uint64_t p_now_usec, const Display &p_display) {
	if (p_display.presented) {
		next_usec = p_now_usec;
		return true;
	}
	if (p_now_usec < next_usec) {
		return false;
	}
	const uint64_t period = period_usec(p_display.refresh_rate);
	// After a stall longer than a period, ticks resume from now instead of catching up.
	next_usec = p_now_usec - next_usec > period ? p_now_usec + period : next_usec + period;
	return true;
}

void RNRenderTimes::record(uint64_t p_usec) {
	frames_usec[next] = p_usec;
	next = (next + 1) % FRAMES;
}

uint64_t RNRenderTimes::longest_usec() const {
	uint64_t longest = 0;
	for (uint64_t frame : frames_usec) {
		longest = MAX(longest, frame);
	}
	return longest;
}
