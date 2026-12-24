extends Control

# Frees the roots of a group when it leaves the tree.

func _exit_tree() -> void:
	for root in get_tree().get_nodes_in_group("evicted"):
		root.free()
