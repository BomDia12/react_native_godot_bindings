# Only the compatibility mode lets a row grow its zero-width child, painted red.
func run(t) -> void:
	await t.show("LayoutConformance (No outer context)")
	t.check(red_widths(t) == [60.0, 60.0, 0.0], "unset, compatibility and strict gave the widths %s" % [red_widths(t)])

func red_widths(t) -> Array:
	return t.controls(func(control): return control.size.y == 30 and control.get_theme_stylebox("panel").has_method("get_bg_color") and control.get_theme_stylebox("panel").get_bg_color() == Color.RED).map(func(control): return control.size.x)
