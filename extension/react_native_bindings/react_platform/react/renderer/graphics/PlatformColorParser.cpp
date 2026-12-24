#include "PlatformColorParser.h"

#include "components/rn_theme_metrics.h"

namespace facebook::react {

SharedColor parsePlatformColor(const ContextContainer &contextContainer, int32_t surfaceId, const RawValue &value) {
	if (!value.hasType<std::unordered_map<std::string, std::vector<std::string>>>()) {
		return {};
	}
	const auto color = (std::unordered_map<std::string, std::vector<std::string>>)value;
	const auto names = color.find("theme_colors");
	if (names == color.end()) {
		return {};
	}
	const auto theme = contextContainer.at<std::shared_ptr<const RNThemeMetricsStore>>(RNThemeMetricsStore::CONTEXT_KEY);
	const uint32_t item = rn_theme_color_item(names->second);
	const std::optional<::Color> resolved = theme->get(surfaceId)->find_color(item);
	if (!resolved) {
		rn_report_missing_theme_color(item);
	}
	return Color(int32_t(resolved.value_or(::Color(0, 0, 0, 0)).to_argb32()), item);
}

} // namespace facebook::react
