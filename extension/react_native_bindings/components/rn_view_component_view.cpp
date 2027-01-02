#include "rn_view_component_view.h"

#include "../godot_compat.h"
#include "../interop/rn_dynamic.h"
#include "rn_resource_requests.h"
#include "rn_theme_metrics.h"

#include <godot_cpp/classes/style_box_flat.hpp>
#include <react/renderer/components/view/ViewEventEmitter.h>
#include <react/renderer/components/view/accessibilityPropsConversions.h>

#include <algorithm>

RNViewComponentView::RNViewComponentView(facebook::react::Tag p_tag) :
		RNComponentView(p_tag, memnew(RNViewControl)), view(Object::cast_to<RNViewControl>(get_control())) {
	bound_draw_reach();
}

RNViewComponentView::~RNViewComponentView() {
	RNResourceRequests::cancel(skin.request);
	RNResourceRequests::cancel(shared_material.request);
	RNResourceRequests::cancel(drag_preview.request);
}

// p_changed runs when the resource is unset and again when it loads.
template <typename T>
void RNViewComponentView::_load(PropResource<T> &r_resource, const String &p_path, const char *p_prop, const char *p_type, const std::function<void()> &p_changed) {
	if (p_path == r_resource.path) {
		return;
	}
	r_resource.path = p_path;
	RNResourceRequests::cancel(r_resource.request);
	r_resource.request = 0;
	r_resource.resource.unref();
	p_changed();
	if (p_path.is_empty()) {
		return;
	}
	r_resource.request = RNResourceRequests::request(p_path, p_type, [this, &r_resource, p_prop, p_type, p_changed](const Ref<Resource> &p_loaded, const String &p_error) {
		r_resource.request = 0;
		r_resource.resource = p_loaded;
		if (r_resource.resource.is_null()) {
			ERR_PRINT(vformat("E_RESOURCE: %s on React tag %d: %s", p_prop, get_tag(), p_error.is_empty() ? vformat("'%s' is not a %s.", r_resource.path, p_type) : p_error));
		}
		p_changed();
	});
}

// Whether godotStyleBox is a "Type/name" of the theme and not a path.
static bool names_theme_item(const std::string &p_stylebox) {
	return std::count(p_stylebox.begin(), p_stylebox.end(), '/') == 1;
}

// Only a schema can turn an Object handle back into an Object, and drag data has none.
static bool carries_godot_object(const folly::dynamic &p_value) {
	if (p_value.isArray()) {
		return std::any_of(p_value.begin(), p_value.end(), carries_godot_object);
	}
	if (!p_value.isObject()) {
		return false;
	}
	for (const auto &[key, value] : p_value.items()) {
		if ((key == "$godot" && value == "Object") || carries_godot_object(value)) {
			return true;
		}
	}
	return false;
}

void RNViewComponentView::_apply_drag() {
	Dictionary data;
	const folly::dynamic &declared = props->godotDragData;
	if (declared.isObject()) {
		const folly::dynamic *type = declared.get_ptr("type");
		if (!type || !type->isString()) {
			ERR_PRINT(vformat("E_VALIDATION: godotDragData on React tag %d needs a string 'type'.", get_tag()));
		} else if (carries_godot_object(declared)) {
			ERR_PRINT(vformat("E_VALIDATION: godotDragData on React tag %d cannot carry Godot objects.", get_tag()));
		} else {
			data = rn_typed_variant_from_dynamic(declared);
		}
	}
	const Array drop_types = props->godotDropTypes.isArray() ? Array(rn_variant_from_dynamic(props->godotDropTypes)) : Array();
	view->set_drag(data, drag_preview.resource, drop_types);
	if (effect) {
		effect->get_painter()->set_drag(data, drag_preview.resource, drop_types);
	}
}

void RNViewComponentView::_apply_material() {
	// Views using one resource keep their own uniform values.
	material.unref();
	if (shared_material.resource.is_valid()) {
		material = shared_material.resource->duplicate();
	}
	_apply_shader_parameters();
	if (painted_layout) {
		_apply_style();
	}
}

void RNViewComponentView::_apply_shader_parameters() {
	if (material.is_null() || !props->godotShaderParameters.isObject()) {
		return;
	}
	const Dictionary parameters = rn_typed_variant_from_dynamic(props->godotShaderParameters);
	for (const KeyValue<Variant, Variant> &parameter : rn_entries(parameters)) {
		material->set_shader_parameter(parameter.key, parameter.value);
	}
}

RNAccessibility rn_view_accessibility(const facebook::react::ViewProps &p_props) {
	using namespace facebook::react;
	RNAccessibility result;
	std::string role = p_props.role.value_or(Role::None) != Role::None ? toString(*p_props.role) : p_props.accessibilityRole;
	// Both mean "no role" in React Native.
	if (role == "none" || role == "presentation") {
		role.clear();
	}
	if (!role.empty()) {
		String description;
		result.role = rn_accessibility_role(rn_string(role), description);
		result.role_description = description;
	}
	if (const std::optional<AccessibilityState> &state = p_props.accessibilityState) {
		result.disabled = state->disabled;
		result.busy = state->busy;
		result.selected = state->selected;
		result.expanded = state->expanded;
		if (state->checked == AccessibilityState::Checked || state->checked == AccessibilityState::Unchecked) {
			result.checked = state->checked == AccessibilityState::Checked;
		}
		result.mixed = state->checked == AccessibilityState::Mixed;
	}
	const AccessibilityValue &value = p_props.accessibilityValue;
	if (value.min && value.max && value.now) {
		result.range = Vector3(*value.min, *value.max, *value.now);
	}
	if (value.text) {
		result.value_text = rn_string(*value.text);
	}
	result.hidden = p_props.accessibilityElementsHidden || p_props.importantForAccessibility == ImportantForAccessibility::NoHideDescendants;
	result.modal = p_props.accessibilityViewIsModal;
	result.grouped = p_props.accessible;
	result.clickable = p_props.accessible || !role.empty();
	for (const AccessibilityAction &action : p_props.accessibilityActions) {
		bool named = false;
		for (const RNNamedAccessibilityAction &known : RN_NAMED_ACCESSIBILITY_ACTIONS) {
			if (action.name == known.name) {
				result.*known.listed = true;
				named = true;
			}
		}
		if (!named) {
			result.custom_names.push_back(rn_string(action.name));
			result.custom_labels.push_back(rn_string(action.label.value_or(action.name)));
		}
	}
	return result;
}

RNAccessibility RNViewComponentView::get_accessibility() const {
	return rn_view_accessibility(*props);
}

RNStyleBox::Paint rn_view_paint(const facebook::react::ViewProps &p_props, const facebook::react::LayoutMetrics &p_layout, std::shared_ptr<const RNThemeMetrics> p_theme) {
	using namespace facebook::react;
	const BorderMetrics border = p_props.resolveBorderMetrics(p_layout);
	RNStyleBox::Paint paint;
	paint.border_box = rn_rounded_rect(Rect2(Point2(), Size2(p_layout.frame.size.width, p_layout.frame.size.height)), border.borderRadii);
	paint.widths[SIDE_LEFT] = border.borderWidths.left;
	paint.widths[SIDE_TOP] = border.borderWidths.top;
	paint.widths[SIDE_RIGHT] = border.borderWidths.right;
	paint.widths[SIDE_BOTTOM] = border.borderWidths.bottom;
	paint.colors[SIDE_LEFT] = rn_godot_color(border.borderColors.left, p_theme.get(), ::Color(0, 0, 0));
	paint.colors[SIDE_TOP] = rn_godot_color(border.borderColors.top, p_theme.get(), ::Color(0, 0, 0));
	paint.colors[SIDE_RIGHT] = rn_godot_color(border.borderColors.right, p_theme.get(), ::Color(0, 0, 0));
	paint.colors[SIDE_BOTTOM] = rn_godot_color(border.borderColors.bottom, p_theme.get(), ::Color(0, 0, 0));
	paint.styles[SIDE_LEFT] = border.borderStyles.left;
	paint.styles[SIDE_TOP] = border.borderStyles.top;
	paint.styles[SIDE_RIGHT] = border.borderStyles.right;
	paint.styles[SIDE_BOTTOM] = border.borderStyles.bottom;
	paint.background = rn_godot_color(p_props.backgroundColor, p_theme.get());
	paint.images = p_props.backgroundImage;
	paint.sizes = p_props.backgroundSize;
	paint.positions = p_props.backgroundPosition;
	paint.repeats = p_props.backgroundRepeat;
	paint.shadows = p_props.boxShadow;
	paint.outline_color = rn_godot_color(p_props.outlineColor, p_theme.get(), ::Color(0, 0, 0));
	paint.outline_width = p_props.outlineWidth;
	paint.outline_offset = p_props.outlineOffset;
	paint.outline_style = p_props.outlineStyle;
	paint.theme = std::move(p_theme);
	return paint;
}

RNViewControl *RNViewComponentView::_painter() const {
	return effect ? effect->get_painter() : view;
}

Control *RNViewComponentView::get_styled_container() const {
	if (clip) {
		return clip;
	}
	return _painter();
}

void RNViewComponentView::_restructure(bool p_effect, bool p_clip) {
	if (p_effect == (effect != nullptr) && p_clip == (clip != nullptr)) {
		return;
	}
	Control *previous = get_styled_container();
	Vector<Control *> children;
	Control *focused = nullptr;
	for (int i = 0; i < previous->get_child_count(); ++i) {
		if (Control *child = Object::cast_to<Control>(previous->get_child(i))) {
			children.push_back(child);
			if (Control *owner = child->is_inside_tree() ? child->get_viewport()->gui_get_focus_owner() : nullptr; owner && (owner == child || child->is_ancestor_of(owner))) {
				focused = owner;
			}
		}
	}
	for (Control *child : children) {
		previous->remove_child(child);
	}
	if (clip) {
		clip->get_parent()->remove_child(clip);
		memdelete(clip);
		clip = nullptr;
	}
	if (p_effect != (effect != nullptr)) {
		if (effect) {
			view->remove_child(effect);
			memdelete(effect);
			effect = nullptr;
		} else {
			effect = memnew(RNEffectHost);
			view->add_child(effect, false, Node::INTERNAL_MODE_FRONT);
			view->copy_drag_to(effect->get_painter());
		}
	}
	if (p_clip) {
		clip = memnew(RNClipControl);
		_painter()->add_child(clip, false, Node::INTERNAL_MODE_FRONT);
	}
	Control *container = get_styled_container();
	for (Control *child : children) {
		container->add_child(child);
		rn_inherit_clip(child);
	}
	forget_children_culling();
	if (focused && focused->is_inside_tree()) {
		focused->grab_focus();
	}
}

static facebook::react::LayoutMetrics unplaced(facebook::react::LayoutMetrics p_layout) {
	p_layout.frame.origin = {};
	return p_layout;
}

// How far past a view a StyleBox may draw.
static real_t stylebox_reach(const Ref<StyleBox> &p_box) {
	if (p_box.is_null()) {
		return 0;
	}
	const StyleBoxFlat *flat = Object::cast_to<StyleBoxFlat>(*p_box);
	if (!flat || !flat->get_skew().is_zero_approx()) {
		return INFINITY;
	}
	real_t expand = 0;
	for (int side = 0; side < 4; ++side) {
		expand = MAX(expand, flat->get_expand_margin(Side(side)));
	}
	return expand + flat->get_shadow_size() + flat->get_shadow_offset().length() + 1;
}

void RNViewComponentView::_apply_style() {
	using namespace facebook::react;
	painted_layout = unplaced(layout_metrics);
	const RNStyleBox::Paint paint = rn_view_paint(*props, layout_metrics, theme);
	const ::Vector<RNFilterStage> stages = rn_filter_stages(props->filter, theme.get());
	const bool needs_effect = !stages.is_empty() || props->mixBlendMode != BlendMode::Normal || props->isolation == Isolation::Isolate || material.is_valid();
	const StringName theme_type = rn_string(props->godotThemeType);
	const Ref<StyleBox> box = theme && names_theme_item(props->godotStyleBox) ? theme->find_stylebox(props->godotStyleBox) : skin.resource;
	const bool skinned = box.is_valid() || theme_type != StringName();
	// The painter clips its children itself unless that would cut its own
	// paint or let them take input inside its hit slop.
	const bool clips_children = props->getClipsContentToBounds();
	const bool painter_clips = clips_children && !skinned && !paint.reaches_outside_padding_box() && props->hitSlop == EdgeInsets();
	// Only Godot knows how far a theme's box or a shader draws.
	const real_t box_reach = theme_type != StringName() ? INFINITY : stylebox_reach(box);
	raise_draw_reach(material.is_valid() ? INFINITY : paint.extent() + box_reach + rn_filter_extent(stages));
	_restructure(needs_effect, clips_children && !painter_clips);
	if (effect) {
		view->set_child_clip(std::nullopt);
	}
	view->set_skin(effect ? Ref<StyleBox>() : box, effect ? StringName() : theme_type);
	view->set_paint(paint, !effect);
	const Size2 size = paint.border_box.rect.size;
	if (effect) {
		// Filters spread the painted box, shadows and outline included, so their reaches add up.
		effect->configure(size, paint.extent() + rn_filter_extent(stages), stages, props->mixBlendMode, material);
		effect->get_painter()->set_skin(box, theme_type);
		effect->get_painter()->set_paint(paint);
	}
	_painter()->set_child_clip(painter_clips ? std::optional(paint.padding_box()) : std::nullopt);
	if (clip) {
		clip->set_size(size);
		clip->set_shape(paint.padding_box());
	}
}

void RNViewComponentView::_check_theme_stylebox() {
	const bool missing = theme && names_theme_item(props->godotStyleBox) && theme->find_stylebox(props->godotStyleBox).is_null();
	if (missing && !reported_stylebox) {
		ERR_PRINT(vformat("E_RESOURCE: godotStyleBox on React tag %d: the theme has no StyleBox '%s'.", get_tag(), rn_string(props->godotStyleBox)));
	}
	reported_stylebox = missing;
}

void RNViewComponentView::theme_changed() {
	_check_theme_stylebox();
	if (painted_layout) {
		_apply_style();
	}
}

static bool names_focus_neighbors(const facebook::react::ViewProps &p_props) {
	return p_props.nextFocusDown || p_props.nextFocusForward || p_props.nextFocusLeft || p_props.nextFocusRight || p_props.nextFocusUp;
}

// Whether anything rn_view_paint, filters, blending or clipping read differs.
bool rn_view_paint_changed(const facebook::react::ViewProps &p_old, const facebook::react::ViewProps &p_new, const facebook::react::LayoutMetrics &p_layout) {
	return p_old.resolveBorderMetrics(p_layout) != p_new.resolveBorderMetrics(p_layout) || p_old.backgroundColor != p_new.backgroundColor || p_old.backgroundImage != p_new.backgroundImage ||
			p_old.backgroundSize != p_new.backgroundSize || p_old.backgroundPosition != p_new.backgroundPosition || p_old.backgroundRepeat != p_new.backgroundRepeat ||
			p_old.boxShadow != p_new.boxShadow || p_old.outlineColor != p_new.outlineColor || p_old.outlineWidth != p_new.outlineWidth || p_old.outlineOffset != p_new.outlineOffset ||
			p_old.outlineStyle != p_new.outlineStyle || p_old.filter != p_new.filter || p_old.mixBlendMode != p_new.mixBlendMode || p_old.isolation != p_new.isolation ||
			p_old.getClipsContentToBounds() != p_new.getClipsContentToBounds() || p_old.hitSlop != p_new.hitSlop || p_old.godotThemeType != p_new.godotThemeType || p_old.godotStyleBox != p_new.godotStyleBox;
}

static bool accessibility_changed(const facebook::react::ViewProps &p_old, const facebook::react::ViewProps &p_new) {
	return p_old.role != p_new.role || p_old.accessibilityRole != p_new.accessibilityRole || p_old.accessibilityState != p_new.accessibilityState ||
			p_old.accessibilityValue != p_new.accessibilityValue || p_old.accessibilityElementsHidden != p_new.accessibilityElementsHidden ||
			p_old.importantForAccessibility != p_new.importantForAccessibility || p_old.accessibilityViewIsModal != p_new.accessibilityViewIsModal ||
			p_old.accessible != p_new.accessible || p_old.accessibilityActions != p_new.accessibilityActions || p_old.accessibilityLabel != p_new.accessibilityLabel ||
			p_old.accessibilityHint != p_new.accessibilityHint;
}

// Native Animated updates props every frame, so only the groups whose props
// changed are applied again, as upstream's views compare old and new props.
void RNViewComponentView::update_props(const facebook::react::Props::Shared &p_old, const facebook::react::Props::Shared &p_new) {
	using facebook::react::PointerEventsMode;
	const std::shared_ptr<const facebook::react::ViewProps> old = props;
	RNComponentView::update_props(p_old, p_new);
	const bool first = !old;
	const auto is_drop_shadow = [](const facebook::react::FilterFunction &p_function) { return p_function.type == facebook::react::FilterType::DropShadow; };
	if (!reported_drop_shadows && std::count_if(props->filter.begin(), props->filter.end(), is_drop_shadow) > RN_MAX_DROP_SHADOWS) {
		reported_drop_shadows = true;
		WARN_PRINT(vformat("E_UNSUPPORTED_STYLE: React tag %d has more than %d drop-shadow filters; the later ones are ignored.", get_tag(), RN_MAX_DROP_SHADOWS));
	}
	const bool self_targetable = props->pointerEvents != PointerEventsMode::None && props->pointerEvents != PointerEventsMode::BoxNone;
	if (first || old->pointerEvents != props->pointerEvents || old->focusable != props->focusable) {
		view->set_focus_mode(self_targetable && props->focusable ? Control::FOCUS_ALL : Control::FOCUS_NONE);
	}
	if (first || old->pointerEvents != props->pointerEvents || old->godotContextMenu != props->godotContextMenu) {
		view->set_menu_entries(self_targetable ? Array(rn_variant_from_dynamic(props->godotContextMenu)) : Array());
	}
	if (first || accessibility_changed(*old, *props)) {
		view->set_accessibility(get_accessibility());
	}
	if (first || old->tooltip != props->tooltip) {
		view->set_tooltip_text(rn_string(props->tooltip));
	}
	if (first || old->hitSlop != props->hitSlop) {
		view->set_hit_slop(Vector4(props->hitSlop.left, props->hitSlop.top, props->hitSlop.right, props->hitSlop.bottom));
	}
	if (first || old->godotStyleBox != props->godotStyleBox) {
		const String name = rn_string(props->godotStyleBox);
		_load(skin, names_theme_item(props->godotStyleBox) ? String() : name, "godotStyleBox", "StyleBox", [this]() {
			if (painted_layout) {
				_apply_style();
			}
		});
		reported_stylebox = false;
		_check_theme_stylebox();
	}
	if (first || old->godotMaterial != props->godotMaterial) {
		_load(shared_material, rn_string(props->godotMaterial), "godotMaterial", "ShaderMaterial", [this]() { _apply_material(); });
	}
	if (first || old->godotShaderParameters != props->godotShaderParameters) {
		_apply_shader_parameters();
	}
	if (first || old->godotDragPreview != props->godotDragPreview) {
		const folly::dynamic *preview_uri = props->godotDragPreview.isObject() ? props->godotDragPreview.get_ptr("uri") : nullptr;
		_load(drag_preview, preview_uri && preview_uri->isString() ? rn_string(preview_uri->getString()) : String(), "godotDragPreview", "Texture2D", [this]() { _apply_drag(); });
	}
	preferred_focus_pending = props->hasTVPreferredFocus && (preferred_focus_pending || !(old && old->hasTVPreferredFocus));
	// Neighbors that GDScript set through the native node stay until React
	// names some of its own.
	if (!has_focus_references() && old && names_focus_neighbors(*old)) {
		resolve_focus_references([](facebook::react::Tag) { return nullptr; });
	}
	// A new view paints once its first layout arrives.
	if (painted_layout && (first || rn_view_paint_changed(*old, *props, layout_metrics))) {
		_apply_style();
	}
	if (first || old->godotDragData != props->godotDragData || old->godotDropTypes != props->godotDropTypes) {
		_apply_drag();
	}
}

bool RNViewComponentView::has_focus_references() const {
	return preferred_focus_pending || names_focus_neighbors(*props);
}

void RNViewComponentView::resolve_focus_references(const std::function<Control *(facebook::react::Tag p_tag)> &p_find_focus_control) {
	Control *focus = get_focus_control();
	const auto path_to = [&](const std::optional<int> &p_tag) {
		Control *target = p_tag ? p_find_focus_control(*p_tag) : nullptr;
		return target && focus->is_inside_tree() && target->is_inside_tree() ? focus->get_path_to(target) : NodePath();
	};
	focus->set_focus_neighbor(SIDE_TOP, path_to(props->nextFocusUp));
	focus->set_focus_neighbor(SIDE_BOTTOM, path_to(props->nextFocusDown));
	focus->set_focus_neighbor(SIDE_LEFT, path_to(props->nextFocusLeft));
	focus->set_focus_neighbor(SIDE_RIGHT, path_to(props->nextFocusRight));
	focus->set_focus_next(path_to(props->nextFocusForward));
	if (preferred_focus_pending && focus->is_visible_in_tree() && focus->get_focus_mode_with_override() != Control::FOCUS_NONE) {
		preferred_focus_pending = false;
		focus->call_deferred("grab_focus");
	}
}

void RNViewComponentView::update_layout(const facebook::react::LayoutMetrics &p_metrics) {
	RNComponentView::update_layout(p_metrics);
	if (props && painted_layout != unplaced(p_metrics)) {
		_apply_style();
	}
}

void RNViewComponentView::update_event_emitter(const facebook::react::EventEmitter::Shared &p_emitter) {
	RNComponentView::update_event_emitter(p_emitter);
	auto emitter = std::static_pointer_cast<const facebook::react::ViewEventEmitter>(p_emitter);
	if (!emitter) {
		view->set_menu_callbacks(nullptr, nullptr);
		view->set_focus_callback(nullptr);
		view->set_accessibility_callbacks(nullptr, nullptr);
		view->set_drag_callbacks(nullptr, nullptr);
		if (effect) {
			effect->get_painter()->set_drag_callbacks(nullptr, nullptr);
		}
		return;
	}
	const auto emit_drop = [emitter, control = view](const Variant &p_data, const Point2 &p_point) {
		const Point2 page = control->get_global_transform_with_canvas().xform(p_point);
		emitter->onGodotDrop(rn_dynamic_from_variant(p_data), p_point.x, p_point.y, page.x, page.y);
	};
	const auto emit_drag_end = [emitter, control = view](bool p_successful) {
		const Point2 page = control->get_global_mouse_position();
		emitter->onGodotDragEnd(p_successful, page.x, page.y);
	};
	view->set_drag_callbacks(emit_drop, emit_drag_end);
	if (effect) {
		effect->get_painter()->set_drag_callbacks(emit_drop, emit_drag_end);
	}
	view->set_accessibility_callbacks([emitter]() { emitter->onKeyboardClick(); }, [emitter](const String &p_name) { emitter->onAccessibilityAction(p_name.utf8().get_data()); });
	view->set_menu_callbacks([emitter](const String &p_id) { emitter->onGodotContextMenuAction(p_id.utf8().get_data()); }, nullptr);
	view->set_focus_callback([emitter](bool p_focused) {
		if (p_focused) {
			emitter->onFocus();
		} else {
			emitter->onBlur();
		}
	});
}

void RNViewComponentView::handle_command(const std::string &p_name, const folly::dynamic &) {
	if (p_name == "focus") {
		view->grab_focus();
	} else if (p_name == "blur") {
		view->release_focus();
	}
}
