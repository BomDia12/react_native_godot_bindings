func run(t) -> void:
	await t.show("Modal Presentation")
	await open(t)
	await t.tap(t.center(t.text("Close")))
	await t.wait_until(func(): return t.text("Close") == null, "the modal to close")

	await open(t)
	var escape := InputEventKey.new()
	escape.keycode = KEY_ESCAPE
	escape.pressed = true
	t.get_viewport().push_input(escape)
	await t.wait_until(func(): return t.text("Close") == null, "Escape to call onRequestClose")

func open(t) -> void:
	await t.tap(t.center(t.text("Show Modal")))
	await t.wait_until(func(): return t.text("Close") != null and t.text("Close").is_visible_in_tree() and t.text("Close").size.x > 0, "the modal to show")
	await t.frames(3)
