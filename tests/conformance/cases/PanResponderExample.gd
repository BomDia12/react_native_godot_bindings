func run(t) -> void:
	await t.show("Basic gesture handling")
	var circle: Control = t.first(func(control): return control.size == Vector2(80, 80))
	var start: Vector2 = t.center(circle)
	t.mouse(start, true)
	await t.drag(start, start + Vector2(60, 40))
	t.mouse(start + Vector2(60, 40), false)
	await t.wait_until(func(): return t.center(circle).is_equal_approx(start + Vector2(60, 40)), "the circle to follow the pointer")
