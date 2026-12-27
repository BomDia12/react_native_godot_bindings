#include "rn_component_view.h"

#include "../components/rn_clip.h"
#include "../components/rn_exact_rect.h"
#include "../components/rn_style_box.h"
#include "../components/rn_text_control.h"
#include "../godot_compat.h"
#include "../interop/rn_dynamic.h"
#include "../rn_godot.h"

#include <godot_cpp/classes/accessibility_server.hpp>
#include <godot_cpp/classes/rendering_server.hpp>

#include <algorithm>
#include <utility>

using namespace facebook::react;

namespace {

// The cursor of each React control, by its ObjectID; AUTO_CURSOR inherits
// the nearest React ancestor's, as CSS does.
constexpr int AUTO_CURSOR = -1;
HashMap<ObjectID, int> &react_cursors() {
	static HashMap<ObjectID, int> cursors;
	return cursors;
}

// Cursors with no Godot shape map to the arrow.
std::optional<Control::CursorShape> cursor_shape(Cursor p_cursor) {
	switch (p_cursor) {
		case Cursor::Default:
			return Control::CURSOR_ARROW;
		case Cursor::Pointer:
			return Control::CURSOR_POINTING_HAND;
		case Cursor::Text:
			return Control::CURSOR_IBEAM;
		case Cursor::Wait:
			return Control::CURSOR_WAIT;
		case Cursor::Progress:
			return Control::CURSOR_BUSY;
		case Cursor::Move:
		case Cursor::AllScroll:
			return Control::CURSOR_MOVE;
		case Cursor::NotAllowed:
		case Cursor::NoDrop:
			return Control::CURSOR_FORBIDDEN;
		case Cursor::Help:
			return Control::CURSOR_HELP;
		case Cursor::Crosshair:
			return Control::CURSOR_CROSS;
		case Cursor::Grab:
		case Cursor::Grabbing:
			return Control::CURSOR_DRAG;
		case Cursor::NSResize:
		case Cursor::NResize:
		case Cursor::SResize:
			return Control::CURSOR_VSIZE;
		case Cursor::EWResize:
		case Cursor::EResize:
		case Cursor::WResize:
			return Control::CURSOR_HSIZE;
		case Cursor::NESWResize:
		case Cursor::NEResize:
		case Cursor::SWResize:
			return Control::CURSOR_BDIAGSIZE;
		case Cursor::NWSEResize:
		case Cursor::NWResize:
		case Cursor::SEResize:
			return Control::CURSOR_FDIAGSIZE;
		case Cursor::ColResize:
			return Control::CURSOR_HSPLIT;
		case Cursor::RowResize:
			return Control::CURSOR_VSPLIT;
		default:
			return std::nullopt;
	}
}

AccessibilityServer::AccessibilityLiveMode live_mode(AccessibilityLiveRegion p_region) {
	switch (p_region) {
		case AccessibilityLiveRegion::Assertive:
			return AccessibilityServer::LIVE_ASSERTIVE;
		case AccessibilityLiveRegion::Polite:
			return AccessibilityServer::LIVE_POLITE;
		default:
			return AccessibilityServer::LIVE_OFF;
	}
}

void refresh_cursors(Node *p_node, Control::CursorShape p_inherited) {
	Control::CursorShape shape = p_inherited;
	if (const int *own = react_cursors().getptr(ObjectID(p_node->get_instance_id()))) {
		shape = *own == AUTO_CURSOR ? p_inherited : Control::CursorShape(*own);
		Object::cast_to<Control>(p_node)->set_default_cursor_shape(shape);
	}
	for (int i = 0; i < p_node->get_child_count(true); ++i) {
		refresh_cursors(p_node->get_child(i, true), shape);
	}
}

} // namespace

RNRoundedRect rn_rounded_rect(const Rect2 &p_rect, const BorderRadii &p_radii) {
	const Vector2 radii[4] = {
		Vector2(p_radii.topLeft.horizontal, p_radii.topLeft.vertical),
		Vector2(p_radii.topRight.horizontal, p_radii.topRight.vertical),
		Vector2(p_radii.bottomRight.horizontal, p_radii.bottomRight.vertical),
		Vector2(p_radii.bottomLeft.horizontal, p_radii.bottomLeft.vertical),
	};
	return RNRoundedRect::normalized(p_rect, radii);
}

void rn_refresh_cursors(Control *p_subtree) {
	Control::CursorShape inherited = Control::CURSOR_ARROW;
	for (Node *node = p_subtree->get_parent(); node; node = node->get_parent()) {
		if (const int *own = react_cursors().getptr(ObjectID(node->get_instance_id())); own && *own != AUTO_CURSOR) {
			inherited = Control::CursorShape(*own);
			break;
		}
	}
	refresh_cursors(p_subtree, inherited);
}

RNComponentView::RNComponentView(Tag p_tag, Control *p_control) :
		control(p_control), control_id(p_control->get_instance_id()), tag(p_tag) {
	control->set_meta(TAG_META, tag);
}

RNComponentView::~RNComponentView() {
	if (parent) {
		std::erase(parent->react_children, this);
	}
	for (RNComponentView *child : react_children) {
		child->parent = nullptr;
	}
	react_cursors().erase(control_id);
	if (!owns_control) {
		if (ObjectDB::get_instance(control_id)) {
			control->remove_meta(TAG_META);
		}
		return;
	}
	if (ObjectDB::get_instance(control_id)) {
		if (control->get_parent()) {
			control->get_parent()->remove_child(control);
		}
		memdelete(control);
	}
}

void RNComponentView::update_props(const Props::Shared &, const Props::Shared &p_new) {
	const std::shared_ptr<const ViewProps> previous = props;
	props = std::static_pointer_cast<const ViewProps>(p_new);
	apply_view_props(previous.get(), *props);
}

// Native Animated changes props between commits. They layer over the props
// this view applied last, as the next commit would.
void RNComponentView::synchronously_update_props(const ComponentDescriptor &p_descriptor, const PropsParserContext &p_context, const folly::dynamic &p_props) {
	const Props::Shared old_props = props;
	update_props(old_props, p_descriptor.cloneProps(p_context, old_props, RawProps(p_props)));
	// The bounds that Fabric laid out around this view don't follow the animation.
	if (transformed && parent) {
		parent->raise_draw_reach(INFINITY);
	}
}

void RNComponentView::apply_view_props(const ViewProps *p_previous, const ViewProps &p_props) {
	control->set_modulate(::Color(1, 1, 1, p_props.opacity));
	apply_overflow(p_props.getClipsContentToBounds());
	const bool branch_enabled = p_props.pointerEvents != PointerEventsMode::None;
	// Godot then skips a box-none view when it picks a control, so the press
	// reaches its children or whatever is behind it.
	control->set_mouse_filter(branch_enabled && p_props.pointerEvents != PointerEventsMode::BoxNone ? Control::MOUSE_FILTER_PASS : Control::MOUSE_FILTER_IGNORE);
	control->set_mouse_behavior_recursive(branch_enabled ? Control::MOUSE_BEHAVIOR_INHERITED : Control::MOUSE_BEHAVIOR_DISABLED);
	if (!p_previous || p_previous->testId != p_props.testId) {
		Control *native = Object::cast_to<Control>(get_native_node());
		(native ? native : control)->set_meta("react_native_test_id", rn_string(p_props.testId));
	}
	Control *focus = get_focus_control();
	if (focus && (!p_previous || p_previous->accessibilityLabel != p_props.accessibilityLabel || p_previous->accessibilityHint != p_props.accessibilityHint || p_previous->accessibilityLiveRegion != p_props.accessibilityLiveRegion)) {
		focus->set_accessibility_name(rn_string(p_props.accessibilityLabel));
		focus->set_accessibility_description(rn_string(p_props.accessibilityHint));
		focus->set_accessibility_live(live_mode(p_props.accessibilityLiveRegion));
	}
	const std::optional<Control::CursorShape> cursor = p_props.cursor == Cursor::Auto ? std::nullopt : cursor_shape(p_props.cursor);
	if (p_props.cursor != Cursor::Auto && !cursor && !reported_cursor) {
		reported_cursor = true;
		WARN_PRINT(vformat("E_UNSUPPORTED_STYLE: React tag %d uses a cursor with no Godot shape; the arrow is shown.", tag));
	}
	const int cursor_value = p_props.cursor == Cursor::Auto ? AUTO_CURSOR : int(cursor.value_or(Control::CURSOR_ARROW));
	if (const int *applied = react_cursors().getptr(control_id); !applied || *applied != cursor_value) {
		react_cursors()[control_id] = cursor_value;
		rn_refresh_cursors(control);
	}
	apply_transform();
}

void RNComponentView::apply_transform() {
	if (!props) {
		return;
	}
	const Transform transform = props->resolveTransform(layout_metrics);
	const Transform2D matrix(transform.matrix[0], transform.matrix[1], transform.matrix[4], transform.matrix[5], transform.matrix[12], transform.matrix[13]);
	const bool was_transformed = std::exchange(transformed, matrix != Transform2D());
	if (!transformed && !was_transformed) {
		return;
	}
	if (!was_transformed) {
		_set_culled(false);
		cull_children(EVERYWHERE);
	}
	control->set_offset_transform_enabled(transformed);
	control->set_offset_transform_visual_only(false);
	// Upstream resolves transforms around the view's center, where iOS and Android anchor layers.
	control->set_offset_transform_pivot_ratio(Vector2(0.5, 0.5));
	control->set_offset_transform_pivot(Vector2());
	control->set_offset_transform_position(matrix.get_origin());
	control->set_offset_transform_rotation(matrix.get_rotation());
	control->set_offset_transform_scale(matrix.get_scale());
	if (parent) {
		parent->raise_draw_reach(_reach_in_parent());
	}
	if (const bool rotates = !Math::is_zero_approx(matrix.get_rotation()); rotates != rotated) {
		rotated = rotates;
		if (control->is_inside_tree()) {
			control->propagate_notification(RN_NOTIFICATION_ROTATION_CHANGED);
		}
	}
	if (!Math::is_zero_approx(matrix.get_skew()) && !reported_skew) {
		reported_skew = true;
		WARN_PRINT(vformat("E_UNSUPPORTED_TRANSFORM: React tag %d uses skew, which Godot controls do not support; only translation, rotation and scale apply.", tag));
	}
}

void RNComponentView::set_theme(std::shared_ptr<const RNThemeMetrics> p_theme) {
	theme = std::move(p_theme);
	if (props) {
		theme_changed();
	}
}

void RNComponentView::update_state(const State::Shared &p_state) {
	state = p_state;
}

// Yoga frames are already mirrored for right-to-left layouts, and Godot would
// mirror an RTL control's position again, so component controls stay
// left-to-right. Views that hold direction-sensitive Godot controls, such as
// text editors, pass the direction to them.
void RNComponentView::update_layout(const LayoutMetrics &p_metrics) {
	layout_metrics = p_metrics;
	if (const bool visible = p_metrics.displayType != DisplayType::None; visible != control->is_visible()) {
		control->set_visible(visible);
		forget_culling();
	}
	if (control->get_layout_direction() != Control::LAYOUT_DIRECTION_LTR) {
		control->set_layout_direction(Control::LAYOUT_DIRECTION_LTR);
	}
	const Rect2 frame(p_metrics.frame.origin.x, p_metrics.frame.origin.y, p_metrics.frame.size.width, p_metrics.frame.size.height);
	if (has_native_minimum()) {
		rn_set_exact_rect(control, frame);
	} else {
		control->set_position(frame.position);
		control->set_size(frame.size);
	}
	apply_transform();
}

void RNComponentView::update_event_emitter(const EventEmitter::Shared &p_emitter) {
	event_emitter = p_emitter;
}

// Fabric numbers an insert as if the transaction's earlier removes happened,
// which react_children reflects. Controls the scene authored beside React's
// keep their places, because the child moves next to its React sibling.
void RNComponentView::insert_child(RNComponentView *p_child, int p_index) {
	Control *container = get_child_container();
	Control *child = p_child->get_control();
	p_child->detaching = false;
	p_child->parent = this;
	raise_draw_reach(p_child->_reach_in_parent());
	const size_t index = MIN(size_t(MAX(p_index, 0)), react_children.size());
	react_children.insert(react_children.begin() + index, p_child);
	Control *anchor = index + 1 < react_children.size() ? react_children[index + 1]->get_control() : nullptr;
	if (child->get_parent() != container) {
		if (child->get_parent()) {
			child->get_parent()->remove_child(child);
		}
		container->add_child(child);
		p_child->forget_culling();
	}
	if (anchor && anchor->get_parent() == container) {
		container->move_child(child, anchor->get_index() - (child->get_index() < anchor->get_index() ? 1 : 0));
	} else if (child->get_index() != container->get_child_count() - 1) {
		container->move_child(child, container->get_child_count() - 1);
	}
	rn_inherit_clip(child);
	rn_refresh_cursors(child);
}

// Fabric moves a view as Remove then Insert. Detaching right away would drop
// Godot focus and state, so the control stays until the transaction ends.
void RNComponentView::remove_child(RNComponentView *p_child) {
	std::erase(react_children, p_child);
	p_child->parent = nullptr;
	if (p_child->get_control()->get_parent() == get_child_container()) {
		p_child->detaching = true;
	}
}

void RNComponentView::finish_removal() {
	if (detaching) {
		detaching = false;
		if (control->get_parent()) {
			control->get_parent()->remove_child(control);
		}
	}
}

void RNComponentView::_set_culled(bool p_culled) {
	if (culled != p_culled) {
		culled = p_culled;
		RenderingServer::get_singleton()->canvas_item_set_visible(control->get_canvas_item(), !culled && control->is_visible());
		control->propagate_notification(culled ? RN_NOTIFICATION_CULLED : RN_NOTIFICATION_SHOWN);
		if (!culled) {
			// That told the views below that they show, so the next pass has to cull them again.
			forget_children_culling();
		}
	}
}

real_t RNComponentView::_reach_in_parent() const {
	const Vector2 scale = transformed ? control->get_offset_transform_scale().abs() : Vector2(1, 1);
	return draw_reach * MAX(1, MAX(scale.x, scale.y));
}

void RNComponentView::raise_draw_reach(real_t p_reach) {
	real_t reach = p_reach;
	for (RNComponentView *view = this; view && view->draw_reach < reach; view = view->parent) {
		view->draw_reach = reach;
		if (reach == INFINITY) {
			view->_set_culled(false);
		}
		reach = view->_reach_in_parent();
	}
}

void RNComponentView::cull_children(const Rect2 &p_area) {
	const Rect2 area = area_of_children(p_area);
	culls_children = false;
	for (RNComponentView *child : react_children) {
		const Rect &frame = child->layout_metrics.frame;
		const Point2 origin(frame.origin.x, frame.origin.y);
		const bool placed = !child->transformed;
		if (placed && child->draw_reach < INFINITY) {
			const EdgeInsets &overflow = child->layout_metrics.overflowInset;
			const Rect2 drawn = Rect2(origin, Size2(frame.size.width, frame.size.height)).grow_individual(-overflow.left, -overflow.top, -overflow.right, -overflow.bottom);
			child->_set_culled(!area.intersects(drawn.grow(child->draw_reach)));
		}
		if (!child->culled) {
			child->cull_children(placed ? Rect2(area.position - origin, area.size) : EVERYWHERE);
		}
		culls_children = culls_children || child->culled || child->culls_children;
	}
}

void RNComponentView::forget_culling() {
	_set_culled(false);
	forget_children_culling();
}

void RNComponentView::forget_children_culling() {
	if (std::exchange(culls_children, false)) {
		for (RNComponentView *child : react_children) {
			child->forget_culling();
		}
	}
}

const std::string &RNComponentView::get_native_id() const {
	static const std::string none;
	return props ? props->nativeId : none;
}

RNTouchTarget RNComponentView::touch_target_at(const Point2 &) const {
	return { tag, std::dynamic_pointer_cast<const TouchEventEmitter>(event_emitter) };
}
