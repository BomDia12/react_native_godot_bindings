extends "res://smoke/game_test.gd"

var network: Dictionary

func smoke_id() -> String:
	return "game-http-binary"

func _ready() -> void:
	network = JSON.parse_string(FileAccess.get_file_as_string(OS.get_environment("GODOT_SMOKE_NETWORK_FIXTURE")))
	super._ready()

func network_step(key: String, label: String) -> bool:
	if not await wait_until(func():
		var state := await fixture()
		return state.has(key) or state.has("networkError"), label):
		return false
	var state := await fixture()
	if state.has("networkError"):
		check(false, state.networkError)
		return false
	return true

func run() -> void:
	var previous_max_fps := Engine.max_fps
	Engine.max_fps = 5
	await action("lowFPSDownload", [network.http])
	var downloaded := await network_step("lowFPSDownload", "the low-FPS download")
	Engine.max_fps = previous_max_fps
	if not downloaded:
		return
	await action("httpChecks", [network.http, network.https])
	if not await network_step("httpEvidence", "the HTTP checks"):
		return
	check((await fixture()).httpEvidence.size() == 86, "HTTP/binary contract evidence is incomplete: %d %s" % [(await fixture()).httpEvidence.size(), (await fixture()).httpEvidence])
	var stats := ReactNativeHost.get_service_stats()
	check(int(stats.blob_bytes) < 1024, "Native Blob storage was not reclaimed: %s" % [stats])
	check(int(stats.http.active) == 0 and int(stats.http.bufferedBytes) == 0, "Finished requests still hold the HTTP pool: %s" % [stats.http])
	await action("refresh", [network.http])
	if not await wait_until(func(): return "remote-load" in (await fixture()).events, "the remote image"):
		return
	check(inventory.items[0].quantity == 4 and (await fixture()).inventory.items[0].quantity == 4, "HTTP inventory bypassed Godot authority")
	check(target("remote-image") is TextureRect and target("remote-image").texture != null, "Shared HTTP image transport did not decode")
	if not await check_image_requests() or not await check_stalled_body():
		return
	var records := FileAccess.get_file_as_string(network.records)
	check(records.contains('"path": "/icon.png"') and records.contains('"path": "/echo"'), "Server records lack real image/upload requests")
	if not await check_silent_reload():
		return
	# Quitting right after this must not wait for the server either.
	await wait_on_silent_server()

func http_active() -> int:
	return int(ReactNativeHost.get_service_stats().http.active)

func images_active() -> int:
	return int(ReactNativeHost.get_service_stats().image_http.active)

func stalled(state: String) -> int:
	return FileAccess.get_file_as_string(network.records).count('"stalled": "%s"' % state)

# Leaves connections open to a port that accepts them and never answers.
func wait_on_silent_server() -> bool:
	await js("""
		for (const scheme of ['http', 'https']) {fetch(scheme + '://%s').catch(() => {});}
		fetch('%s/stalled').catch(() => {});
		for (const scheme of ['ws', 'wss']) {new WebSocket(scheme + '://%s').onerror = () => {};}
		undefined;
	""" % [network.silent.trim_prefix("tcp://"), network.http, network.silent.trim_prefix("tcp://")])
	return await wait_until(func(): return http_active() == 3 and int(ReactNativeHost.get_service_stats().websocket_peers) == 2, "the requests to a silent server")

func check_silent_reload() -> bool:
	if not await wait_on_silent_server():
		return false
	# The sockets have connected by then, and wait for a handshake.
	await get_tree().create_timer(0.2).timeout
	check(http_active() == 3 and int(ReactNativeHost.get_service_stats().websocket_peers) == 2, "Waiting for a silent server ended early")
	var generation := ReactNativeHost.get_generation()
	var started := Time.get_ticks_msec()
	ReactNativeHost.reload()
	var stopped := Time.get_ticks_msec() - started
	check(stopped < 1000, "Reloading waited %d ms for a silent server" % stopped)
	check(http_active() == 0, "A reload kept a request of the old runtime")
	return await wait_until(func(): return ReactNativeHost.get_generation() == generation + 1 and await game_ready(), "the reload while a server is silent")

# Aborting a request while its body arrives closes the connection at once.
func check_stalled_body() -> bool:
	await js("globalThis.stalled = new XMLHttpRequest(); stalled.open('GET', '%s/stalled'); stalled.send(); undefined;" % network.http)
	if not await wait_until(func(): return stalled("started") == 1, "the stalled body"):
		return false
	await get_tree().create_timer(0.1).timeout
	check(http_active() == 1 and stalled("closed") == 0, "The stalled request ended early")
	var aborted := Time.get_ticks_msec()
	await js("stalled.abort(); undefined;")
	if not await wait_until(func(): return http_active() == 0 and stalled("closed") == 1, "the aborted request to close its connection"):
		return false
	check(Time.get_ticks_msec() - aborted < 1000, "Aborting a request left its connection open for %d ms" % (Time.get_ticks_msec() - aborted))
	return true

func requested_loads() -> Array:
	return (await fixture()).events.filter(func(event): return String(event).begins_with("requested-load"))

# A slow request that its Image replaces or unmounts reports nothing and leaves
# the HTTP pool before the fixture answers.
func check_image_requests() -> bool:
	await action("requestImage", [network.http + "/slow?seconds=1"])
	if not await wait_until(func(): return images_active() > 0, "the slow image request"):
		return false
	await action("requestImage", [network.http + "/icon.png"])
	if not await wait_until(func(): return (await requested_loads()).size() == 1, "the replacing image"):
		return false
	await get_tree().create_timer(1.5).timeout
	var loads := await requested_loads()
	check(loads.size() == 1 and String(loads[0]).ends_with("/icon.png"), "A replaced image request reported onLoad: %s" % [loads])

	await action("requestImage", [network.http + "/slow?seconds=2"])
	if not await wait_until(func(): return images_active() > 0, "the unmounted image's request"):
		return false
	await get_tree().create_timer(0.1).timeout
	var unmounted := Time.get_ticks_msec()
	await action("requestImage", [null])
	if not await wait_until(func(): return images_active() == 0, "the unmounted image's request to leave the pool"):
		return false
	check(Time.get_ticks_msec() - unmounted < 500, "Cancelling an image's HTTP request stalled the game for %d ms" % (Time.get_ticks_msec() - unmounted))
	check(int(ReactNativeHost.get_service_stats().image_http.bufferedBytes) == 0, "A cancelled request still holds the buffer budget")
	# The server still works on the cancelled request, which leaves the whole pool to others.
	var capacity := int(ProjectSettings.get_setting("react_native/network/http/max_active_requests"))
	await action("parallelFetch", [network.http, capacity])
	if not await wait_until(func(): return http_active() == capacity, "%d requests at once after a cancelled one" % capacity):
		return false
	if not await wait_until(func(): return (await fixture()).has("parallelFetch") or (await fixture()).has("networkError"), "the requests that ran after the cancelled one"):
		return false
	await get_tree().create_timer(1.5).timeout
	check((await requested_loads()).size() == 1, "An unmounted Image reported onLoad: %s" % [await requested_loads()])

	# A request that times out doesn't stall the game either.
	var longest := 0
	var previous := Time.get_ticks_msec()
	var timeout_started := previous
	await action("timeoutRequest", [network.http])
	while not (await fixture()).has("timedOut") and Time.get_ticks_msec() - timeout_started < 5000:
		await get_tree().process_frame
		longest = maxi(longest, Time.get_ticks_msec() - previous)
		previous = Time.get_ticks_msec()
	check((await fixture()).has("timedOut"), "An XHR timeout did not fire")
	check(longest < 500, "An HTTP timeout stalled the game for %d ms" % longest)
	return true

