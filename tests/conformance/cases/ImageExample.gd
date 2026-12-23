const STRETCH := [
	TextureRect.STRETCH_KEEP_ASPECT_CENTERED,
	TextureRect.STRETCH_KEEP_ASPECT_COVERED,
	TextureRect.STRETCH_SCALE,
	TextureRect.STRETCH_KEEP_ASPECT_CENTERED,
	TextureRect.STRETCH_KEEP_CENTERED,
]

func run(t) -> void:
	await t.show("Object Fit")
	var modes: Array = t.controls(func(control): return control is TextureRect).map(func(image): return image.stretch_mode)
	t.check(modes == STRETCH + STRETCH, "objectFit gave the stretch modes %s" % [modes])

	await t.show("Error Handler")
	await t.wait_until(func(): return t.text("Unsupported, corrupt or oversized image header") != null, "onError")
