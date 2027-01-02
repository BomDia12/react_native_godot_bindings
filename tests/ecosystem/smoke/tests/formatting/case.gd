extends "res://smoke/package_case.gd"

func smoke_id() -> String:
	return "ecosystem-formatting"

func run() -> void:
	await expect_text("gold", "1,250,000.5")
	await expect_text("price", "R$1,250,000.50")
	await expect_text("saved", "December 31, 2026 8:30 PM")
	await click("portuguese")
	await expect_text("gold", "1.250.000,5")
	await expect_text("price", "R$\u00a01.250.000,50")
	await expect_text("saved", "31 de dezembro de 2026 às 20:30")
