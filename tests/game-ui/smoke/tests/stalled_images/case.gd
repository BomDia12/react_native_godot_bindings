extends "res://smoke/game_test.gd"

const STALL_TIMEOUT_MSEC := 30000

func smoke_id() -> String:
	return "game-stalled-images"

func events_of(prefix: String) -> Array:
	return (await fixture()).events.filter(func(event): return String(event).begins_with(prefix))

# Images that a host starts to send and never finishes leave room for those of
# other hosts, and fail in the end.
func run() -> void:
	var network: Dictionary = JSON.parse_string(FileAccess.get_file_as_string(OS.get_environment("GODOT_SMOKE_NETWORK_FIXTURE")))
	var capacity := int(ProjectSettings.get_setting("react_native/network/http/max_active_requests"))
	var stalled := range(capacity).map(func(index): return "%s/stalled?%d" % [network.http, index])
	var started := Time.get_ticks_msec()
	await action("measureImages", [stalled])
	if not await wait_until(func(): return int(ReactNativeHost.get_service_stats().image_http.active) > 0, "the stalled images"):
		return
	await action("measureImages", [[network.https + "/icon.png"]])
	if not await wait_until(func(): return (await events_of("measured")).size() == 1, "an image of another host"):
		return
	check(Time.get_ticks_msec() - started < STALL_TIMEOUT_MSEC / 2, "An image of another host waited for the stalled ones")
	await get_tree().create_timer(STALL_TIMEOUT_MSEC / 1000.0 / 2).timeout
	check((await events_of("failed")).is_empty(), "A stalled image failed early")
	var downloading := int(ReactNativeHost.get_service_stats().image_http.active)
	check(downloading > 0, "No stalled image is downloading anymore")
	await wait_until(func(): return (await events_of("failed")).size() >= downloading, "the stalled images to fail")
