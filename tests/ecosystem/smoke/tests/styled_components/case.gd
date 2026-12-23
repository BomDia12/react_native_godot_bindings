extends "res://smoke/package_case.gd"

func smoke_id() -> String:
	return "ecosystem-styled-components"

func background(test_id: String) -> Color:
	return (view(test_id).get_theme_stylebox("panel") as RNStyleBox).get_bg_color()

func run() -> void:
	await wait_until(func(): return view("title") != null and view("title").size.y > 0, "the card to lay out")
	if view("narrow").size.x != 150 or view("wide").size.x != 300:
		await fail("the cards are %s and %s wide" % [view("narrow").size.x, view("wide").size.x])
	if view("title").global_position - view("wide").global_position != Vector2(20, 10):
		await fail("the title sits at %s in its card" % (view("title").global_position - view("wide").global_position))
	if view("title").get_font_size() != 24:
		await fail("the title's font size is %d" % view("title").get_font_size())
	if not background("wide").is_equal_approx(Color("ffeecc")) or not view("title").get_text_color().is_equal_approx(Color("112233")):
		await fail("the day theme shows %s on %s" % [view("title").get_text_color(), background("wide")])
	await click("toggle")
	await wait_until(func(): return background("wide").is_equal_approx(Color("112233")) and view("title").get_text_color().is_equal_approx(Color("ffeecc")), "the night theme")
