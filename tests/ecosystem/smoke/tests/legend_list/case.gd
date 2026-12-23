extends "res://smoke/package_case.gd"

func smoke_id() -> String:
	return "ecosystem-legend-list"

func offset_in_list(row: int) -> float:
	return view("cell_%d" % row).global_position.y - view("list").global_position.y

func run() -> void:
	await wait_until(func(): return view("cell_3") != null and is_equal_approx(view("cell_3").global_position.y - view("cell_0").global_position.y, 120), "cells of different heights to lay out")
	await wheel_until("list", func(): return view("cell_100") != null, "wheel scrolling to reach row 100")
	var cells: Dictionary = await js("__list.cells")
	if cells.mounts > 60:
		await fail("the list mounted %d cells to show about 100 rows instead of recycling them" % cells.mounts)

	await js("__list.scrollToIndex(50)")
	await wait_until(func(): return view("cell_50") != null and is_zero_approx(offset_in_list(50)), "scrollToIndex to show row 50 at the top")
	await wait_until(func(): return await js("__list.scrolledTo") == 50, "the list to finish scrolling")
	await js("__list.prepend()")
	await wait_until(func(): return await js("__list.rows") == 400, "rows to be added above")
	await pause(0.5)
	if view("cell_50") == null or not is_zero_approx(offset_in_list(50)):
		await fail("rows added above moved the visible ones")

	await js("__list.scrollToIndex(399)")
	await wait_until(func(): return await js("__list.rows") == 600, "onEndReached to load another page")
