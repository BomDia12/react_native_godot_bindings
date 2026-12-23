extends "res://smoke/package_case.gd"

func smoke_id() -> String:
	return "ecosystem-hook-form"

func has_focus() -> bool:
	var focused := get_viewport().gui_get_focus_owner()
	return focused != null and (focused == view("name") or view("name").is_ancestor_of(focused))

func run() -> void:
	await click("submit")
	await expect_text("error", "A name is required")
	await wait_until(has_focus, "the invalid field to take focus")
	await type("Al")
	await expect_text("error", "The name is too short")
	await type("ba")
	await expect_text("error", "valid")
	await expect_text("dirty", "edited")
	if text("submitted") != "nothing":
		await fail("an invalid form was submitted")
	await click("submit")
	await expect_text("submitted", "Alba")
