extends "res://smoke/game_test.gd"

func smoke_id() -> String:
	return "game-reload-quit"

# Quits while the new runtime still mounts the HUD after a hard reload, which
# must leave nothing behind at exit.
func run() -> void:
	ReactNativeHost.reload()
	await frames(3)
