extends "res://smoke/communication_case.gd"

# HTTPS and secure WebSockets trust the certificates Godot trusts and the
# project's extra ones, and no others.

const EXTRA := "react_native/network/tls/trusted_certificates"
const GODOT := "network/tls/certificate_bundle_override"
const SERVER := "res://fixtures/tls/ca.pem"
const UNRELATED := "user://unrelated.pem"

var network: Dictionary

func smoke_id() -> String:
	return "game-tls-trust"

func run() -> void:
	network = JSON.parse_string(FileAccess.get_file_as_string(OS.get_environment("GODOT_SMOKE_NETWORK_FIXTURE")))
	var crypto := Crypto.new()
	crypto.generate_self_signed_certificate(crypto.generate_rsa(2048)).save(UNRELATED)
	for check in [["the extra file", SERVER, "", true], ["Godot's certificates", UNRELATED, SERVER, true], ["neither", UNRELATED, "", false]]:
		if not await check_connections(check[0], check[1], check[2], check[3]):
			return
	DirAccess.remove_absolute(UNRELATED)

func check_connections(name: String, extra: String, godot: String, trusted: bool) -> bool:
	ProjectSettings.set_setting(EXTRA, extra)
	ProjectSettings.set_setting(GODOT, godot)
	var generation := ReactNativeHost.get_generation()
	ReactNativeHost.reload()
	if not await wait_until(func(): return ReactNativeHost.get_generation() != generation, "the reload"):
		return false
	await js("""
		globalThis.connections = {};
		fetch('%s/binary').then(() => { connections.https = true; }, () => { connections.https = false; });
		const socket = new WebSocket('%s', ['fixture']);
		socket.onopen = () => { connections.wss = true; socket.close(); };
		socket.onerror = () => { connections.wss = false; };
		undefined;
	""" % [network.https, network.wss])
	if not await wait_until(func(): return (await js("connections")).size() == 2, "the connections with a certificate in %s" % name):
		return false
	var connections: Dictionary = await js("connections")
	if connections != {"https": trusted, "wss": trusted}:
		fail("a server whose certificate is in %s connected as %s" % [name, connections])
		return false
	return true
