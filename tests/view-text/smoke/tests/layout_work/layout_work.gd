extends "res://smoke/support/smoke_case.gd"

func smoke_id() -> String:
	return "layout-work"

func stats() -> Dictionary:
	return ReactNativeHost.get_service_stats()

const ROWS := 50

# Commits that change nothing text or layout reads, and a root that only moves,
# shape no text and measure no theme. New text is shaped once, as it is measured,
# and drawn from that layout.
func validate_smoke():
	var shapes := int(stats().telemetry.text_shapes)
	var commits := int(stats().telemetry.commit.count)
	for i in 100:
		await next_frame()
	if int(stats().telemetry.commit.count) - commits < 20:
		return "the app committed only %d times" % [int(stats().telemetry.commit.count) - commits]
	if int(stats().telemetry.text_shapes) != shapes:
		return "unchanged commits shaped text %d times" % [int(stats().telemetry.text_shapes) - shapes]
	var captures := int(stats().theme_captures)
	for i in 60:
		position += Vector2(1, 1)
		await next_frame()
	if int(stats().theme_captures) != captures:
		return "moving the root measured the theme %d times" % [int(stats().theme_captures) - captures]
	if int(stats().telemetry.text_shapes) != shapes:
		return "moving the root shaped text %d times" % [int(stats().telemetry.text_shapes) - shapes]
	var mounts := int(stats().telemetry.mount.count)
	await js("__godotRelabelRows('Line')")
	var relabeled := await wait_until(func(): return int(stats().telemetry.mount.count) > mounts and int(stats().telemetry.text_shapes) > shapes, "the new labels")
	if not relabeled.is_empty():
		return relabeled
	for i in 10:
		await next_frame()
	if int(stats().telemetry.text_shapes) - shapes != ROWS:
		return "%d new labels were shaped %d times" % [ROWS, int(stats().telemetry.text_shapes) - shapes]
	return ""
