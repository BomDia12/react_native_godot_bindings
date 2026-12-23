extends "res://smoke/package_case.gd"

func smoke_id() -> String:
	return "ecosystem-calendars"

func day_color(day: String) -> Color:
	return (view("calendar.day_" + day).get_theme_stylebox("panel") as RNStyleBox).get_bg_color()

func run() -> void:
	await expect_text("calendar.header.title", "January 2026")
	await click("calendar.day_2026-01-20")
	await expect_text("selected", "2026-01-20")
	await wait_until(func(): return day_color("2026-01-20").is_equal_approx(Color("ff8800")), "the selected day to be marked")

	await click("calendar.day_2026-01-02")
	await pause(0.3)
	if text("selected") != "2026-01-20":
		await fail("a day before minDate was selected")

	await click("calendar.header.rightArrow")
	await expect_text("calendar.header.title", "February 2026")
	await expect_text("month", "2026-2")
	await drag(center("calendar.day_2026-02-11"), Vector2(150, 0))
	await expect_text("calendar.header.title", "January 2026")
