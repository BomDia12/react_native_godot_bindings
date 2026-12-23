func run(t) -> void:
	await t.show("Live Re-Write (<sp>  ->  '_') + maxLength")
	var editor := await focus(t, "rewrite_sp_underscore_input")
	t.type("a b c")
	await t.wait_until(func(): return editor.text == "a_b_c", "JavaScript to rewrite the text")
	t.check(editor.caret_column == 5, "rewriting moved the caret to %d" % editor.caret_column)
	t.type("d".repeat(30))
	await t.wait_until(func(): return t.text("0") != null, "the text to reach its limit")
	t.check(editor.text.length() == 20, "maxLength let %d characters in" % editor.text.length())

	await t.show("Live Re-Write (no spaces allowed) and clear")
	editor = await focus(t, "rewrite_clear_input")
	t.type("a b")
	await t.wait_until(func(): return editor.text == "ab", "JavaScript to drop the space")
	await t.tap(t.center(t.target("rewrite_clear_button")))
	await t.wait_until(func(): return editor.text == "", "clear to empty the input")

	for imperative in ["", "Imperative"]:
		await t.show("Text selection & cursor placement" + (" (imperative)" if imperative else ""))
		editor = await focus(t, "singleline%s-text-input" % imperative)
		var length: int = editor.text.length()
		await t.tap(t.center(t.target("singleline%s-select-all" % imperative)))
		await t.wait_until(func(): return editor.get_selected_text() == editor.text, "the whole text to be selected")
		await t.wait_until(func(): return t.target("singleline%s-selection" % imperative).get_text().ends_with("{start:0,end:%d}" % length), "onSelectionChange")
		await t.tap(t.center(t.target("singleline%s-cursor-start" % imperative)))
		await t.wait_until(func(): return not editor.has_selection() and editor.caret_column == 0, "the caret to move to the start")

func focus(t, id: String) -> Control:
	var editor: Control = t.controls(func(control): return control is LineEdit or control is TextEdit, t.target(id))[0]
	await t.tap(t.center(editor))
	await t.wait_until(func(): return editor.has_focus(), "%s to take focus" % id)
	return editor
