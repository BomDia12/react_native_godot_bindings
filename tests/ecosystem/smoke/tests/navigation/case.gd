extends "res://smoke/package_case.gd"

func smoke_id() -> String:
	return "ecosystem-navigation"

func run() -> void:
	await expect_text("title_Inventory", "Your items")
	await click("open_potion")
	await expect_text("item", "Potion")
	await expect_text("title_Item", "About Potion")
	if view("open_potion") != null:
		await fail("the covered screen is still shown")

	get_tree().root.propagate_notification(NOTIFICATION_WM_GO_BACK_REQUEST)
	await wait_until(func(): return view("item") == null and view("open_potion") != null, "the back button to leave the screen")
	var events: Array = await js("__navigation.events")
	if events != ["inventory:focus", "item:focus", "inventory:blur", "item:blur", "inventory:focus"]:
		await fail("the screens' focus effects ran as %s" % [events])
