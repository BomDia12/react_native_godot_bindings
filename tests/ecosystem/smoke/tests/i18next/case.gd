extends "res://smoke/package_case.gd"

func smoke_id() -> String:
	return "ecosystem-i18next"

func expect_texts(expected: Dictionary) -> void:
	for test_id in expected:
		await expect_text(test_id, expected[test_id])

func run() -> void:
	await expect_texts({"welcome": "Welcome, Ana", "one": "1 coin", "three": "3 coins", "five": "5 coins", "hint": "Press P to pause"})
	await click("polish")
	await expect_texts({"welcome": "Witaj, Ana", "one": "1 moneta", "three": "3 monety", "five": "5 monet", "hint": "Naciśnij P, aby wstrzymać"})
