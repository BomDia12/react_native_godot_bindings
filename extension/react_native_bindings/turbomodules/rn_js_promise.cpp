#include "rn_js_promise.h"

#include "../godot_compat.h"
#include "../interop/rn_error.h"

#include <react/bridging/LongLivedObject.h>

using namespace facebook;

struct RNJSPromise::Functions : react::LongLivedObject {
	jsi::Function resolve;
	jsi::Function reject;

	Functions(jsi::Runtime &p_runtime, const jsi::Value &p_resolve, const jsi::Value &p_reject) :
			LongLivedObject(p_runtime), resolve(p_resolve.asObject(p_runtime).asFunction(p_runtime)), reject(p_reject.asObject(p_runtime).asFunction(p_runtime)) {}
};

jsi::Value rn_js_error(jsi::Runtime &p_runtime, const std::string &p_code, const std::string &p_message) {
	jsi::Object error = p_runtime.global().getPropertyAsFunction(p_runtime, "Error").callAsConstructor(p_runtime, p_message).asObject(p_runtime);
	error.setProperty(p_runtime, "code", p_code);
	return error;
}

void rn_throw_js_error(jsi::Runtime &p_runtime, const std::string &p_code, const std::string &p_message) {
	throw jsi::JSError(p_runtime, rn_js_error(p_runtime, p_code, p_message));
}

String rn_string_from_js(jsi::Runtime &p_runtime, const jsi::String &p_string) {
	const std::string text = p_string.utf8(p_runtime);
	if (text.find('\0') != std::string::npos) {
		rn_throw_js_error(p_runtime, RNErrorCode::VALIDATION, "strings cannot contain an embedded NUL");
	}
	return rn_string(text);
}

jsi::Value RNJSPromise::create(jsi::Runtime &p_runtime, std::shared_ptr<react::CallInvoker> p_js_invoker, const std::function<void(std::shared_ptr<RNJSPromise>)> &p_start) {
	auto promise = std::make_shared<RNJSPromise>(std::move(p_js_invoker));
	auto executor = jsi::Function::createFromHostFunction(p_runtime, jsi::PropNameID::forAscii(p_runtime, "executor"), 2, [promise](jsi::Runtime &p_rt, const jsi::Value &, const jsi::Value *p_args, size_t) {
		auto functions = std::make_shared<Functions>(p_rt, p_args[0], p_args[1]);
		react::LongLivedObjectCollection::get(p_rt).add(functions);
		promise->functions = functions;
		return jsi::Value::undefined();
	});
	jsi::Value result = p_runtime.global().getPropertyAsFunction(p_runtime, "Promise").callAsConstructor(p_runtime, executor);
	p_start(promise);
	return result;
}

void RNJSPromise::_settle(std::function<void(jsi::Runtime &, Functions &)> p_call) {
	if (settled.exchange(true)) {
		return;
	}
	js_invoker->invokeAsync([functions = functions, call = std::move(p_call)](jsi::Runtime &p_runtime) {
		if (const std::shared_ptr<Functions> alive = functions.lock()) {
			alive->allowRelease();
			call(p_runtime, *alive);
		}
	});
}

void RNJSPromise::resolve(RNJSValueFactory p_value) {
	_settle([value = std::move(p_value)](jsi::Runtime &p_runtime, Functions &p_functions) { p_functions.resolve.call(p_runtime, value(p_runtime)); });
}

void RNJSPromise::reject(const std::string &p_code, const std::string &p_message) {
	_settle([p_code, p_message](jsi::Runtime &p_runtime, Functions &p_functions) { p_functions.reject.call(p_runtime, rn_js_error(p_runtime, p_code, p_message)); });
}
