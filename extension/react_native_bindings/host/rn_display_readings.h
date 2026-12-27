#pragma once
#include "../rn_godot.h"

#include <cstdint>
#include <functional>
#include <optional>

// What the display server reports about the main window and its screen. Some
// display servers answer each of these with a round trip, so they are read
// again only when Godot reports a window change or after REFRESH_USEC.
class RNDisplayReadings {
public:
	struct Values {
		bool can_draw = true;
		double refresh_rate = -1;
		Size2 screen_size;
		double screen_scale = 1;
		// Absent when the display server can't tell.
		std::optional<bool> dark_mode;
		// Empty except on phones, whose cutouts and system bars cover the window.
		Rect2 safe_area;
	};
	static constexpr uint64_t REFRESH_USEC = 1000000;

	static Values read_display_server();
	static bool invalidated_by(int p_notification);

	explicit RNDisplayReadings(std::function<Values()> p_read = read_display_server);
	const Values &get(uint64_t p_now_usec);
	void invalidate() { stale = true; }
	uint64_t reads() const { return read_count; }

private:
	std::function<Values()> read;
	Values values;
	uint64_t read_usec = 0;
	uint64_t read_count = 0;
	bool stale = true;
};
