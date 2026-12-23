func run(t) -> void:
	await t.show("<ScrollView>")
	var scroll: ScrollContainer = t.target("scroll_vertical")
	var end := scroll.get_v_scroll_bar().max_value - scroll.get_v_scroll_bar().page
	await t.tap(t.center(t.target("scroll_to_bottom_button")))
	await t.wait_until(func(): return scroll.scroll_vertical >= end - 1, "scrollToEnd to reach the end")
	await t.tap(t.center(t.target("scroll_to_top_button")))
	await t.wait_until(func(): return scroll.scroll_vertical == 0, "scrollTo to reach the top")

	await t.show("<ScrollView> (contentOffset = {x: 100, y: 0})")
	t.check(t.first(func(control): return control is ScrollContainer and control.scroll_horizontal == 100) != null, "contentOffset did not scroll")

	await t.show("<ScrollView> Multiple Sticky Headers")
	scroll = t.target("scroll_multiple_sticky_headers")
	scroll.scroll_vertical = 200
	await t.wait_until(func(): return scroll.scroll_vertical == 200, "the list to scroll")

	await t.show("<ScrollView> touchable children overflow content container (horizontal = true)")
	var item: Control = t.target("touchable_item_3")
	var before: Color = background(item)
	await t.tap(t.center(item))
	await t.wait_until(func(): return background(item) != before, "an item to answer a touch")

func background(control: Control) -> Color:
	return control.get_theme_stylebox("panel").get_bg_color()
