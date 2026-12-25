#pragma once

// Hermes attaches its finalizer thread to the JVM with fbjni, whose Java classes a Godot game doesn't
// have. No object that the extension gives to Hermes holds a JNI reference, so the thread needs none.
namespace facebook::jni {

struct ThreadScope {
	ThreadScope() {}
};

} // namespace facebook::jni
