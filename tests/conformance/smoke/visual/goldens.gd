# Compares what a display shows with the images in goldens/. --visual-update
# writes them, and --visual-output=<dir> receives the ones that differ.
extends "res://smoke/rntester_test.gd"

const GOLDENS := "res://smoke/visual/goldens"
# The largest root mean square of the color difference, out of 255, in any block
# of this many pixels, so that a small mistake counts in a large image.
const MAX_ERROR := 4.0
const BLOCK := 50
const EXAMPLES := {
	"BackgroundImageExample": ["Linear Gradient with Multiple Colors", "Radial Gradient", "Gradient with Background Repeat", "Gradient with Background Position", "Multiple Gradients", "Gradient with Borders"],
	"BorderExample": ["Corner Radii (Percentages)", "Curved border(Left|Right|Bottom|Top)Width", "Child clipping with radius"],
	"TransformExample": ["Translate, Rotate, Scale", "Rotate", "Translate Percentage"],
	"ViewExample": ["Opacity", "ZIndex"],
	"SwitchExample": ["Custom colors can be provided"],
}
const RTL_EXAMPLES := {
	"RTLExample": ["A Simple List Item Layout", "Working With Icons", "Padding Start/End", "Margin Start/End", "Position Start/End", "Border Width Start/End", "Border Color Start/End", "Border Radii Start/End"],
}

@export var right_to_left := false

# The runtime reads the direction when the root view starts it, before _ready.
func _enter_tree() -> void:
	if right_to_left:
		ProjectSettings.set_setting("react_native/i18n/force_rtl", true)
		$Root.layout_direction = Control.LAYOUT_DIRECTION_RTL

func run() -> void:
	var examples := RTL_EXAMPLES if right_to_left else EXAMPLES
	for key: String in examples:
		for title: String in examples[key]:
			await show_example(key, title)
			await compare(root, "%s-%s" % [key, RegEx.create_from_string("[^A-Za-z0-9]+").sub(title, "-", true).trim_suffix("-")])
	if not right_to_left:
		await run_densities()

# The same gallery at three pixel densities, the last time in a window whose
# density is not the main window's.
func run_densities() -> void:
	await js("__rnTester.show(null)")
	for scale: float in [1.0, 1.5, 2.0]:
		get_window().content_scale_factor = scale
		var gallery := add_gallery(self)
		await compare(gallery, "DensityGallery-%s" % scale)
		gallery.queue_free()
	get_window().content_scale_factor = 1.0
	get_viewport().gui_embed_subwindows = false
	var window := Window.new()
	window.size = Vector2i(400, 300)
	window.position = Vector2i(100, 100)
	window.content_scale_factor = 1.5
	add_child(window)
	await compare(add_gallery(window), "DensityGallery-1.5")
	window.queue_free()

func add_gallery(parent: Node) -> ReactNativeRootView:
	var gallery := ReactNativeRootView.new()
	gallery.application_key = "DensityGallery"
	gallery.size = Vector2(200, 180)
	parent.add_child(gallery)
	context = "DensityGallery at %s in %s: " % [gallery.get_window().content_scale_factor, parent.name]
	return gallery

func compare(view: ReactNativeRootView, file: String) -> void:
	var actual := await settled_image(view)
	if actual == null:
		return
	var path := GOLDENS.path_join(file + ".png")
	var arguments := OS.get_cmdline_user_args()
	if arguments.has("--visual-update"):
		actual.save_png(ProjectSettings.globalize_path(path))
		return
	var golden := Image.load_from_file(path) if FileAccess.file_exists(path) else null
	if golden != null and golden.get_size() == actual.get_size():
		golden.convert(actual.get_format())
		var error := largest_error(actual, golden)
		if error <= MAX_ERROR:
			return
		failures.append("%sdiffers from %s.png by %.2f" % [context, file, error])
	else:
		failures.append("%s%s.png is %s, not %s" % [context, file, "missing" if golden == null else str(golden.get_size()), actual.get_size()])
	for argument in arguments:
		if argument.begins_with("--visual-output="):
			actual.save_png(argument.trim_prefix("--visual-output=").path_join(file + ".png"))

func largest_error(actual: Image, golden: Image) -> float:
	var largest := 0.0
	for y in range(0, actual.get_height(), BLOCK):
		for x in range(0, actual.get_width(), BLOCK):
			var block := Rect2i(x, y, BLOCK, BLOCK).intersection(Rect2i(Vector2i(), actual.get_size()))
			largest = maxf(largest, actual.get_region(block).compute_image_metrics(golden.get_region(block), false).root_mean_squared)
	return largest

# What the view shows once two frames in a row match and are not blank.
func settled_image(view: ReactNativeRootView) -> Image:
	var region := Rect2i(view.get_viewport().get_final_transform() * view.get_global_rect())
	var previous: Image = null
	var deadline := Time.get_ticks_msec() + WAIT_MSEC
	while Time.get_ticks_msec() < deadline:
		await RenderingServer.frame_post_draw
		var current := view.get_viewport().get_texture().get_image().get_region(region)
		if previous != null and current.get_data() == previous.get_data() and not is_blank(current):
			return current
		previous = current
	failures.append(context + "did not settle")
	return null

func is_blank(image: Image) -> bool:
	var metrics := image.compute_image_metrics(filled(image), false)
	return metrics.max == 0

func filled(image: Image) -> Image:
	var result := Image.create(image.get_width(), image.get_height(), false, image.get_format())
	result.fill(image.get_pixel(0, 0))
	return result
