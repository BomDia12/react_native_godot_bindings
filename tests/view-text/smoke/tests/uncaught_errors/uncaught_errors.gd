extends "res://smoke/support/smoke_case.gd"

func smoke_id() -> String:
	return "uncaught-errors"

func validate_smoke():
	for message in ["uncaught first", "uncaught second"]:
		await js("__throwLater(%s)" % JSON.stringify(message))
		var failure := await wait_until(func():
			var error := ReactNativeHost.get_last_error()
			return error.begins_with("Error: " + message) and error.contains("\n    at "),
			"'%s' and its stack to be the last error" % message)
		if not failure.is_empty():
			return "%s, not '%s'" % [failure, ReactNativeHost.get_last_error()]
	return ""
