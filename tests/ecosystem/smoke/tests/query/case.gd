extends "res://smoke/package_case.gd"

func smoke_id() -> String:
	return "ecosystem-query"

func run() -> void:
	await expect_text("total", "30")
	await expect_text("best", "20")
	var requests: Dictionary = await js("__query.requests")
	if requests.scores != 2:
		await fail("two components and one retry made %d requests instead of 2" % requests.scores)
	await click("add")
	await expect_text("total", "60")
	await expect_text("best", "30")
	requests = await js("__query.requests")
	if requests != {"scores": 3, "add": 1}:
		await fail("the mutation made these requests: %s" % requests)
