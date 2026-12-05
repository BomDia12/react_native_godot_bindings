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

bool RNFrameClock::vsync_paces(const Display &p_display, int p_max_fps) {
	return p_display.presented && target_period_usec(p_display, p_max_fps) == period_usec(p_display.refresh_rate);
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

namespace {

uint64_t minus(uint64_t p_value, uint64_t p_less) {
	return p_value > p_less ? p_value - p_less : 0;
}

} // namespace

void RNJavaScriptAnswers::_record(uint64_t p_answer_usec, uint64_t p_budget_usec) {
	if (p_answer_usec < p_budget_usec) {
		answers.record(p_answer_usec);
	}
}

bool RNJavaScriptAnswers::owns(const RNJSActivity &p_activity, uint64_t p_frame_start_usec) {
	return !p_activity.idle && p_activity.busy_since_usec >= p_frame_start_usec;
}

// A frame that V-Sync paces is presented at the next vblank whenever it draws
// before it, so waiting up to the budget never makes the next frame short.
uint64_t RNJavaScriptAnswers::wait_limit_usec(uint64_t p_budget_usec, bool p_vsync_paces) const {
	if (p_vsync_paces || answers.size() <= IGNORED) {
		return p_budget_usec;
	}
	return MIN(p_budget_usec, answers.longest_usec(IGNORED) + MARGIN_USEC);
}

void RNJavaScriptAnswers::settled(uint64_t p_settled_usec, uint64_t p_budget_usec) {
	_record(p_settled_usec, p_budget_usec);
}

// A frame only measures its own work, so an earlier stopped frame's work had
// ended before this one began, and resolve() has already handled it.
void RNJavaScriptAnswers::stopped_at_limit(uint64_t p_frame_start_usec, uint64_t p_stopped_usec, uint64_t p_budget_usec, uint64_t p_sync_queued_usec) {
	stopped = Stopped{ p_frame_start_usec, p_stopped_usec, p_budget_usec, p_sync_queued_usec };
}

// Time a sync call spent queued after the wait stopped would have been spent
// answering it had the frame kept waiting, so it doesn't count. Work that never
// finishes in time keeps the frame here until a later frame stops waiting.
void RNJavaScriptAnswers::resolve(const RNJSActivity &p_now) {
	if (!stopped || p_now.idle_after_mark_usec == 0) {
		return;
	}
	const uint64_t queued = minus(p_now.sync_queued_at_idle_usec, stopped->sync_queued_usec);
	const uint64_t idle = minus(p_now.idle_after_mark_usec, queued);
	_record(MAX(stopped->stopped_usec, idle) - stopped->frame_start_usec, stopped->budget_usec);
	stopped.reset();
}
