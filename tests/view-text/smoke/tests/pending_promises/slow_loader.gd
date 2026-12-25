extends ResourceFormatLoader

# Loads an audio stream after the runtime that asked for it has had time to end.

func _get_recognized_extensions() -> PackedStringArray:
	return ["slowaudio"]

func _handles_type(type: StringName) -> bool:
	return type == &"AudioStream" or type == &"Resource"

func _get_resource_type(path: String) -> String:
	return "AudioStreamGenerator" if path.get_extension() == "slowaudio" else ""

func _exists(path: String) -> bool:
	return path.get_extension() == "slowaudio"

func _load(_path: String, _original_path: String, _use_sub_threads: bool, _cache_mode: int) -> Variant:
	OS.delay_msec(2000)
	return AudioStreamGenerator.new()
