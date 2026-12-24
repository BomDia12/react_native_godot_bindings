extends Control

# Takes the root that shows it out of the scene once it has left the tree itself.

func _ready() -> void:
	var root := get_parent()
	while not root is ReactNativeRootView:
		root = root.get_parent()
	tree_exited.connect(func():
		if root.is_inside_tree():
			root.get_parent().remove_child(root))
