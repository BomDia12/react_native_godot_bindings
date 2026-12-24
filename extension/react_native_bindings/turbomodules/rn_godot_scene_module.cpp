#include "rn_godot_scene_module.h"

#include "../godot_compat.h"
#include "../host/rn_main_thread_queue.h"
#include "../host/rn_runtime_telemetry.h"
#include "../interop/rn_value_codec.h"
#include "../root_view/react_native_root_view.h"
#include "rn_js_promise.h"

#include "core/os/thread.h"

namespace {

class SceneSignalCallable : public RNCallableCustom {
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
	void call_custom(const Variant **p_arguments, int p_count) const override {
		ERR_FAIL_COND_MSG(!rn_is_main_thread(), "Scene binding signals must be emitted on the main thread.");
		callback(p_arguments, p_count);
	}
};

bool live_target(ObjectID p_target) {
	Object *target = ObjectDB::get_instance(p_target);
	Node *node = Object::cast_to<Node>(target);
	return target && (!node || node->is_inside_tree());
}

// Turns a script value into what JavaScript receives. The copy is complete,
// since the JS thread reads it while the script keeps changing its own value.
bool export_scene_value(const Variant &p_value, const RNValueSchema &p_schema, Variant &r_value, RNError &r_error) {
	return rn_convert_native_value(p_value, p_schema, RNValueTarget::TO_JAVASCRIPT, r_value, r_error);
}

facebook::jsi::Value to_js(facebook::jsi::Runtime &p_runtime, const Variant &p_value) {
	facebook::jsi::Value result;
	RNError error;
	if (!RNValueCodec::to_js(p_runtime, p_value, result, error)) {
		rn_throw_js_error(p_runtime, error.code.utf8().get_data(), error.message.utf8().get_data());
	}
	return result;
}

// Missing arguments take their defaults, and the optional ones without a
// default end the argument list.
bool convert_command_arguments(const RNMethodSchema &p_schema, const Array &p_arguments, Array &r_arguments, RNError &r_error) {
	if (p_arguments.size() > p_schema.arguments.size()) {
		r_error = RNError::make(RNErrorCode::VALIDATION, "too many command arguments", "GodotScene.call");
		return false;
	}
	for (int index = 0; index < p_schema.arguments.size(); ++index) {
		const RNArgumentSchema &argument = p_schema.arguments[index];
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
		Variant converted;
		if (!rn_convert_native_value(supplied ? p_arguments[index] : argument.default_value, schema, RNValueTarget::FROM_JAVASCRIPT, converted, r_error, "command.arguments")) {
			return false;
		}
		r_arguments.push_back(converted);
	}
	return true;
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
	p_binding.handle = String();
	p_binding.attachment.reset();
}

Dictionary RNSceneBindings::_envelope(const Binding &p_binding) const {
	Dictionary value;
	value["binding"] = p_binding.handle.is_empty() ? Variant() : Variant(p_binding.handle);
	value["ready"] = !p_binding.handle.is_empty();
	value["sequence"] = int64_t(sequence);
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

// The first change queues one flush on the main-thread queue, which runs at the
// queue's next drain, so a burst of signals costs one snapshot. A runtime
// that retired since then is gone, so the flush does nothing.
void RNSceneBindings::_mark(const RNBindingScope &p_scope) {
	if (!watches.contains(p_scope)) {
		return;
	}
	dirty.insert(p_scope);
	if (!flush_queued) {
		flush_queued = true;
		post([weak = weak_from_this()] {
			if (std::shared_ptr<RNSceneBindings> alive = weak.lock()) {
				alive->flush_snapshots();
			}
		});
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
	if (!attachment) {
		_publish(p_scope, p_binding, "ready", Variant());
		return true;
	}
	p_binding.handle = String::num_uint64(++last_handle);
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
			if (!export_scene_value(payload, signal.payload, converted, error)) {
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
	Object *target = ObjectDB::get_instance(binding->attachment->target);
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
		if (!convert_command_arguments(command->schema, p_arguments, arguments, r_error)) {
			return false;
		}
	}
	Vector<const Variant *> pointers;
	for (int i = 0; i < arguments.size(); ++i) {
		pointers.push_back(&arguments[i]);
	}
	Variant value;
	bool called = true;
	if (emit) {
		rn_emit_signalp(target, method, pointers.ptrw(), pointers.size());
	} else {
		called = rn_callp(target, method, pointers.ptrw(), pointers.size(), value);
	}
	if (!called) {
		r_error = RNError::make(RNErrorCode::NATIVE, "script invocation failed", "GodotScene.call");
		return false;
	}
	auto current = bindings.find(p_scope);
	if (current == bindings.end() || current->second.attachment != attachment || current->second.handle != p_handle || !live_target(attachment->target)) {
		r_error = RNError::make(RNErrorCode::STALE_HANDLE, "binding changed during script invocation", "GodotScene.call");
		return false;
	}
	Variant converted;
	if (!export_scene_value(value, result_schema, converted, r_error)) {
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
		RNDecodedValue decoded = RNValueCodec::from_js(rt, p_arguments, "GodotScene.call", "args", RNObjectWrappers::KEPT);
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
	RNDecodedValue decoded = RNValueCodec::from_js(rt, jsi::Value(rt, p_arguments), "GodotScene.callAsync", "args", RNObjectWrappers::KEPT);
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
		return RNValueCodec::to_js(p_runtime, p_change, result, error) ? std::move(result) : jsi::Value::null();
	});
}

} // namespace facebook::react
