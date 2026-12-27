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
	await check_connections()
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

func fetch_in_order(requests: Array) -> void:
	var statuses = await js_settled("(async () => {const statuses = []; for (const [url, method] of %s) {statuses.push((await fetch(url, {method})).status);} return statuses;})()" % JSON.stringify(requests))
	check(statuses is Array and statuses.all(func(status): return status == 200), "%s answered %s" % [requests, statuses])

func connection_of(path: String) -> int:
	for line in FileAccess.get_file_as_string(network.records).split("\n", false):
		var request: Dictionary = JSON.parse_string(line)
		if request.get("path") == path:
			return request.connection
	return 0

# Requests to one host share a connection, unless the server closes it.
func check_connections() -> void:
	for base in [network.http, network.https]:
		var kind: String = base.get_slice(":", 0)
		await fetch_in_order([[base + "/%s/first" % kind, "GET"], [base + "/%s/second" % kind, "GET"], [base + "/%s/hang-up-next" % kind, "GET"], [base + "/%s/repeated" % kind, "GET"], [base + "/%s/post" % kind, "POST"]])
		var first := connection_of("/%s/first" % kind)
		check(first != 0 and connection_of("/%s/second" % kind) == first, "The second %s request opened a connection of its own" % kind)
		check(connection_of("/%s/post" % kind) not in [first, connection_of("/%s/repeated" % kind)], "A POST, which can't be repeated, went out on an open %s connection" % kind)
		check(connection_of("/%s/hang-up-next" % kind) == first and connection_of("/%s/repeated" % kind) != first, "The request after the server hung up over %s did not go out again on a new connection" % kind)

	# A POST leaves a connection open and takes none, so enough of them close the oldest.
	await fetch_in_order([[network.http + "/before-posts", "GET"]])
	var posts := []
	for i in int(ProjectSettings.get_setting("react_native/network/http/max_active_requests")):
		posts.append([network.https + "/post", "POST"])
	await fetch_in_order(posts)
	await fetch_in_order([[network.http + "/after-posts", "GET"]])
	check(connection_of("/after-posts") != connection_of("/before-posts"), "%d POSTs left every connection open" % posts.size())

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

