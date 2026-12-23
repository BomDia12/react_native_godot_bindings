#include <hermes/hermes.h>
#include <hermes/inspector-modern/chrome/HermesRuntimeTargetDelegate.h>
#include <jsi/hermes-interfaces.h>

// Hermes has no sampling profiler on Emscripten and throws when a runtime registers for it,
// which React Native always does. This calls a function without effects instead.
#define registerForProfiling description
#include "thirdparty/react-native/packages/react-native/ReactCommon/react/runtime/hermes/HermesInstance.cpp"
