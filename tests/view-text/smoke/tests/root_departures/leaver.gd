extends Control

# Takes the root that shows it out of the scene once it has left the tree itself,
# and puts it back when the root has the metadata "returns". With "reloads", it
# reloads the host instead.

func _ready() -> void:
	var root := get_parent()
	while not root is ReactNativeRootView:
		root = root.get_parent()
	tree_exited.connect(func():
		if root.has_meta("reloads"):
			ReactNativeHost.reload()
			return
		if root.is_inside_tree():
			var parent := root.get_parent()
			parent.remove_child(root)
			if root.has_meta("returns"):
				parent.add_child(root))
