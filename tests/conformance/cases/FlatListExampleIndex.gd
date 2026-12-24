func run(t) -> void:
	await t.show("onEndReached")
	t.check(t.target("output").get_text() == "", "onEndReached ran before scrolling")
	# The first scroll ends at the rows rendered so far, and renders the last one.
	var bar: ScrollBar = t.target("flat_list").get_v_scroll_bar()
	var rendered := bar.max_value
	await t.tap(t.center(t.target("start_test")))
	await t.wait_until(func(): return bar.max_value > rendered, "the last row to render")
	await t.tap(t.center(t.target("start_test")))
	await t.wait_until(func(): return t.target("output").get_text() == "onEndReached", "onEndReached")
