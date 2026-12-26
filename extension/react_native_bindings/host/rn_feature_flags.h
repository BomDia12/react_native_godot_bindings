#pragma once

#include <react/featureflags/ReactNativeFeatureFlagsDefaults.h>

// Upstream defaults, with the flags Godot's platform needs: W3C pointer events
// for hover, because Godot reports mouse hover only through pointer events, and
// imperative focus, because Godot views take keyboard focus.
class RNFeatureFlags : public facebook::react::ReactNativeFeatureFlagsDefaults {
public:
	bool shouldPressibilityUseW3CPointerEventsForHover() override { return true; }
	bool enableImperativeFocus() override { return true; }
};

void rn_install_feature_flags();
