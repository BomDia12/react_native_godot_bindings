func run(t) -> void:
	await t.show("Previous states:")
	var host: Node = t.get_tree().root.get_children(true).filter(func(node): return node.is_class("RNHostLifecycle"))[0]
	host.notification(Node.NOTIFICATION_APPLICATION_PAUSED)
	await t.wait_until(func(): return t.target("previous-states").get_text() == "background", "the background state")
	host.notification(Node.NOTIFICATION_APPLICATION_RESUMED)
	await t.wait_until(func(): return t.target("previous-states").get_text() == "background, active", "the active state")

	await t.show("Memory Warnings")
	ReactNativeHost.notify_memory_pressure()
	await t.wait_for_text("1")
