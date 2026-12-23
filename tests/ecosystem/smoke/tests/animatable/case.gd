extends "res://smoke/package_case.gd"

func smoke_id() -> String:
	return "ecosystem-animatable"

func events() -> Array:
	return await js("__animatable.events")

func run() -> void:
	await wait_until(func(): return view("box") != null and view("box").modulate.a > 0.1 and view("box").modulate.a < 0.9, "fadeIn to be under way")
	await wait_until(func(): return is_equal_approx(view("box").modulate.a, 1.0), "fadeIn to end")
	await wait_until(func(): return await events() == ["fadeIn:begin", "fadeIn:true"], "the animation callbacks")

	var start := view("box").get_global_rect().position.x
	await click("slide")
	await wait_until(func(): return view("box").get_global_rect().position.x > start + 10, "slideOutRight to move the box")
	await wait_until(func(): return (await events()).back() == "slideOutRight:true", "slideOutRight to resolve")

	await click("widen")
	await wait_until(func(): return view("bar").size.x > 110 and view("bar").size.x < 290, "the width transition to be under way")
	await wait_until(func(): return is_equal_approx(view("bar").size.x, 300), "the width transition to end")
