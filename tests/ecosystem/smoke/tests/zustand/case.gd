extends "res://smoke/package_case.gd"

func smoke_id() -> String:
	return "ecosystem-zustand"

func run() -> void:
	await expect_text("coins", "5")
	await expect_text("health", "100")
	await click("buy")
	await expect_text("coins", "0")
	await expect_text("health", "110")
	await js("__zustand.store.getState().earn(7)")
	await expect_text("coins", "7")
	var renders: Dictionary = await js("__zustand.renders")
	if renders != {"coins": 3, "health": 2}:
		await fail("components rendered for state they don't select: %s" % renders)
