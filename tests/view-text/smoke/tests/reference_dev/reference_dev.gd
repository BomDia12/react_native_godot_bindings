extends "res://smoke/support/dev_server_case.gd"

const ReferenceChecks := preload("res://smoke/support/reference_checks.gd")

func smoke_id() -> String:
	return "reference-dev"

func ready_to_validate():
	return await js("typeof __reference?.motion?.start") == "object"

func validate_smoke():
	return await ReferenceChecks.new(self).run()
