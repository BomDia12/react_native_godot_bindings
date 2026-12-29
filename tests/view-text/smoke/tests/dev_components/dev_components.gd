extends "res://smoke/support/dev_server_case.gd"

# Mounts every core component from the developer server, whose JavaScript makes
# checks that the bundles of the other cases leave out.

# Those a click at the stage's start answers.
const ANSWERS_CLICK := [
	"Button", "Modal", "Pressable", "Slider", "Switch", "Text", "TextInput",
	"TouchButton", "TouchableHighlight", "TouchableOpacity", "TouchableWithoutFeedback",
]
const CLICK_AT := Vector2(30, 30)

func smoke_id() -> String:
	return "dev-components"

func validate_smoke():
	var viewport := SubViewport.new()
	add_child(viewport)
	ReactNativeHost.register_viewport("dev_components", viewport)
	if not await wait_for(func(): return await js("typeof __devComponents?.show") == "function"):
		return "the Metro bundle did not render the app"
	var failures := PackedStringArray()
	for component in await js("__devComponents.names"):
		var failure: String = await validate_component(component)
		if not failure.is_empty():
			failures.append("%s: %s" % [component, failure])
	return "\n".join(failures)

func validate_component(component: String) -> String:
	await js("__devComponents.errors = []; __devComponents.events = []; __devComponents.show('%s')" % component)
	if not await wait_for(func(): return await js("__devComponents.mounted") == component):
		return "did not mount: %s" % ReactNativeHost.get_last_error()
	await settle()
	for pressed in [true, false]:
		var event := InputEventMouseButton.new()
		event.button_index = MOUSE_BUTTON_LEFT
		event.pressed = pressed
		event.position = CLICK_AT
		event.global_position = CLICK_AT
		get_viewport().push_input(event)
	await settle()
	if component == "TextInput":
		for character in "Ada":
			var key := InputEventKey.new()
			key.unicode = character.unicode_at(0)
			key.pressed = true
			get_viewport().push_input(key)
		await settle()
	var errors: Array = await js("__devComponents.errors")
	if not errors.is_empty():
		return "\n".join(errors)
	var events: Array = await js("__devComponents.events")
	if component in ANSWERS_CLICK and not events.has("press"):
		return "a click had no effect"
	if component == "TextInput" and not events.has("text Ada"):
		return "typing reported %s" % [events]
	return ""

func settle() -> void:
	for i in 10:
		await get_tree().process_frame
