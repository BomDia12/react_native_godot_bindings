extends "res://smoke/package_case.gd"

func smoke_id() -> String:
	return "ecosystem-flash-list"

func run() -> void:
	await wait_until(func(): return view("cell_3") != null and is_equal_approx(view("cell_3").global_position.y - view("cell_0").global_position.y, 120), "cells of different heights to lay out")
	await wheel_until("list", func(): return view("cell_100") != null, "wheel scrolling to reach row 100")
	var cells: Dictionary = await js("__list.cells")
	if cells.mounts > 60:
		await fail("the list mounted %d cells to show about 100 rows instead of recycling them" % cells.mounts)

	await js("__list.scrollToIndex(900)")
	await wait_until(func(): return view("cell_900") != null and is_equal_approx(view("cell_900").global_position.y, view("list").global_position.y), "scrollToIndex to show row 900 at the top")
	cells = await js("__list.cells")
	if cells.mounted > 60:
		await fail("the list keeps %d of 1000 cells mounted" % cells.mounted)
