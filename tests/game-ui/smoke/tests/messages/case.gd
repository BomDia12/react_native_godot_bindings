extends "res://smoke/communication_case.gd"

# Untyped messages travel in order between GDScript and one root, and between
# GDScript and the application.

var pongs: Array = []
var acks: Array = []

func smoke_id() -> String:
	return "game-messages"

func run() -> void:
	var root := add_root("GodotMessagesApp")
	root.message_received.connect(func(name, payload): if name == "pong": pongs.append(payload))
	ReactNativeHost.message_received.connect(func(name, payload): if name == "broadcast-ack": acks.append(payload))
	# What a scene posts before its root runs waits for the components to listen.
	root.post_message("ping", {"index": -2})
	ReactNativeHost.post_message("early-broadcast")
	await get_tree().process_frame
	root.post_message("ping", {"index": -1})
	if not await wait_until(func(): return pongs.size() == 2 and await js("__communication.earlyBroadcasts === 1"), "the messages posted early"):
		return
	if pongs.map(func(payload): return payload["index"]) != [-2, -1]:
		fail("the messages posted early arrived as %s" % [pongs])
		return
	pongs.clear()
	root.reload()
	root.post_message("ping", {"index": 7})
	if not await wait_until(func(): return pongs.size() == 1, "a message posted to a root that restarts"):
		return
	pongs.clear()
	for i in 3:
		root.post_message("ping", {"index": i, "color": Color(0, 1, 0)})
	ReactNativeHost.post_message("broadcast", [1, "two"])
	if not await wait_until(func(): return pongs.size() == 3 and acks.size() == 1, "replies to the messages"):
		return
	if pongs.map(func(payload): return payload["index"]) != [0, 1, 2] or pongs[0]["color"] != Color(0, 1, 0):
		fail("root messages arrived as %s" % [pongs])
		return
	if acks[0] != [1, "two"]:
		fail("the application message arrived as %s" % [acks[0]])
		return
	for post in ["__postObjectMessage()", "__postCyclicMessage()", "__postNulName()"]:
		var error = await js(post)
		if not str(error).begins_with("E_VALIDATION"):
			fail("%s answered %s" % [post, error])
			return
