func run(t) -> void:
	await t.show("Button with disabled={true}")
	await t.tap(t.center(t.target("disabled_button")))
	await t.frames(10)
	t.check(dialogs(t).is_empty(), "a disabled Button answered a press")

	await t.show("Button with default styling")
	await t.tap(t.center(t.target("button_default_styling")))
	if await t.wait_until(func(): return not dialogs(t).is_empty(), "the Button to show an Alert"):
		var dialog: AcceptDialog = dialogs(t)[0]
		t.check("Your application has been submitted!" in [dialog.title, dialog.dialog_text], "the Alert shows '%s: %s'" % [dialog.title, dialog.dialog_text])
		dialog.get_ok_button().pressed.emit()
		await t.wait_until(func(): return dialogs(t).is_empty(), "the Alert to close")

func dialogs(t) -> Array:
	return t.get_tree().root.find_children("*", "AcceptDialog", true, false)
