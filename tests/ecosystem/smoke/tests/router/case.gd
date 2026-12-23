extends "res://smoke/package_case.gd"

func smoke_id() -> String:
	return "ecosystem-router"

func run() -> void:
	await expect_text("path", "/")
	await click("open_sword")
	await expect_text("item", "red sword")
	await expect_text("path", "/items/sword")
	await click("back")
	await expect_text("path", "/")
	if view("item") != null or view("open_sword") == null:
		await fail("going back did not restore the first route")
