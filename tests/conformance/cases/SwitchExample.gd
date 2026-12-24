func run(t) -> void:
	await t.show("Switches can be set to true or false")
	await toggle(t, "on-off-initial-off", "On")
	await toggle(t, "on-off-initial-on", "Off")

	await t.show("Switches can be disabled")
	await t.tap(t.center(t.target("disabled-initial-off")))
	await t.frames(10)
	t.check(t.target("disabled-initial-off-indicator").get_text() == "Off", "a disabled Switch changed")

	await t.show("Switches are controlled components")
	var controlled: CheckButton = t.target("controlled-switch")
	await t.tap(t.center(controlled))
	t.check(controlled.button_pressed, "the Switch did not answer the press")
	await t.wait_until(func(): return not controlled.button_pressed, "a Switch without a new value to turn back")

func toggle(t, id: String, value: String) -> void:
	await t.tap(t.center(t.target(id)))
	await t.wait_until(func(): return t.target(id + "-indicator").get_text() == value, "%s to turn %s" % [id, value])
	t.check(t.target(id).button_pressed == (value == "On"), "%s does not show its value" % id)
