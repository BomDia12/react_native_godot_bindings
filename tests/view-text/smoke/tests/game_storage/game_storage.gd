extends Node

const WAIT_MSEC := 20000
const TEST_ID := "game-storage"

var failed := false

@onready var root: ReactNativeRootView = $Root

func fail(message: String) -> void:
	if not failed:
		failed = true
		printerr("RN_SMOKE_FAILED: %s: %s" % [TEST_ID, message])
		get_tree().quit(1)

func js(code: String) -> Variant:
	return await ReactNativeHost.evaluate(code)

func wait_until(condition: Callable, label: String) -> bool:
	var deadline := Time.get_ticks_msec() + WAIT_MSEC
	while Time.get_ticks_msec() < deadline:
		if await condition.call():
			return true
		await get_tree().process_frame
	fail("timed out waiting for %s" % label)
	return false

func done() -> void:
	print("RN_SMOKE_OK: %s" % TEST_ID)
	get_tree().quit(0)

func _ready() -> void:
	_run.call_deferred()

func _run() -> void:
	for file in ["smoke.json", "save_1.backup-2.json", "corrupt.json", "legacy/storage.json", "case.json", "^case.json", "Earlier.json", "^earlier.json"]:
		DirAccess.remove_absolute("user://react_native/async_storage/" + file)
	DirAccess.make_dir_recursive_absolute("user://react_native/async_storage")
	FileAccess.open("user://react_native/async_storage/corrupt.json", FileAccess.WRITE).store_string("not json")
	# As a preview that named the file as the database wrote it.
	FileAccess.open("user://react_native/async_storage/Earlier.json", FileAccess.WRITE).store_string(JSON.stringify({"kept": "yes"}))
	if not await wait_until(func(): return await js("__godotStorage.createAsyncStorage != null"), "the bundle"):
		return
	await js("""__godotStorage.results = {};
	(async () => {
		const db = __godotStorage.createAsyncStorage('smoke');
		await db.setItem('volume', '0.5');
		await db.setItem('removed', 'x');
		await db.removeItem('removed');
		__godotStorage.results.volume = await db.getItem('volume');
		__godotStorage.results.missing = await db.getItem('missing');
		__godotStorage.results.keys = await db.getAllKeys();
		await db.setItem('volume', '0.75');
		__godotStorage.results.replaced = await db.getItem('volume');
		await __godotStorage.AsyncStorage.setItem('legacy', JSON.stringify({a: {b: 1}, c: 2, e: 'old'}));
		await __godotStorage.native.legacy_multiMerge([['legacy', JSON.stringify({a: {d: 3}, e: 'new'})]]);
		__godotStorage.results.merged = await __godotStorage.AsyncStorage.getItem('legacy');
		try {
			await __godotStorage.createAsyncStorage('../escape').setItem('a', 'b');
		} catch (error) {
			__godotStorage.results.escape = String(error.message);
		}
		__godotStorage.results.accepted = [];
		for (const name of ['', '..', 'a/b', 'a\\\\b', 'save_1.backup-2']) {
			try {
				await __godotStorage.createAsyncStorage(name).setItem('slot', '1');
				__godotStorage.results.accepted.push(name);
			} catch (error) {}
		}
		await __godotStorage.createAsyncStorage('Case').setItem('name', 'Case');
		await __godotStorage.createAsyncStorage('case').setItem('name', 'case');
		__godotStorage.results.capital = await __godotStorage.createAsyncStorage('Case').getItem('name');
		__godotStorage.results.earlier = await __godotStorage.createAsyncStorage('Earlier').getItem('kept');
		const corrupt = __godotStorage.createAsyncStorage('corrupt');
		try {
			await corrupt.getItem('a');
		} catch (error) {
			__godotStorage.results.corrupt = String(error.message);
		}
		await corrupt.clear();
		__godotStorage.results.recovered = await corrupt.getItem('a');
		__godotStorage.results.done = true;
	})().catch(error => { __godotStorage.results.error = String(error); __godotStorage.results.done = true; });
	""")
	if not await wait_until(func(): return await js("__godotStorage.results.done === true"), "the storage calls"):
		return
	var results: Dictionary = await js("__godotStorage.results")
	if results.has("error"):
		fail("storage failed: %s" % results.error)
		return
	if results.volume != "0.5" or results.missing != null or results.keys != ["volume"]:
		fail("the database returned %s" % results)
		return
	if results.replaced != "0.75":
		fail("a second write read back %s" % results.replaced)
		return
	var merged: Dictionary = JSON.parse_string(results.merged)
	if merged.a.b != 1.0 or merged.a.d != 3.0 or merged.c != 2.0 or merged.e != "new":
		fail("the merge did not go deep and replace the rest: %s" % results.merged)
		return
	if results.accepted != ["save_1.backup-2"] or not FileAccess.file_exists("user://react_native/async_storage/save_1.backup-2.json"):
		fail("the database names accepted were %s" % [results.accepted])
		return
	# File systems that ignore case would keep names that differ only in case in one file.
	var files := DirAccess.get_files_at("user://react_native/async_storage")
	if results.capital != "Case" or not files.has("^case.json") or not files.has("case.json"):
		fail("databases whose names differ in case share a file: %s in %s" % [results.capital, files])
		return
	if results.earlier != "yes" or not files.has("^earlier.json") or files.has("Earlier.json"):
		fail("a database of an earlier preview was lost: %s in %s" % [results.earlier, files])
		return
	if not results.has("corrupt") or results.recovered != null or FileAccess.get_file_as_string("user://react_native/async_storage/corrupt.json") != "{}":
		fail("a corrupt database did not fail its read and recover by clearing: %s" % results)
		return
	if not results.has("escape") or FileAccess.file_exists("user://react_native/escape.json"):
		fail("a database name escaped the storage directory")
		return
	if not FileAccess.file_exists("user://react_native/async_storage/smoke.json") or not FileAccess.file_exists("user://react_native/async_storage/legacy/storage.json"):
		fail("the storage files are missing")
		return
	if FileAccess.file_exists("user://react_native/async_storage/smoke.json.tmp"):
		fail("a temporary file stayed behind")
		return

	# A directory in the way of the temporary file makes the write fail.
	DirAccess.make_dir_absolute("user://react_native/async_storage/smoke.json.tmp")
	await js("""__godotStorage.failed = null;
	(async () => {
		const db = __godotStorage.createAsyncStorage('smoke');
		const failures = [];
		for (const write of [() => db.setItem('volume', '1'), () => db.removeItem('volume'), () => db.clear()]) {
			await write().then(() => failures.push('none'), () => failures.push(null));
		}
		__godotStorage.failed = {failures, volume: await db.getItem('volume'), keys: await db.getAllKeys()};
	})();
	undefined;""")
	if not await wait_until(func(): return await js("__godotStorage.failed !== null"), "the failing writes"):
		return
	DirAccess.remove_absolute("user://react_native/async_storage/smoke.json.tmp")
	var failed_writes: Dictionary = await js("__godotStorage.failed")
	if failed_writes != {"failures": [null, null, null], "volume": "0.75", "keys": ["volume"]}:
		fail("writes that failed changed what is read back: %s" % failed_writes)
		return

	# A new runtime reads what the old one wrote.
	var generation := ReactNativeHost.get_generation()
	ReactNativeHost.reload()
	if not await wait_until(func(): return ReactNativeHost.get_generation() != generation and await js("globalThis.__godotStorage != null"), "the reload"):
		return
	await js("__godotStorage.createAsyncStorage('smoke').getItem('volume').then(value => { __godotStorage.reloaded = value; })")
	if not await wait_until(func(): return await js("__godotStorage.reloaded === '0.75'"), "the value after a reload"):
		return
	done()
