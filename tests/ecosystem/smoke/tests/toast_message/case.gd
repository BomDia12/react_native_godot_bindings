extends "res://smoke/package_case.gd"

func smoke_id() -> String:
	return "ecosystem-toast-message"

func events() -> Array:
	return await js("__toast.events")

func shown() -> bool:
	return is_equal_approx(view("toastAnimatedContainer").modulate.a, 1.0) and view("toastAnimatedContainer").get_global_rect().position.y >= 40

func hidden() -> bool:
	return is_zero_approx(view("toastAnimatedContainer").modulate.a)

func run() -> void:
	await click("show_briefly")
	await wait_until(shown, "the toast to slide in")
	await expect_text("toastText1", "Saved")
	await wait_until(func(): return await events() == ["show", "hide"] and hidden(), "the toast to hide itself")

	await click("show")
	await wait_until(shown, "the second toast to slide in")
	await click("toastTouchableContainer")
	await wait_until(func(): return (await events()).back() == "press", "the toast's press")
	await drag(center("toastTouchableContainer"), Vector2(0, -60))
	await wait_until(func(): return (await events()).back() == "hide" and hidden(), "a swipe to dismiss the toast")
