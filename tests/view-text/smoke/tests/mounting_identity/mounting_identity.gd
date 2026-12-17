extends ReactNativeRootView

const TIMEOUT_MSEC := 10000

var original_ids := {}
var authored_in_row: Control

func fail(message: String) -> void:
	printerr("RN_SMOKE_FAILED: mounting-identity: %s" % message)
	get_tree().quit(1)

func action(name: String) -> void:
	await ReactNativeHost.evaluate("__godotTransactionAction(%s)" % JSON.stringify(name))

func wait_until(condition: Callable, label: String) -> bool:
	var scale := maxf(1.0, OS.get_environment("RN_SMOKE_TIMEOUT_SCALE").to_float())
	var deadline := Time.get_ticks_msec() + int(TIMEOUT_MSEC * scale)
	while Time.get_ticks_msec() < deadline:
		if not has_node("AuthoredChild"):
			fail("mounting deleted the authored Godot child")
			return false
		if authored_in_row != null and authored_in_row.get_index() != 0:
			fail("mounting moved the row's authored child to index %d" % authored_in_row.get_index())
			return false
		if condition.call():
			return true
		await get_tree().process_frame
	fail("timed out waiting for %s" % label)
	return false

func row() -> Control:
	return get_native_node("row")

func find_label(node: Node, text: String) -> Control:
	if node.is_class("RNTextControl") and node.get_text() == text:
		return node
	for child in node.get_children():
		var found := find_label(child, text)
		if found != null:
			return found
	return null

# Upstream flattening hoists an item's Text next to its bordered View unless
# the View has to contain it, so a panel is matched to its label by geometry.
func item_panel(text: String) -> Panel:
	var label := find_label(row(), text)
	if label == null:
		return null
	if label.get_parent() != row():
		return label.get_parent()
	for child in row().get_children():
		if child is Panel and child.get_rect().encloses(label.get_rect()):
			return child
	return null

func item_order() -> Array[String]:
	var result: Array[String] = []
	for child in row().get_children():
		for label in [child] + child.get_children():
			if label.is_class("RNTextControl"):
				result.append(label.get_text())
	return result

func record_id(text: String) -> void:
	original_ids[text.trim_suffix("*")] = [item_panel(text).get_instance_id(), find_label(row(), text).get_instance_id()]

func identity_matches(texts: Array) -> bool:
	for text in texts:
		var panel := item_panel(text)
		var label := find_label(row(), text)
		if panel == null or label == null or original_ids.get(text.trim_suffix("*"), []) != [panel.get_instance_id(), label.get_instance_id()]:
			return false
	return true

func is_deleted(id: int) -> bool:
	var node := instance_from_id(id) as Node
	return node == null or not node.is_inside_tree()

func _ready() -> void:
	_run.call_deferred()

func _run() -> void:
	if not await wait_until(func(): return row() != null and item_order() == ["alpha", "beta", "gamma"], "the initial items"):
		return
	authored_in_row = Control.new()
	row().add_child(authored_in_row)
	row().move_child(authored_in_row, 0)
	for text in ["alpha", "beta", "gamma"]:
		record_id(text)

	await action("update-leaf")
	if not await wait_until(func(): return item_panel("alpha*") != null, "the leaf update"):
		return
	if not identity_matches(["alpha*", "beta", "gamma"]):
		fail("leaf update replaced a retained host")
		return

	await action("reorder")
	if not await wait_until(func(): return item_order() == ["gamma", "alpha*", "beta"], "the reorder"):
		return
	if not identity_matches(["alpha*", "beta", "gamma"]):
		fail("sibling reorder replaced a retained host")
		return

	var removed_ids: Array = original_ids["beta"]
	await action("remove")
	if not await wait_until(func(): return item_order() == ["gamma", "alpha*"], "the removal"):
		return
	if not await wait_until(func(): return removed_ids.all(is_deleted), "the removed host to leave the tree"):
		return
	if not identity_matches(["alpha*", "gamma"]):
		fail("sibling removal replaced a survivor")
		return

	await action("insert")
	if not await wait_until(func(): return item_order() == ["gamma", "delta", "alpha*"], "the insertion"):
		return
	if not identity_matches(["alpha*", "gamma"]):
		fail("sibling insertion replaced a survivor")
		return

	item_panel("alpha*").grab_focus()
	await action("style")
	if not await wait_until(func(): return item_order() == ["alpha*", "gamma", "delta"] and is_equal_approx(item_panel("alpha*").size.x, 72.0), "the style update"):
		return
	if not identity_matches(["alpha*", "gamma"]) or get_viewport().gui_get_focus_owner() != item_panel("alpha*"):
		fail("style update replaced the focused host: identity=%s focus=%s panel=%s" % [identity_matches(["alpha*", "gamma"]), get_viewport().gui_get_focus_owner(), item_panel("alpha*")])
		return
	var background: Color = item_panel("alpha*").get_theme_stylebox("panel").get_bg_color()
	if not background.is_equal_approx(Color(1, 0, 0)):
		fail("the background update painted %s" % background)
		return

	var moved: Control = get_native_node("moved")
	var wrapper_id := moved.get_parent().get_instance_id()
	await action("unwrap")
	if not await wait_until(func(): return is_deleted(wrapper_id) and is_instance_valid(moved) and moved.get_parent() == row() and moved.get_index() == row().get_child_count() - 1, "the flattened wrapper to give its child to the end of the row"):
		return
	if get_native_node("moved") != moved:
		fail("a child moved out of a deleted parent was replaced")
		return

	await ReactNativeHost.evaluate("__godotTransactionSetNativeProps()")
	if not await wait_until(func(): return is_equal_approx(item_panel("alpha*").modulate.a, 0.4), "setNativeProps"):
		return

	var row_width := row().size.x
	size.x += 40.0
	if not await wait_until(func(): return is_equal_approx(row().size.x, row_width + 40.0), "the row to follow the root's resize"):
		return
	if not identity_matches(["alpha*", "gamma"]):
		fail("root resize replaced a retained host")
		return
	print("RN_SMOKE_OK: mounting-identity")
	get_tree().quit(0)
