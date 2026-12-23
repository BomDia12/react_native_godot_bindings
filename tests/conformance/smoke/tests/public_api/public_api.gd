extends Node

const TEST_ID := "public-api"
const WAIT_MSEC := 20000

var server := TCPServer.new()
var client: StreamPeerTCP

func _ready() -> void:
	_run.call_deferred()

# Once the application has seen the server offline, answers every request.
func _process(_delta: float) -> void:
	if client == null and server.is_listening() and server.is_connection_available():
		client = server.take_connection()
	if client != null and client.get_available_bytes() > 0:
		client.get_data(client.get_available_bytes())
		client.put_data("HTTP/1.1 200 OK\r\nContent-Length: 0\r\nConnection: close\r\n\r\n".to_ascii_buffer())
		client = null

func js(code: String) -> Variant:
	return await ReactNativeHost.evaluate(code)

func wait_until(code: String) -> bool:
	var deadline := Time.get_ticks_msec() + WAIT_MSEC
	while not await js(code):
		if Time.get_ticks_msec() >= deadline:
			return false
		await get_tree().process_frame
	return true

func _run() -> void:
	var failures: Array = ["the application did not start"]
	if await wait_until("typeof __publicApi === 'object'"):
		var endpoints: Dictionary = JSON.parse_string(FileAccess.get_file_as_string(OS.get_environment("GODOT_SMOKE_NETWORK_FIXTURE")))
		server.listen(0, "127.0.0.1")
		var port := server.get_local_port()
		server.stop()
		endpoints.offline = "http://127.0.0.1:%d" % port
		await js("void __publicApi.run(%d, %s)" % [$Root.get_root_tag(), JSON.stringify(endpoints)])
		if await wait_until("__publicApi.wentOffline || __publicApi.failures !== null"):
			server.listen(port, "127.0.0.1")
		failures = await js("__publicApi.failures") if await wait_until("__publicApi.failures !== null") else ["the checks did not finish"]
	for failure in failures:
		printerr("RN_SMOKE_FAILED: %s: %s" % [TEST_ID, failure])
	if failures.is_empty():
		print("RN_SMOKE_OK: ", TEST_ID)
	get_tree().quit(0 if failures.is_empty() else 1)
