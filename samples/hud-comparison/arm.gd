extends Node

# What every arm shares: the world, and what the scenario and probe ask of it.
const Layout = preload("res://layout.gd")
const World = preload("res://world.gd")

var world: Node2D
var kind := ""

func _init() -> void:
	world = World.new()
	world.name = "World"
	add_child(world)

func is_ready() -> bool:
	return world.is_node_ready()

func display(_first_row: int) -> Dictionary:
	return {}

func displayed_fraction(_index: int) -> float:
	return -1.0

func fraction_tolerance(_index: int) -> float:
	return 0.0
