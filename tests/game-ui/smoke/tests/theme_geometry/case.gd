extends "res://smoke/game_test.gd"

func smoke_id() -> String:
	return "game-theme-geometry"

func dimensions() -> Dictionary:
	return (await fixture()).get("dimensions", {})

func color_scheme() -> String:
	return await js("nativeModuleProxy.Appearance.getColorScheme()")

func lifecycle() -> Node:
	for child in get_tree().root.get_children(true):
		if child.get_class() == "RNHostLifecycle":
			return child
	return null

func display_reads() -> int:
	return int(ReactNativeHost.get_service_stats().display_reads)

# The host's frame handler runs before this case resumes from a frame, and the
# frame clock and Application services share one reading per frame.
func check_display_change_reads_once() -> void:
	await frames(1)
	var before := display_reads()
	get_tree().root.propagate_notification(NOTIFICATION_WM_DPI_CHANGE)
	await frames(1)
	var after := display_reads()
	var read_usec := Time.get_ticks_usec()
	check(after == before + 1, "A DPI change did not read the display again exactly once")
	await frames(10)
	# A slow runner can take a second over ten frames, which reads again by design.
	if Time.get_ticks_usec() - read_usec < 900000:
		check(display_reads() == after, "Frames without a window change read the display again")

func hud_theme(background: Color, accent: Color) -> Theme:
	var theme := Theme.new()
	theme.set_color("background", "Hud", background)
	theme.set_color("accent", "Hud", accent)
	theme.set_color("hud_frame", "Control", accent)
	return theme

# A view that paints nothing has no style box of its own.
func background(control: Control) -> Color:
	var style := control.get_theme_stylebox("panel") as RNStyleBox
	return Color.TRANSPARENT if style == null else style.get_bg_color()

func check_theme_colors(backdrop: Color, accent: Color, label: String) -> void:
	var editor: LineEdit = target("theme-input").get_child(0)
	# React mounts the View around it as the sibling before it, unless the View
	# was flattened away for painting nothing.
	var first: Control = target("theme-inside").get_parent().get_child(0)
	var drawn := {
		"background": [background(first), backdrop],
		"border": [target("theme-border").get_theme_stylebox("panel").get_border_color(SIDE_LEFT), accent],
		"inherited background": [background(target("theme-inherited")), accent],
		"unknown background": [background(target("theme-unknown")), Color(0, 0, 0, 0)],
		"text": [target("theme-text").get_text_color(), accent],
		"input text": [editor.get_theme_color("font_color"), accent],
		"input placeholder": [editor.get_theme_color("font_placeholder_color"), accent],
		"input cursor": [editor.get_theme_color("caret_color"), accent],
		"input selection": [editor.get_theme_color("selection_color"), accent],
		"switch": [target("theme-switch").self_modulate, accent],
		"indicator": [target("theme-indicator").self_modulate, accent],
		"image": [target("theme-image").self_modulate, accent],
		"image with a transparent tint": [target("transparent-tint").self_modulate, Color(0, 0, 0, 0)],
	}
	for part in drawn:
		check(drawn[part][0].is_equal_approx(drawn[part][1]), "%s: the %s is %s, not %s" % [label, part, drawn[part][0], drawn[part][1]])

func check_platform_colors() -> void:
	var root := ReactNativeRootView.new()
	root.application_key = "ThemeColors"
	root.theme = hud_theme(Color.TRANSPARENT, Color.RED)
	root.size = Vector2(300, 300)
	add_child(root)
	if not await wait_until(func(): return target("theme-image") != null, "the theme colors to mount"):
		return
	check_theme_colors(Color.TRANSPARENT, Color.RED, "First theme")
	var renders: int = (await fixture()).themeColorRenders
	root.theme = hud_theme(Color.BLUE, Color.GREEN)
	await frames(2)
	check_theme_colors(Color.BLUE, Color.GREEN, "New theme")
	root.theme.set_color("background", "Hud", Color.WHITE)
	await frames(2)
	check_theme_colors(Color.WHITE, Color.GREEN, "Changed theme")
	check((await fixture()).themeColorRenders == renders, "A theme change rendered the component again")
	root.queue_free()

func run() -> void:
	var original_locale := TranslationServer.get_locale()
	var original_scheme := await color_scheme()
	var original_window_size := get_window().size
	var metrics := await dimensions()
	# The system would run the programs that paths and file URLs name.
	for url in ["missing-scheme", "C:\\\\Windows\\\\notepad.exe", "file:///usr/bin/true", "FILE:///usr/bin/true", "/usr/bin/true:", "-a:b"]:
		var opened = await js_settled("nativeModuleProxy.LinkingManager.openURL('%s')" % url)
		check(opened is Dictionary and opened.get("error") == "E_VALIDATION", "Linking opened %s: %s" % [url, opened])
	if DisplayServer.get_name() == "headless":
		var rejected := 0
		for expression in ["nativeModuleProxy.Clipboard.getString()", "nativeModuleProxy.Vibration.vibrate(400)", "nativeModuleProxy.LinkingManager.openURL('https://localhost')"]:
			var result = await js_settled(expression)
			rejected += 1 if result is Dictionary and result.get("error") == "E_UNSUPPORTED" else 0
		check(rejected == 3, "Unavailable host services did not reject explicitly")
	else:
		var previous = await js_settled("nativeModuleProxy.Clipboard.getString()")
		await js("nativeModuleProxy.Clipboard.setString('native clipboard')")
		check(await js_settled("nativeModuleProxy.Clipboard.getString()") == "native clipboard", "Native clipboard round trip failed")
		await js("nativeModuleProxy.Clipboard.setString(%s)" % JSON.stringify(previous if previous is String else ""))
		await check_open_url()
	var text_id := target("scaled-text").get_instance_id()
	var editor_id := target("inventory-editor").get_child(0).get_instance_id()
	panels[0].position += Vector2(20, 10)
	panels[0].size = Vector2(200, 48)
	await action("scheme", ["dark"])
	ProjectSettings.set_setting("react_native/text/font_scale", 2.0)
	if not await wait_until(func(): return (await dimensions()).get("fontScale") == 2.0 and target("scaled-text").get_font_size() == 40, "the font scale to reach React and native text"):
		return
	var scaled := await dimensions()
	check(scaled.width == metrics.width and scaled.height == metrics.height, "Small root changed application Dimensions")
	check(target("scaled-text").get_instance_id() == text_id, "Font scaling replaced unchanged React text")
	check(target("inventory-editor").get_child(0).get_instance_id() == editor_id, "Metrics update replaced editor identity")
	check(target("imported-font").get_font_size() == 44, "Imported font scale was not consumed")
	check(await color_scheme() == "dark", "Explicit Appearance override did not reach native services")

	await action("scheme", ["unspecified"])
	get_tree().paused = true
	process_mode = Node.PROCESS_MODE_ALWAYS
	inventory_root.process_mode = Node.PROCESS_MODE_ALWAYS
	ProjectSettings.set_setting("react_native/text/font_scale", 1.0)
	if not await wait_until(func(): return (await dimensions()).get("fontScale") == 1.0, "real-time services while the game is paused"):
		return
	check(await color_scheme() == original_scheme, "The unspecified Appearance override did not restore the system scheme")
	var follow_system = ProjectSettings.get_setting("react_native/appearance/follow_system", false)
	var project_scheme = ProjectSettings.get_setting("react_native/appearance/color_scheme", "light")
	var other_scheme := "light" if original_scheme == "dark" else "dark"
	ProjectSettings.set_setting("react_native/appearance/follow_system", false)
	ProjectSettings.set_setting("react_native/appearance/color_scheme", other_scheme)
	if not await wait_until(func(): return await color_scheme() == other_scheme, "the project color scheme to reach Appearance"):
		return
	ProjectSettings.set_setting("react_native/appearance/follow_system", follow_system)
	ProjectSettings.set_setting("react_native/appearance/color_scheme", project_scheme)
	if not await wait_until(func(): return await color_scheme() == original_scheme, "the project's own scheme settings to reach Appearance again"):
		return
	lifecycle().notification(NOTIFICATION_APPLICATION_PAUSED)
	if not await wait_until(func(): return await js("nativeModuleProxy.AppState.getConstants().initialAppState") == "background", "the application pause to reach AppState"):
		return
	lifecycle().notification(NOTIFICATION_APPLICATION_RESUMED)
	get_tree().paused = false

	get_window().size = Vector2i(1200, 800)
	if not await wait_until(func(): return (await dimensions()).get("width") == get_window().get_visible_rect().size.x, "the window resize to reach public metrics"):
		return
	check((await dimensions()).width != metrics.width, "Application geometry remained a fixed bootstrap value")
	get_window().size = original_window_size

	inventory_root.layout_direction = Control.LAYOUT_DIRECTION_RTL
	if not await wait_until(func(): return target("inventory-editor").get_child(0).is_layout_rtl(), "the authored root direction to reach the native editor"):
		return
	inventory_root.layout_direction = Control.LAYOUT_DIRECTION_INHERITED
	TranslationServer.set_locale("ar")
	if not await wait_until(func(): return await js("nativeModuleProxy.I18nManager.getConstants().isRTL") == true and target("inventory-editor").get_child(0).is_layout_rtl(), "locale RTL to reach React and the native editor"):
		return
	TranslationServer.set_locale(original_locale)
	await check_display_change_reads_once()
	await check_platform_colors()

# Puts a stand-in for the system's URL opener first in PATH.
func check_open_url() -> void:
	var opened := ProjectSettings.globalize_path("user://opened-url")
	OS.set_environment("OPENED_URL_FILE", opened)
	OS.set_environment("PATH", ProjectSettings.globalize_path("res://smoke/tests/theme_geometry/bin") + ":" + OS.get_environment("PATH"))
	check(await js_settled("nativeModuleProxy.LinkingManager.openURL('https://localhost/?item=1')") == true, "Linking did not open a URL")
	await wait_until(func(): return FileAccess.file_exists(opened) and FileAccess.get_file_as_string(opened) == "https://localhost/?item=1", "the system to receive the URL")
	DirAccess.remove_absolute(opened)
