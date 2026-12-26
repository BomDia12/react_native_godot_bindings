# A PanResponder around the ScrollView takes the drags beyond x = 150.
func run(t) -> void:
	await t.show("JSResponderHandlerExample")
	var scroll: ScrollContainer = t.target("scroll_view")
	await drag_up(t, scroll, 50)
	var scrolled := scroll.scroll_vertical
	t.check(scrolled > 50, "a drag did not scroll")
	await t.wait_until(func(): return not scroll.is_processing_internal(), "the scrolling to stop")
	scrolled = scroll.scroll_vertical
	await drag_up(t, scroll, 250)
	t.check(scroll.scroll_vertical < scrolled + 60, "a drag scrolled %d points while a view around it was the responder" % (scroll.scroll_vertical - scrolled))

# ScrollContainer drags with touches only.
func drag_up(t, scroll: Control, x: float) -> void:
	var from := scroll.global_position + Vector2(x, scroll.size.y - 10)
	t.touch(from, true)
	await t.drag(from, from - Vector2(0, 150), 15, true)
	t.touch(from - Vector2(0, 150), false)
	await t.frames(5)
