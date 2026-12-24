#pragma once

#include "../interop/rn_scene_binding.h"

#include <ReactNativeGodotSpec/ReactNativeGodotSpecJSI.h>

#include <functional>
#include <map>
#include <mutex>
#include <set>

class RNMainThreadQueue;
struct RNRuntimeTelemetry;
class ReactNativeRootView;

// Whose binding a call addresses: one running root, or one application module
// that every root shares.
struct RNBindingScope {
	int root_tag = 0;
	String module;

	RNBindingScope(int p_root_tag = 0) :
			root_tag(p_root_tag) {}
	static RNBindingScope of_module(const String &p_module) {
		RNBindingScope scope;
		scope.module = p_module;
		return scope;
	}
	bool is_module() const { return !module.is_empty(); }
	bool operator==(const RNBindingScope &p_other) const { return root_tag == p_other.root_tag && module == p_other.module; }
	bool operator<(const RNBindingScope &p_other) const { return root_tag != p_other.root_tag ? root_tag < p_other.root_tag : module < p_other.module; }
};

using RNRootLookup = std::function<ReactNativeRootView *(int p_root_tag)>;
using RNModuleLookup = std::function<std::shared_ptr<const RNSceneAttachment>(const String &p_module)>;

// Main-thread state behind the GodotScene module: one binding per running root
// and per registered application module, connected to the signals its scene
// binding declares.
class RNSceneBindings : public std::enable_shared_from_this<RNSceneBindings> {
	struct Connection {
		ObjectID target;
		StringName signal;
		Callable callback;
	};
	struct Binding {
		std::shared_ptr<const RNSceneAttachment> attachment;
		String handle;
		Vector<Connection> connections;
	};

	std::function<void(std::function<void()>)> post;
	RNRootLookup find_root;
	RNModuleLookup find_module;
	std::map<RNBindingScope, Binding> bindings;
	// Every attachment gets a new handle, so a handle never names another
	// root's binding or a replaced one.
	uint64_t last_handle = 0;
	uint64_t sequence = 0;
	std::mutex emit_mutex;
	std::vector<std::function<bool(const Variant &)>> emitters;
	// Scopes whose snapshots JavaScript follows, and those changed since the
	// last flush.
	std::map<RNBindingScope, int> watches;
	std::set<RNBindingScope> dirty;
	// Scopes whose signal events JavaScript receives.
	std::map<RNBindingScope, int> listens;
	bool flush_queued = false;

	void _disconnect(Binding &p_binding);
	void _publish(const RNBindingScope &p_scope, const Binding &p_binding, const StringName &p_event, const Variant &p_payload);
	Dictionary _change(const RNBindingScope &p_scope, const Binding &p_binding, const StringName &p_event);
	void _emit(const Dictionary &p_change);
	void _mark(const RNBindingScope &p_scope);
	std::shared_ptr<const RNSceneAttachment> _attachment(const RNBindingScope &p_scope) const;
	bool _refresh(const RNBindingScope &p_scope, Binding &p_binding, RNError &r_error);
	Binding *_binding(const RNBindingScope &p_scope, RNError &r_error);
	Dictionary _envelope(const Binding &p_binding) const;

public:
	// p_post runs a task on the main thread after the current one, as the host's
	// main-thread queue does.
	RNSceneBindings(std::function<void(std::function<void()>)> p_post, RNRootLookup p_find_root, RNModuleLookup p_find_module = nullptr) :
			post(std::move(p_post)), find_root(std::move(p_find_root)), find_module(std::move(p_find_module)) {}
	~RNSceneBindings() { shutdown(); }

	// Each module instance listens until its emitter reports that it is gone.
	void add_emitter(std::function<bool(const Variant &)> p_emit);
	bool get_binding(const RNBindingScope &p_scope, Dictionary &r_binding, RNError &r_error);
	bool invoke(const RNBindingScope &p_scope, const String &p_handle, const StringName &p_command, const Array &p_arguments, bool p_async, Variant &r_result, RNError &r_error);
	void binding_changed(const RNBindingScope &p_scope);
	void close_scope(const RNBindingScope &p_scope);
	void process_frame();
	void shutdown();
	void watch(const RNBindingScope &p_scope);
	void unwatch(const RNBindingScope &p_scope);
	void listen(const RNBindingScope &p_scope);
	void unlisten(const RNBindingScope &p_scope);
	// Publishes one snapshot of each scope that changed since the last flush.
	void flush_snapshots();
	size_t watch_count() const { return watches.size(); }
	size_t listen_count() const { return listens.size(); }
	size_t binding_count() const { return bindings.size(); }
	size_t emitter_count();
};

namespace facebook::react {

struct RNSceneModuleContext {
	std::shared_ptr<RNSceneBindings> scenes;
	std::shared_ptr<RNMainThreadQueue> main_thread;
	std::shared_ptr<RNRuntimeTelemetry> telemetry;
};

class RNGodotSceneModule : public NativeGodotSceneCxxSpec<RNGodotSceneModule> {
	RNSceneModuleContext context;
	jsi::Object _get_binding(jsi::Runtime &rt, const RNBindingScope &p_scope);
	jsi::Value _invoke(jsi::Runtime &rt, const RNBindingScope &p_scope, const std::string &p_handle, const std::string &p_command, const jsi::Value &p_arguments, bool p_async);
	jsi::Value _invoke_async(jsi::Runtime &rt, const RNBindingScope &p_scope, const std::string &p_handle, const std::string &p_command, jsi::Array p_arguments);

public:
	RNGodotSceneModule(std::shared_ptr<CallInvoker> jsInvoker, RNSceneModuleContext context);
	jsi::Object getBinding(jsi::Runtime &rt, double rootTag);
	jsi::Object read(jsi::Runtime &rt, double rootTag, const std::string &binding);
	jsi::Value call(jsi::Runtime &rt, double rootTag, const std::string &binding, const std::string &command, jsi::Array args);
	jsi::Value callAsync(jsi::Runtime &rt, double rootTag, const std::string &binding, const std::string &command, jsi::Array args);
	jsi::Object getModule(jsi::Runtime &rt, const std::string &name);
	jsi::Object readModule(jsi::Runtime &rt, const std::string &name, const std::string &binding);
	jsi::Value callModule(jsi::Runtime &rt, const std::string &name, const std::string &binding, const std::string &command, jsi::Array args);
	jsi::Value callModuleAsync(jsi::Runtime &rt, const std::string &name, const std::string &binding, const std::string &command, jsi::Array args);
	void watch(jsi::Runtime &rt, double rootTag);
	void unwatch(jsi::Runtime &rt, double rootTag);
	void watchModule(jsi::Runtime &rt, const std::string &name);
	void unwatchModule(jsi::Runtime &rt, const std::string &name);
	void listen(jsi::Runtime &rt, double rootTag);
	void unlisten(jsi::Runtime &rt, double rootTag);
	void listenModule(jsi::Runtime &rt, const std::string &name);
	void unlistenModule(jsi::Runtime &rt, const std::string &name);
	void emit_changed(const Variant &p_change);
};

} // namespace facebook::react
