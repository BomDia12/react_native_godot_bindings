extends "res://smoke/rntester_test.gd"

func run() -> void:
	for screen: Array in await js("__rnTester.screens()"):
		await show_screen(screen)
