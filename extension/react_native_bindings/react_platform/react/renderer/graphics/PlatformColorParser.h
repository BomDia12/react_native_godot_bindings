#pragma once

#include <react/renderer/core/RawValue.h>
#include <react/renderer/graphics/Color.h>
#include <react/renderer/graphics/fromRawValueShared.h>
#include <react/utils/ContextContainer.h>

namespace facebook::react {

// Reads the names PlatformColor() was given against the surface's theme.
SharedColor parsePlatformColor(const ContextContainer &contextContainer, int32_t surfaceId, const RawValue &value);

inline void fromRawValue(const ContextContainer &contextContainer, int32_t surfaceId, const RawValue &value, SharedColor &result) {
	fromRawValueShared(contextContainer, surfaceId, value, result, parsePlatformColor);
	if (result) {
		(*result).given = true;
	}
}

} // namespace facebook::react
