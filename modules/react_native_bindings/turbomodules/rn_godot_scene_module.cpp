#include "rn_godot_scene_module.h"

#include "../host/rn_main_thread_queue.h"
#include "../host/rn_runtime_telemetry.h"
#include "../interop/rn_value_codec.h"
#include "../root_view/react_native_root_view.h"
#include "rn_js_promise.h"

#include "core/object/message_queue.h"
#include "core/os/thread.h"

namespace {

class SceneSignalCallable : public CallableCustom {
	ObjectID target;
	std::function<void(const Variant **, int)> callback;
	static bool equal(const CallableCustom *p_a, const CallableCustom *p_b) { return p_a == p_b; }
	static bool less(const CallableCustom *p_a, const CallableCustom *p_b) { return std::less<const CallableCustom *>()(p_a, p_b); }

public:
	SceneSignalCallable(ObjectID p_target, std::function<void(const Variant **, int)> p_callback) :
			target(p_target), callback(std::move(p_callback)) {}
	uint32_t hash() const override { return uint32_t(reinterpret_cast<uintptr_t>(this)); }
	String get_as_text() const override { return "RNSceneSignal"; }
	CompareEqualFunc get_compare_equal_func() const override { return equal; }
	CompareLessFunc get_compare_less_func() const override { return less; }
	ObjectID get_object() const override { return target; }
	void call(const Variant **p_arguments, int p_count, Variant &, Callable::CallError &r_error) const override {
		r_error.error = Callable::CallError::CALL_OK;
		ERR_FAIL_COND_MSG(!Thread::is_main_thread(), "Scene capability signals must be emitted on the main thread.");
		callback(p_arguments, p_count);
	}
};

// Flushes the snapshots a frame's changes marked, once Godot's message queue
// reaches it at the end of the process step. A runtime that retired since then
// is gone, so the flush does nothing.
class SnapshotFlushCallable : public CallableCustom {
	std::weak_ptr<RNSceneBindings> bindings;
	static bool equal(const CallableCustom *p_a, const CallableCustom *p_b) { return p_a == p_b; }
	static bool less(const CallableCustom *p_a, const CallableCustom *p_b) { return std::less<const CallableCustom *>()(p_a, p_b); }

public:
	explicit SnapshotFlushCallable(std::weak_ptr<RNSceneBindings> p_bindings) :
			bindings(std::move(p_bindings)) {}
	uint32_t hash() const override { return uint32_t(reinterpret_cast<uintptr_t>(this)); }
	String get_as_text() const override { return "RNSceneSnapshotFlush"; }
	// Godot's message queue skips callables without an object unless they are valid.
	bool is_valid() const override { return true; }
	CompareEqualFunc get_compare_equal_func() const override { return equal; }
	CompareLessFunc get_compare_less_func() const override { return less; }
	ObjectID get_object() const override { return ObjectID(); }
	void call(const Variant **, int, Variant &, Callable::CallError &r_error) const override {
		r_error.error = Callable::CallError::CALL_OK;
		if (std::shared_ptr<RNSceneBindings> alive = bindings.lock()) {
			alive->flush_snapshots();
		}
	}
};

bool live_target(ObjectID p_target) {
	Object *target = ObjectDB::get_instance(p_target);
	Node *node = Object::cast_to<Node>(target);
	return target && (!node || node->is_inside_tree());
}

enum class SceneValueMode {
	TO_SCRIPT,
	TO_TOKEN,
	TO_WRAPPER,
};

struct SceneValueContext {
	RNObjectRegistry &objects;
	RNBindingScope scope;
	uint32_t visited = 0;
	RNConversionLimits limits = RNConversionLimits::configured();
};

bool within_visit_limits(SceneValueContext &r_context, uint32_t p_depth, RNError &r_error) {
	if (++r_context.visited > r_context.limits.max_visited_values || p_depth > r_context.limits.max_depth) {
		r_error = RNError::make(RNErrorCode::LIMIT, "scene value exceeds structural limits", "GodotScene", "value");
		return false;
	}
	return true;
}

bool within_entry_limit(int p_size, const char *p_message, RNError &r_error) {
	if (p_size > 4096) {
		r_error = RNError::make(RNErrorCode::LIMIT, p_message, "GodotScene", "value");
		return false;
	}
	return true;
}

bool convert_scene_value(const Variant &p_value, const RNValueSchema &p_schema, SceneValueContext &r_context, SceneValueMode p_mode, Variant &r_value, RNError &r_error, uint32_t p_depth = 0) {
	if (!within_visit_limits(r_context, p_depth, r_error)) {
		return false;
	}
	r_value = p_value;
	if (p_value.get_type() == Variant::NIL) {
		return true;
	}
	if (p_schema.type == RNValueType::OBJECT && p_mode == SceneValueMode::TO_TOKEN) {
		if (p_value.get_type() != Variant::OBJECT) {
			r_error = RNError::make(RNErrorCode::VALIDATION, "scene result requires an Object", "GodotScene", "value");
			return false;
		}
		bool previously_freed = false;
		Object *object = p_value.get_validated_object_with_check(previously_freed);
		if (!object) {
			if (previously_freed) {
				r_error = RNError::make(RNErrorCode::OBJECT_GONE, "scene result Object was destroyed", "GodotScene", "value");
				return false;
			}
			r_value = Variant();
			return true;
		}
		r_value = r_context.objects.register_object(r_context.scope, object->get_instance_id(), p_schema.capability, r_error);
		return !r_error.is_set();
	}
	if (p_schema.type == RNValueType::OBJECT && p_mode == SceneValueMode::TO_SCRIPT) {
		Object *object = r_context.objects.resolve_object(p_value, r_context.scope, p_schema.capability, r_error);
		if (!object) {
			return false;
		}
		r_value = object;
		return true;
	}
	if (p_mode == SceneValueMode::TO_WRAPPER && p_schema.type == RNValueType::OBJECT) {
		Dictionary wrapper;
		wrapper["$godot"] = "Object";
		wrapper["handle"] = p_value;
		r_value = wrapper;
	} else if (p_mode == SceneValueMode::TO_WRAPPER && p_schema.type == RNValueType::INT64) {
		Dictionary wrapper;
		wrapper["$godot"] = "int64";
		wrapper["value"] = String::num_int64(int64_t(p_value));
		r_value = wrapper;
	} else if (p_schema.type == RNValueType::ARRAY && p_value.get_type() == Variant::ARRAY) {
		const Array source = p_value;
		if (!within_entry_limit(source.size(), "scene array exceeds entry limit", r_error)) {
			return false;
		}
		Array converted;
		for (const Variant &element : source) {
			Variant value;
			if (!convert_scene_value(element, *p_schema.element, r_context, p_mode, value, r_error, p_depth + 1)) {
				return false;
			}
			converted.push_back(value);
		}
		r_value = converted;
	} else if (p_schema.type == RNValueType::RECORD && p_value.get_type() == Variant::DICTIONARY) {
		Dictionary converted = Dictionary(p_value).duplicate();
		if (!within_entry_limit(converted.size(), "scene record exceeds entry limit", r_error)) {
			return false;
		}
		for (const RNRecordFieldSchema &field : p_schema.fields) {
			if (converted.has(field.name)) {
				Variant value;
				if (!convert_scene_value(converted[field.name], *field.value, r_context, p_mode, value, r_error, p_depth + 1)) {
					return false;
				}
				converted[field.name] = value;
			}
		}
		r_value = converted;
	}
	return true;
}

// Whether exporting changes a value of this schema: it holds an Object or an
// int64, which convert_scene_value replaces, or a record field has a default,
// which rn_apply_native_defaults fills in.
bool schema_converts(const RNValueSchema &p_schema) {
	if (p_schema.type == RNValueType::OBJECT || p_schema.type == RNValueType::INT64) {
		return true;
	}
	if (p_schema.element && schema_converts(*p_schema.element)) {
		return true;
	}
	for (const RNRecordFieldSchema &field : p_schema.fields) {
		if (field.has_default || (field.value && schema_converts(*field.value))) {
			return true;
		}
	}
	return false;
}

// Applies convert_scene_value's structural limits without building anything.
bool check_scene_limits(const Variant &p_value, const RNValueSchema &p_schema, SceneValueContext &r_context, RNError &r_error, uint32_t p_depth = 0) {
	if (!within_visit_limits(r_context, p_depth, r_error)) {
		return false;
	}
	if (p_schema.type == RNValueType::ARRAY && p_value.get_type() == Variant::ARRAY) {
		const Array source = p_value;
		if (!within_entry_limit(source.size(), "scene array exceeds entry limit", r_error)) {
			return false;
		}
		for (const Variant &element : source) {
			if (!check_scene_limits(element, *p_schema.element, r_context, r_error, p_depth + 1)) {
				return false;
			}
		}
	} else if (p_schema.type == RNValueType::RECORD && p_value.get_type() == Variant::DICTIONARY) {
		const Dictionary source = p_value;
		if (!within_entry_limit(source.size(), "scene record exceeds entry limit", r_error)) {
			return false;
		}
		for (const RNRecordFieldSchema &field : p_schema.fields) {
			if (source.has(field.name) && !check_scene_limits(source[field.name], *field.value, r_context, r_error, p_depth + 1)) {
				return false;
			}
		}
	}
	return true;
}

// Turns a script value into what JavaScript receives: Objects become handles,
// then the value is checked against its schema and wrapped. A value whose
// schema converts nothing is checked in place and copied once, since the JS
// thread reads the export while the script keeps changing its own value.
bool export_scene_value(const Variant &p_value, const RNValueSchema &p_schema, RNObjectRegistry &p_objects, const RNBindingScope &p_scope, Variant &r_value, RNError &r_error) {
	SceneValueContext context{ p_objects, p_scope };
	if (!schema_converts(p_schema)) {
		if (!check_scene_limits(p_value, p_schema, context, r_error) || !rn_validate_native_value(p_value, p_schema, r_error, "value")) {
			return false;
		}
		r_value = p_value.duplicate(true);
		return true;
	}
	Variant tokens;
	if (!convert_scene_value(p_value, p_schema, context, SceneValueMode::TO_TOKEN, tokens, r_error) || !rn_validate_native_value(tokens, p_schema, r_error, "value")) {
		return false;
	}
	context.visited = 0;
	return convert_scene_value(rn_apply_native_defaults(tokens, p_schema), p_schema, context, SceneValueMode::TO_WRAPPER, r_value, r_error);
}

facebook::jsi::Value to_js(facebook::jsi::Runtime &p_runtime, const Variant &p_value) {
	facebook::jsi::Value result;
	RNError error;
	if (!RNValueCodec::to_js(p_runtime, p_value, RNValueSchema::value(RNValueType::DYNAMIC), result, error)) {
		rn_throw_js_error(p_runtime, error.code.utf8().get_data(), error.message.utf8().get_data());
	}
	return result;
}

} // namespace

size_t RNSceneBindings::emitter_count() {
	std::lock_guard lock(emit_mutex);
	return emitters.size();
}

void RNSceneBindings::add_emitter(std::function<bool(const Variant &)> p_emit) {
	std::lock_guard lock(emit_mutex);
	emitters.push_back(std::move(p_emit));
}

void RNSceneBindings::_disconnect(Binding &p_binding) {
	for (const Connection &connection : p_binding.connections) {
		Object *target = ObjectDB::get_instance(connection.target);
		if (target && target->is_connected(connection.signal, connection.callback)) {
			target->disconnect(connection.signal, connection.callback);
		}
	}
	p_binding.connections.clear();
	if (!p_binding.handle.is_empty()) {
		objects.unregister_handle(p_binding.handle);
	}
	p_binding.handle = String();
	p_binding.attachment.reset();
}

Dictionary RNSceneBindings::_envelope(const Binding &p_binding) const {
	Dictionary value;
	value["binding"] = p_binding.handle.is_empty() ? Variant() : Variant(p_binding.handle);
	value["ready"] = !p_binding.handle.is_empty();
	value["sequence"] = int64_t(sequence);
	if (p_binding.attachment) {
		value["capability"] = p_binding.attachment->capability;
		value["schemaVersion"] = p_binding.attachment->schema_version;
	}
	return value;
}

Dictionary RNSceneBindings::_change(const RNBindingScope &p_scope, const Binding &p_binding, const StringName &p_event) {
	++sequence;
	Dictionary change = _envelope(p_binding);
	if (p_scope.is_module()) {
		change["module"] = p_scope.module;
	} else {
		change["rootTag"] = p_scope.root_tag;
	}
	change["event"] = String(p_event);
	return change;
}

void RNSceneBindings::_emit(const Dictionary &p_change) {
	std::lock_guard lock(emit_mutex);
	std::erase_if(emitters, [&p_change](const std::function<bool(const Variant &)> &p_emit) { return !p_emit(p_change); });
}

void RNSceneBindings::_publish(const RNBindingScope &p_scope, const Binding &p_binding, const StringName &p_event, const Variant &p_payload) {
	if (listens.contains(p_scope)) {
		Dictionary change = _change(p_scope, p_binding, p_event);
		if (p_payload.get_type() != Variant::NIL) {
			change["payload"] = p_payload;
		}
		_emit(change);
	}
	_mark(p_scope);
}

// The first change of a frame queues one flush, so a burst of signals costs one
// snapshot.
void RNSceneBindings::_mark(const RNBindingScope &p_scope) {
	if (!watches.contains(p_scope)) {
		return;
	}
	dirty.insert(p_scope);
	if (!flush_queued) {
		flush_queued = true;
		MessageQueue::get_singleton()->push_callable(Callable(memnew(SnapshotFlushCallable(weak_from_this()))));
	}
}

void RNSceneBindings::watch(const RNBindingScope &p_scope) {
	++watches[p_scope];
	_mark(p_scope);
}

void RNSceneBindings::unwatch(const RNBindingScope &p_scope) {
	auto found = watches.find(p_scope);
	if (found != watches.end() && --found->second == 0) {
		watches.erase(found);
		dirty.erase(p_scope);
	}
}

// Listening resolves the binding, which connects its signals.
void RNSceneBindings::listen(const RNBindingScope &p_scope) {
	++listens[p_scope];
	RNError error;
	_binding(p_scope, error);
}

void RNSceneBindings::unlisten(const RNBindingScope &p_scope) {
	auto found = listens.find(p_scope);
	if (found != listens.end() && --found->second == 0) {
		listens.erase(found);
	}
}

void RNSceneBindings::flush_snapshots() {
	flush_queued = false;
	std::set<RNBindingScope> changed;
	changed.swap(dirty);
	for (const RNBindingScope &scope : changed) {
		RNError error;
		Binding *binding = _binding(scope, error);
		if (!binding) {
			continue;
		}
		// Finding a binding for the first time publishes it, which marks the
		// scope again, but this snapshot already includes that change.
		dirty.erase(scope);
		Dictionary change = _change(scope, *binding, "snapshot");
		Variant snapshot;
		if (binding->attachment && invoke(scope, binding->handle, StringName(), Array(), false, snapshot, error)) {
			Dictionary value;
			value["sequence"] = Dictionary(snapshot)["sequence"];
			value["payload"] = Dictionary(snapshot)["payload"];
			change["snapshot"] = value;
		} else if (error.is_set()) {
			Dictionary failure;
			failure["code"] = error.code;
			failure["message"] = error.message;
			change["error"] = failure;
		}
		_emit(change);
	}
}

std::shared_ptr<const RNSceneAttachment> RNSceneBindings::_attachment(const RNBindingScope &p_scope) const {
	if (p_scope.is_module()) {
		return find_module ? find_module(p_scope.module) : nullptr;
	}
	ReactNativeRootView *root = find_root(p_scope.root_tag);
	return root ? root->get_scene_attachment() : nullptr;
}

bool RNSceneBindings::_refresh(const RNBindingScope &p_scope, Binding &p_binding, RNError &r_error) {
	auto attachment = _attachment(p_scope);
	if (attachment && !live_target(attachment->target)) {
		attachment.reset();
	}
	if (attachment == p_binding.attachment) {
		return true;
	}
	_disconnect(p_binding);
	// A module that is gone or replaced takes its object handles with it; a
	// root's handles last until the root stops.
	if (p_scope.is_module()) {
		objects.close_scope(p_scope);
	}
	if (!attachment) {
		_publish(p_scope, p_binding, "ready", Variant());
		return true;
	}
	p_binding.handle = objects.register_object(p_scope, attachment->target, attachment->capability, r_error);
	if (r_error.is_set()) {
		return false;
	}
	p_binding.attachment = attachment;
	Object *target = ObjectDB::get_instance(attachment->target);
	for (const KeyValue<StringName, RNSceneSignal> &entry : attachment->signals) {
		const uint64_t identity = attachment->identity;
		const RNSceneSignal signal = entry.value;
		Callable callback(memnew(SceneSignalCallable(attachment->target, [this, p_scope, identity, signal](const Variant **p_arguments, int p_count) {
			auto found = bindings.find(p_scope);
			if (found == bindings.end() || !found->second.attachment || found->second.attachment->identity != identity || p_count != signal.arguments.size()) {
				return;
			}
			if (!listens.contains(p_scope)) {
				_mark(p_scope);
				return;
			}
			Dictionary payload;
			for (int i = 0; i < p_count; ++i) {
				payload[signal.arguments[i]] = *p_arguments[i];
			}
			RNError error;
			Variant converted;
			if (!export_scene_value(payload, signal.payload, objects, p_scope, converted, error)) {
				ERR_PRINT(error.describe());
				return;
			}
			_publish(p_scope, found->second, signal.event, converted);
		})));
		if (target->connect(entry.key, callback) != OK) {
			_disconnect(p_binding);
			r_error = RNError::make(RNErrorCode::NATIVE, "signal connection failed", "GodotScene.getBinding");
			return false;
		}
		p_binding.connections.push_back({ attachment->target, entry.key, callback });
	}
	_publish(p_scope, p_binding, "ready", Variant());
	return true;
}

RNSceneBindings::Binding *RNSceneBindings::_binding(const RNBindingScope &p_scope, RNError &r_error) {
	if (!p_scope.is_module() && !find_root(p_scope.root_tag)) {
		r_error = RNError::make(RNErrorCode::STALE_HANDLE, vformat("root %d is not running", p_scope.root_tag), "GodotScene", "rootTag");
		return nullptr;
	}
	Binding &binding = bindings[p_scope];
	return _refresh(p_scope, binding, r_error) ? &binding : nullptr;
}

bool RNSceneBindings::get_binding(const RNBindingScope &p_scope, Dictionary &r_binding, RNError &r_error) {
	Binding *binding = _binding(p_scope, r_error);
	if (!binding) {
		return false;
	}
	r_binding = _envelope(*binding);
	return true;
}

bool RNSceneBindings::invoke(const RNBindingScope &p_scope, const String &p_handle, const StringName &p_command, const Array &p_arguments, bool p_async, Variant &r_result, RNError &r_error) {
	Binding *binding = _binding(p_scope, r_error);
	if (!binding) {
		return false;
	}
	if (!binding->attachment || binding->handle != p_handle) {
		r_error = RNError::make(RNErrorCode::STALE_HANDLE, "binding is missing or has changed", "GodotScene");
		return false;
	}
	Object *target = objects.resolve_object(p_handle, p_scope, binding->attachment->capability, r_error);
	if (!target) {
		return false;
	}
	const std::shared_ptr<const RNSceneAttachment> attachment = binding->attachment;
	StringName method = attachment->snapshot_method;
	RNValueSchema result_schema = attachment->snapshot_schema;
	bool emit = false;
	Array arguments;
	if (p_command != StringName()) {
		const RNSceneCommand *command = attachment->commands.getptr(p_command);
		if (!command || (command->schema.mode == RNCallMode::ASYNC) != p_async) {
			r_error = RNError::make(RNErrorCode::VALIDATION, "command is not declared in this mode", "GodotScene.call");
			return false;
		}
		method = command->method;
		result_schema = command->schema.result;
		emit = command->kind == RNSceneCommand::SIGNAL;
		if (p_arguments.size() > command->schema.arguments.size()) {
			r_error = RNError::make(RNErrorCode::VALIDATION, "too many command arguments", "GodotScene.call");
			return false;
		}
		SceneValueContext context{ objects, p_scope };
		for (int index = 0; index < command->schema.arguments.size(); ++index) {
			const RNArgumentSchema &argument = command->schema.arguments[index];
			const bool supplied = index < p_arguments.size();
			if (!supplied && argument.optional && !argument.has_default) {
				break;
			}
			if (!supplied && !argument.has_default) {
				r_error = RNError::make(RNErrorCode::VALIDATION, "missing command argument", "GodotScene.call");
				return false;
			}
			RNValueSchema schema = argument.value;
			schema.nullable = schema.nullable || argument.nullable;
			const Variant value = supplied ? p_arguments[index] : argument.default_value;
			Variant converted;
			if (!rn_validate_native_value(value, schema, r_error, "command.arguments") || !convert_scene_value(rn_apply_native_defaults(value, schema), schema, context, SceneValueMode::TO_SCRIPT, converted, r_error)) {
				return false;
			}
			arguments.push_back(converted);
		}
	}
	Vector<const Variant *> pointers;
	for (int i = 0; i < arguments.size(); ++i) {
		pointers.push_back(&arguments[i]);
	}
	Callable::CallError call_error;
	Variant value;
	if (emit) {
		target->emit_signalp(method, pointers.ptrw(), pointers.size());
	} else {
		value = target->callp(method, pointers.ptrw(), pointers.size(), call_error);
	}
	if (call_error.error != Callable::CallError::CALL_OK) {
		r_error = RNError::make(RNErrorCode::NATIVE, "script invocation failed", "GodotScene.call");
		return false;
	}
	auto current = bindings.find(p_scope);
	if (current == bindings.end() || current->second.attachment != attachment || current->second.handle != p_handle || !live_target(attachment->target)) {
		r_error = RNError::make(RNErrorCode::STALE_HANDLE, "binding changed during script invocation", "GodotScene.call");
		return false;
	}
	Variant converted;
	if (!export_scene_value(value, result_schema, objects, p_scope, converted, r_error)) {
		return false;
	}
	if (p_command == StringName()) {
		Dictionary snapshot = _envelope(current->second);
		snapshot["payload"] = converted;
		r_result = snapshot;
	} else {
		r_result = converted;
	}
	return true;
}

void RNSceneBindings::binding_changed(const RNBindingScope &p_scope) {
	auto found = bindings.find(p_scope);
	if (found != bindings.end()) {
		RNError error;
		if (!_refresh(p_scope, found->second, error)) {
			ERR_PRINT(error.describe());
		}
	}
}

void RNSceneBindings::close_scope(const RNBindingScope &p_scope) {
	watches.erase(p_scope);
	listens.erase(p_scope);
	dirty.erase(p_scope);
	auto found = bindings.find(p_scope);
	if (found != bindings.end()) {
		_disconnect(found->second);
		bindings.erase(found);
	}
	objects.close_scope(p_scope);
}

void RNSceneBindings::process_frame() {
	for (auto &[scope, binding] : bindings) {
		if (binding.attachment && !live_target(binding.attachment->target)) {
			RNError error;
			_refresh(scope, binding, error);
		}
	}
}

void RNSceneBindings::shutdown() {
	for (auto &[scope, binding] : bindings) {
		_disconnect(binding);
	}
	bindings.clear();
	watches.clear();
	listens.clear();
	dirty.clear();
}

namespace facebook::react {

RNGodotSceneModule::RNGodotSceneModule(std::shared_ptr<CallInvoker> jsInvoker, RNSceneModuleContext p_context) :
		NativeGodotSceneCxxSpec(std::move(jsInvoker)), context(std::move(p_context)) {
}

namespace {

RNBindingScope module_scope(const std::string &p_name) {
	return RNBindingScope::of_module(String::utf8(p_name.c_str()));
}

} // namespace

jsi::Object RNGodotSceneModule::_get_binding(jsi::Runtime &rt, const RNBindingScope &p_scope) {
	Dictionary binding;
	RNError error;
	if (!context.main_thread->run_sync([&] { context.scenes->get_binding(p_scope, binding, error); })) {
		rn_throw_js_error(rt, RNErrorCode::CANCELLED, "React Native is shutting down");
	}
	if (error.is_set()) {
		rn_throw_js_error(rt, error.code.utf8().get_data(), error.message.utf8().get_data());
	}
	return to_js(rt, binding).asObject(rt);
}

jsi::Value RNGodotSceneModule::_invoke(jsi::Runtime &rt, const RNBindingScope &p_scope, const std::string &p_handle, const std::string &p_command, const jsi::Value &p_arguments, bool p_async) {
	Array arguments;
	if (!p_arguments.isUndefined()) {
		RNDecodedValue decoded = RNValueCodec::from_js(rt, p_arguments, RNValueSchema::array(RNValueSchema::value(RNValueType::DYNAMIC)), "GodotScene.call", "args");
		if (!decoded.ok()) {
			rn_throw_js_error(rt, decoded.error.code.utf8().get_data(), decoded.error.message.utf8().get_data());
		}
		arguments = decoded.value;
	}
	Variant result;
	RNError error;
	const String handle = String::utf8(p_handle.c_str());
	const StringName command = p_command.empty() ? StringName() : StringName(String::utf8(p_command.c_str()));
	if (!context.main_thread->run_sync([&] { context.scenes->invoke(p_scope, handle, command, arguments, p_async, result, error); })) {
		rn_throw_js_error(rt, RNErrorCode::CANCELLED, "React Native is shutting down");
	}
	if (error.is_set()) {
		rn_throw_js_error(rt, error.code.utf8().get_data(), error.message.utf8().get_data());
	}
	return to_js(rt, result);
}

jsi::Value RNGodotSceneModule::_invoke_async(jsi::Runtime &rt, const RNBindingScope &p_scope, const std::string &p_handle, const std::string &p_command, jsi::Array p_arguments) {
	RNDecodedValue decoded = RNValueCodec::from_js(rt, jsi::Value(rt, p_arguments), RNValueSchema::array(RNValueSchema::value(RNValueType::DYNAMIC)), "GodotScene.callAsync", "args");
	if (!decoded.ok()) {
		rn_throw_js_error(rt, decoded.error.code.utf8().get_data(), decoded.error.message.utf8().get_data());
	}
	const String handle = String::utf8(p_handle.c_str());
	const StringName name(String::utf8(p_command.c_str()));
	const Array arguments = decoded.value;
	auto scenes = context.scenes;
	auto main_thread = context.main_thread;
	return RNJSPromise::create(rt, jsInvoker_, [=](std::shared_ptr<RNJSPromise> p_promise) {
		main_thread->post([=] {
			Variant result;
			RNError error;
			if (!scenes->invoke(p_scope, handle, name, arguments, true, result, error)) {
				p_promise->reject(error.code.utf8().get_data(), error.message.utf8().get_data());
				return;
			}
			p_promise->resolve([result](jsi::Runtime &p_runtime) { return to_js(p_runtime, result); });
		});
	});
}

jsi::Object RNGodotSceneModule::getBinding(jsi::Runtime &rt, double rootTag) {
	return _get_binding(rt, int(rootTag));
}

jsi::Object RNGodotSceneModule::read(jsi::Runtime &rt, double rootTag, const std::string &binding) {
	return _invoke(rt, int(rootTag), binding, std::string(), jsi::Value::undefined(), false).asObject(rt);
}

jsi::Value RNGodotSceneModule::call(jsi::Runtime &rt, double rootTag, const std::string &binding, const std::string &command, jsi::Array args) {
	return _invoke(rt, int(rootTag), binding, command, jsi::Value(rt, args), false);
}

jsi::Value RNGodotSceneModule::callAsync(jsi::Runtime &rt, double rootTag, const std::string &binding, const std::string &command, jsi::Array args) {
	return _invoke_async(rt, int(rootTag), binding, command, std::move(args));
}

jsi::Object RNGodotSceneModule::getModule(jsi::Runtime &rt, const std::string &name) {
	return _get_binding(rt, module_scope(name));
}

jsi::Object RNGodotSceneModule::readModule(jsi::Runtime &rt, const std::string &name, const std::string &binding) {
	return _invoke(rt, module_scope(name), binding, std::string(), jsi::Value::undefined(), false).asObject(rt);
}

jsi::Value RNGodotSceneModule::callModule(jsi::Runtime &rt, const std::string &name, const std::string &binding, const std::string &command, jsi::Array args) {
	return _invoke(rt, module_scope(name), binding, command, jsi::Value(rt, args), false);
}

jsi::Value RNGodotSceneModule::callModuleAsync(jsi::Runtime &rt, const std::string &name, const std::string &binding, const std::string &command, jsi::Array args) {
	return _invoke_async(rt, module_scope(name), binding, command, std::move(args));
}

// Watching runs on the main thread like everything else that touches the
// bindings, without making JavaScript wait for it.
void RNGodotSceneModule::watch(jsi::Runtime &, double rootTag) {
	context.main_thread->post([scenes = context.scenes, scope = RNBindingScope(int(rootTag))] { scenes->watch(scope); });
}

void RNGodotSceneModule::unwatch(jsi::Runtime &, double rootTag) {
	context.main_thread->post([scenes = context.scenes, scope = RNBindingScope(int(rootTag))] { scenes->unwatch(scope); });
}

void RNGodotSceneModule::watchModule(jsi::Runtime &, const std::string &name) {
	context.main_thread->post([scenes = context.scenes, scope = module_scope(name)] { scenes->watch(scope); });
}

void RNGodotSceneModule::unwatchModule(jsi::Runtime &, const std::string &name) {
	context.main_thread->post([scenes = context.scenes, scope = module_scope(name)] { scenes->unwatch(scope); });
}

void RNGodotSceneModule::listen(jsi::Runtime &, double rootTag) {
	context.main_thread->post([scenes = context.scenes, scope = RNBindingScope(int(rootTag))] { scenes->listen(scope); });
}

void RNGodotSceneModule::unlisten(jsi::Runtime &, double rootTag) {
	context.main_thread->post([scenes = context.scenes, scope = RNBindingScope(int(rootTag))] { scenes->unlisten(scope); });
}

void RNGodotSceneModule::listenModule(jsi::Runtime &, const std::string &name) {
	context.main_thread->post([scenes = context.scenes, scope = module_scope(name)] { scenes->listen(scope); });
}

void RNGodotSceneModule::unlistenModule(jsi::Runtime &, const std::string &name) {
	context.main_thread->post([scenes = context.scenes, scope = module_scope(name)] { scenes->unlisten(scope); });
}

void RNGodotSceneModule::emit_changed(const Variant &p_change) {
	static_cast<AsyncEventEmitter<jsi::Value> &>(*eventEmitterMap_["onChanged"]).emit([p_change, telemetry = context.telemetry](jsi::Runtime &p_runtime) -> jsi::Value {
		if (telemetry) {
			telemetry->scene_conversions.fetch_add(1, std::memory_order_relaxed);
		}
		jsi::Value result;
		RNError error;
		return RNValueCodec::to_js(p_runtime, p_change, RNValueSchema::value(RNValueType::DYNAMIC), result, error) ? std::move(result) : jsi::Value::null();
	});
}

} // namespace facebook::react
