#include "rn_theme_metrics.h"

#include "../godot_compat.h"

#include <godot_cpp/classes/check_button.hpp>
#include <godot_cpp/classes/h_slider.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/progress_bar.hpp>
#include <godot_cpp/classes/theme.hpp>
#include <godot_cpp/classes/theme_db.hpp>
#include <godot_cpp/classes/v_slider.hpp>
#include <godot_cpp/classes/window.hpp>

#include <algorithm>
#include <deque>

namespace {

Rect2 content_margins(Control *p_owner, const StringName &p_type) {
	const Ref<StyleBox> style = p_owner->get_theme_stylebox(SNAME("normal"), p_type);
	if (style.is_null()) {
		return Rect2();
	}
	return Rect2(style->get_margin(SIDE_LEFT), style->get_margin(SIDE_TOP), style->get_margin(SIDE_RIGHT), style->get_margin(SIDE_BOTTOM));
}

template <typename T>
Size2 native_minimum_size(Control *p_owner, const StringName &p_variation = StringName()) {
	T *probe = memnew(T);
	probe->set_theme_type_variation(p_variation);
	p_owner->add_child(probe, false, Node::INTERNAL_MODE_BACK);
	const Size2 size = probe->get_combined_minimum_size();
	p_owner->remove_child(probe);
	memdelete(probe);
	return size;
}

// The themes p_owner resolves items from, in the order Godot looks in them.
Vector<Ref<Theme>> themes_of(Control *p_owner) {
	Vector<Ref<Theme>> themes;
	const auto collect = [&](const Ref<Theme> &p_theme) {
		if (p_theme.is_valid()) {
			themes.push_back(p_theme);
		}
	};
	for (Node *node = p_owner; node; node = node->get_parent()) {
		if (const Control *control = Object::cast_to<Control>(node)) {
			collect(control->get_theme());
		} else if (const Window *window = Object::cast_to<Window>(node)) {
			collect(window->get_theme());
		} else {
			break;
		}
	}
	collect(ThemeDB::get_singleton()->get_project_theme());
	collect(ThemeDB::get_singleton()->get_default_theme());
	return themes;
}

// Every variation of p_class in p_owner's themes.
Vector<StringName> theme_variations(Control *p_owner, const StringName &p_class) {
	Vector<StringName> variations = { StringName() };
	for (const Ref<Theme> &theme : themes_of(p_owner)) {
		for (const StringName &name : theme->get_type_variation_list(p_class)) {
			if (!variations.has(name)) {
				variations.push_back(name);
			}
		}
	}
	return variations;
}

std::string variation_key(const StringName &p_variation) {
	return String(p_variation).utf8().get_data();
}

template <typename T>
void capture_sized_type(RNThemeMetrics &r_metrics, Control *p_owner, const char *p_class) {
	for (const StringName &variation : theme_variations(p_owner, p_class)) {
		r_metrics.types[{ p_class, variation_key(variation) }].minimum_size = native_minimum_size<T>(p_owner, variation);
	}
}

void capture_text_type(RNThemeMetrics &r_metrics, Control *p_owner) {
	const char *text_class = "RichTextLabel";
	for (const StringName &variation : theme_variations(p_owner, text_class)) {
		const StringName type = variation == StringName() ? StringName(text_class) : variation;
		RNThemeTypeMetrics &metrics = r_metrics.types[{ text_class, variation_key(variation) }];
		metrics.font = p_owner->get_theme_font(SNAME("normal_font"), type);
		metrics.font_size = p_owner->get_theme_font_size(SNAME("normal_font_size"), type);
		metrics.color = p_owner->get_theme_color(SNAME("default_color"), type);
		for (const RNRichTextFontItem &item : RN_RICH_TEXT_FONT_ITEMS) {
			metrics.rich_fonts.push_back(p_owner->get_theme_font(item.font, type));
			metrics.rich_font_sizes.push_back(p_owner->get_theme_font_size(item.font_size, type));
		}
		metrics.rich_line_separation = p_owner->get_theme_constant(SNAME("line_separation"), type);
		metrics.rich_paragraph_separation = p_owner->get_theme_constant(SNAME("paragraph_separation"), type);
		metrics.rich_style = p_owner->get_theme_stylebox(SNAME("normal"), type);
	}
}

std::string item_key(const StringName &p_type, const StringName &p_name) {
	return (String(p_type) + "/" + String(p_name)).utf8().get_data();
}

void capture_styleboxes(RNThemeMetrics &r_metrics, Control *p_owner) {
	for (const Ref<Theme> &theme : themes_of(p_owner)) {
		RNThemeStyleBoxes styleboxes;
		for (const StringName &type : theme->get_stylebox_type_list()) {
			for (const StringName &name : theme->get_stylebox_list(type)) {
				styleboxes[item_key(type, name)] = theme->get_stylebox(name, type);
			}
		}
		r_metrics.styleboxes.push_back(std::move(styleboxes));
	}
}

void capture_colors(RNThemeMetrics &r_metrics, Control *p_owner) {
	for (const Ref<Theme> &theme : themes_of(p_owner)) {
		RNThemeColors colors;
		for (const StringName &type : theme->get_color_type_list()) {
			for (const StringName &name : theme->get_color_list(type)) {
				colors[item_key(type, name)] = theme->get_color(name, type);
			}
		}
		if (!colors.empty()) {
			r_metrics.colors.push_back(std::make_shared<const RNThemeColors>(std::move(colors)));
		}
	}
}

// The keys a theme can have an item under: its type's, then those of the
// type's native ancestors, as Control::get_theme_color() looks.
std::vector<std::string> item_keys(const std::string &p_name) {
	const String full = rn_string(p_name);
	const String name = full.get_slice("/", 1);
	std::vector<std::string> keys;
	for (StringName type = full.get_slice("/", 0); type != StringName(); type = ClassDB::class_exists(type) ? ClassDB::get_parent_class(type) : StringName()) {
		keys.push_back(item_key(type, name));
	}
	return keys;
}

struct ThemeColorItem {
	std::vector<std::string> names;
	std::vector<std::vector<std::string>> keys;
	bool reported = false;
};

// Items are numbered from 1 and kept for the process, as parsed props hold them.
std::mutex theme_color_items_mutex;
std::deque<ThemeColorItem> theme_color_items;

} // namespace

uint32_t rn_theme_color_item(const std::vector<std::string> &p_names) {
	std::lock_guard lock(theme_color_items_mutex);
	const auto found = std::find_if(theme_color_items.begin(), theme_color_items.end(), [&](const ThemeColorItem &p_item) { return p_item.names == p_names; });
	if (found != theme_color_items.end()) {
		return found - theme_color_items.begin() + 1;
	}
	ThemeColorItem item;
	item.names = p_names;
	for (const std::string &name : p_names) {
		item.keys.push_back(item_keys(name));
	}
	theme_color_items.push_back(std::move(item));
	return theme_color_items.size();
}

void rn_report_missing_theme_color(uint32_t p_item) {
	std::lock_guard lock(theme_color_items_mutex);
	ThemeColorItem &item = theme_color_items[p_item - 1];
	if (item.reported) {
		return;
	}
	item.reported = true;
	PackedStringArray names;
	for (const std::string &name : item.names) {
		names.push_back(rn_string(name));
	}
	WARN_PRINT(vformat("E_UNKNOWN_THEME_COLOR: The theme has none of PlatformColor('%s'), so it draws transparent. Name a Godot theme color as 'Type/name', such as 'Button/font_color'.", String("', '").join(names)));
}

RNThemedFontFamily RNThemedFontFamily::parse(const std::string &p_font_family) {
	if (!p_font_family.starts_with(PREFIX)) {
		return { "", p_font_family };
	}
	const std::string rest = p_font_family.substr(strlen(PREFIX));
	const size_t separator = rest.find('|');
	return separator == std::string::npos ? RNThemedFontFamily{ rest, "" } : RNThemedFontFamily{ rest.substr(0, separator), rest.substr(separator + 1) };
}

const RNThemeTypeMetrics &RNThemeMetrics::get_type(const char *p_class, const std::string &p_variation) const {
	static const RNThemeTypeMetrics no_metrics{};
	auto found = types.find({ p_class, p_variation });
	if (found == types.end()) {
		found = types.find({ p_class, "" });
	}
	return found == types.end() ? no_metrics : found->second;
}

std::optional<Color> RNThemeMetrics::find_color(uint32_t p_item) const {
	std::lock_guard lock(theme_color_items_mutex);
	for (const std::vector<std::string> &keys : theme_color_items[p_item - 1].keys) {
		for (const std::shared_ptr<const RNThemeColors> &theme : colors) {
			for (const std::string &key : keys) {
				if (const auto found = theme->find(key); found != theme->end()) {
					return found->second;
				}
			}
		}
	}
	return std::nullopt;
}

Ref<StyleBox> RNThemeMetrics::find_stylebox(const std::string &p_name) const {
	const std::vector<std::string> keys = item_keys(p_name);
	for (const RNThemeStyleBoxes &theme : styleboxes) {
		for (const std::string &key : keys) {
			if (const auto found = theme.find(key); found != theme.end()) {
				return found->second;
			}
		}
	}
	return Ref<StyleBox>();
}

RNThemeMetrics RNThemeMetrics::capture(Control *p_theme_owner, uint64_t p_revision) {
	RNThemeMetrics metrics;
	metrics.revision = p_revision;
	metrics.text_font = p_theme_owner->get_theme_font(SNAME("normal_font"), SNAME("RichTextLabel"));
	metrics.text_font_size = p_theme_owner->get_theme_font_size(SNAME("normal_font_size"), SNAME("RichTextLabel"));
	metrics.text_color = p_theme_owner->get_theme_color(SNAME("default_color"), SNAME("RichTextLabel"));
	metrics.editor_font = p_theme_owner->get_theme_font(SNAME("font"), SNAME("LineEdit"));
	metrics.editor_font_size = p_theme_owner->get_theme_font_size(SNAME("font_size"), SNAME("LineEdit"));
	metrics.line_edit_margins = content_margins(p_theme_owner, SNAME("LineEdit"));
	metrics.text_edit_margins = content_margins(p_theme_owner, SNAME("TextEdit"));
	metrics.text_edit_line_spacing = p_theme_owner->get_theme_constant(SNAME("line_spacing"), SNAME("TextEdit"));
	metrics.switch_size = native_minimum_size<CheckButton>(p_theme_owner);
	metrics.progress_bar_size = native_minimum_size<ProgressBar>(p_theme_owner);
	capture_text_type(metrics, p_theme_owner);
	capture_sized_type<ProgressBar>(metrics, p_theme_owner, "ProgressBar");
	capture_sized_type<HSlider>(metrics, p_theme_owner, "HSlider");
	capture_sized_type<VSlider>(metrics, p_theme_owner, "VSlider");
	capture_colors(metrics, p_theme_owner);
	capture_styleboxes(metrics, p_theme_owner);
	return metrics;
}

bool RNThemeMetrics::same_theme_as(const RNThemeMetrics &p_other) const {
	const auto same_colors = [](const std::shared_ptr<const RNThemeColors> &p_a, const std::shared_ptr<const RNThemeColors> &p_b) { return *p_a == *p_b; };
	return text_font == p_other.text_font && text_font_size == p_other.text_font_size && text_color == p_other.text_color && editor_font == p_other.editor_font && editor_font_size == p_other.editor_font_size && line_edit_margins == p_other.line_edit_margins && text_edit_margins == p_other.text_edit_margins && text_edit_line_spacing == p_other.text_edit_line_spacing && switch_size == p_other.switch_size && progress_bar_size == p_other.progress_bar_size && types == p_other.types && styleboxes == p_other.styleboxes && std::equal(colors.begin(), colors.end(), p_other.colors.begin(), p_other.colors.end(), same_colors);
}

void RNThemeMetricsStore::publish(RNThemeMetrics p_metrics) {
	std::lock_guard lock(mutex);
	if (!fallback->same_theme_as(p_metrics)) {
		fallback = std::make_shared<const RNThemeMetrics>(std::move(p_metrics));
	}
}

void RNThemeMetricsStore::publish(int p_surface, RNThemeMetrics p_metrics) {
	std::lock_guard lock(mutex);
	// Surfaces mostly resolve from the same themes, so equal tables are kept once.
	for (std::shared_ptr<const RNThemeColors> &colors : p_metrics.colors) {
		for (const std::shared_ptr<const RNThemeColors> &kept : fallback->colors) {
			if (*colors == *kept) {
				colors = kept;
				break;
			}
		}
	}
	auto found = surfaces.find(p_surface);
	if (found == surfaces.end() || !found->second->same_theme_as(p_metrics)) {
		surfaces[p_surface] = std::make_shared<const RNThemeMetrics>(std::move(p_metrics));
	}
}

void RNThemeMetricsStore::forget(int p_surface) {
	std::lock_guard lock(mutex);
	surfaces.erase(p_surface);
}

std::shared_ptr<const RNThemeMetrics> RNThemeMetricsStore::get(int p_surface) const {
	std::lock_guard lock(mutex);
	auto found = surfaces.find(p_surface);
	return found == surfaces.end() ? fallback : found->second;
}
