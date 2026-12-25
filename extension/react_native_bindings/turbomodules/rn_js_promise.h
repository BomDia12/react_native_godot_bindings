#pragma once

#include "../rn_godot.h"

#include <ReactCommon/CallInvoker.h>
#include <jsi/jsi.h>

#include <atomic>
#include <functional>
#include <memory>
#include <string>

using RNJSValueFactory = std::function<facebook::jsi::Value(facebook::jsi::Runtime &)>;

facebook::jsi::Value rn_js_error(facebook::jsi::Runtime &p_runtime, const std::string &p_code, const std::string &p_message);
[[noreturn]] void rn_throw_js_error(facebook::jsi::Runtime &p_runtime, const std::string &p_code, const std::string &p_message);
// Throws E_VALIDATION for a string Godot can't hold, which would name or store something else.
String rn_string_from_js(facebook::jsi::Runtime &p_runtime, const facebook::jsi::String &p_string);

// Settles a JS promise from any thread; the settlement runs on the JS thread. A
// promise that nothing settles, or that settles after its runtime ended, holds
// no JavaScript value: the runtime owns the functions and releases them itself.
class RNJSPromise {
	struct Functions;

	std::shared_ptr<facebook::react::CallInvoker> js_invoker;
	std::weak_ptr<Functions> functions;
	std::atomic<bool> settled = false;

	void _settle(std::function<void(facebook::jsi::Runtime &, Functions &)> p_call);

public:
	explicit RNJSPromise(std::shared_ptr<facebook::react::CallInvoker> p_js_invoker) :
			js_invoker(std::move(p_js_invoker)) {}

	static facebook::jsi::Value create(facebook::jsi::Runtime &p_runtime, std::shared_ptr<facebook::react::CallInvoker> p_js_invoker, const std::function<void(std::shared_ptr<RNJSPromise>)> &p_start);

	void resolve(RNJSValueFactory p_value);
	void reject(const std::string &p_code, const std::string &p_message);
};
