extends Node

func _ready() -> void:
	var node := get_parent()
	while not node is ReactNativeRootView:
		node = node.get_parent()
	node.get_parent().remove_child(node)
