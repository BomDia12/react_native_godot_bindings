#include "rn_presentation_control.h"

#include "../godot_compat.h"
#include "../root_view/react_native_root_view.h"
#include "rn_accessibility.h"
#include "rn_effect_host.h"

#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/style_box_flat.hpp>

#include <map>

namespace {
ReactNativeRootView *owning_root(Node *p_node) {
	for (Node *node = p_node; node; node = node->get_parent()) {
		if (auto *root = Object::cast_to<ReactNativeRootView>(node)) {
			return root;
		}
	}
	return nullptr;
}
Control *presentation_container(const RNModalControl *p_modal) {
	ReactNativeRootView *root = owning_root(p_modal->get_parent());
	Control *container = root;
	for (Node *node = p_modal->get_parent(); node && node != root; node = node->get_parent()) {
		if (Object::cast_to<Window>(node)) {
			break;
		}
		if (auto *control = Object::cast_to<Control>(node)) {
			container = control;
		}
	}
	return container;
}
std::shared_ptr<RNModalDomain> modal_domain(Control *p_container) {
	static std::map<uint64_t, std::weak_ptr<RNModalDomain>> domains;
	for (auto it = domains.begin(); it != domains.end();) {
		if (it->second.expired()) {
			it = domains.erase(it);
		} else {
			++it;
		}
	}
	std::weak_ptr<RNModalDomain> &known = domains[p_container->get_instance_id()];
	auto domain = known.lock();
	if (!domain) {
		domain = std::make_shared<RNModalDomain>();
		domain->container = p_container->get_instance_id();
		known = domain;
	}
	return domain;
}
// Only the last modal opened can hold focus, whether Tab, a gamepad or the game moves it.
void contain_focus(const RNModalDomain &p_domain) {
	auto *container = Object::cast_to<Control>(ObjectDB::get_instance(p_domain.container));
	if (!container) {
		return;
	}
	container->set_focus_behavior_recursive(p_domain.stack.is_empty() ? Control::FOCUS_BEHAVIOR_INHERITED : Control::FOCUS_BEHAVIOR_DISABLED);
	for (int i = 0; i < p_domain.stack.size(); ++i) {
		if (auto *modal = Object::cast_to<RNModalControl>(ObjectDB::get_instance(p_domain.stack[i]))) {
			modal->get_overlay()->set_focus_behavior_recursive(i == p_domain.stack.size() - 1 ? Control::FOCUS_BEHAVIOR_ENABLED : Control::FOCUS_BEHAVIOR_DISABLED);
		}
	}
}
} //namespace
Vector<ObjectID> RNModalControl::open_modals;
RNModalControl::RNModalControl() {
	set_mouse_filter(MOUSE_FILTER_IGNORE);
	overlay = memnew(RNModalOverlay);
	overlay->modal = this;
	overlay_id = overlay->get_instance_id();
	overlay->set_as_top_level(true);
	// A top-level control's parent rectangle is its viewport's, so the overlay follows the window.
	overlay->set_anchors_and_offsets_preset(PRESET_FULL_RECT);
	overlay->connect("resized", callable_mp(this, &RNModalControl::_overlay_resized));
	overlay->set_mouse_filter(MOUSE_FILTER_STOP);
	overlay->set_clip_contents(true);
	// Holds focus until something inside does, but Tab and the D-pad never move back to it.
	overlay->set_focus_mode(FOCUS_CLICK);
	overlay->hide();
	overlay->set_process_input(true);
	add_child(overlay);
}
RNModalControl::~RNModalControl() {
	_remove_presentation();
	if (ObjectDB::get_instance(overlay_id) && overlay->get_parent() != this) {
		memdelete(overlay);
	}
}
bool RNModalControl::is_top() const {
	return domain && !domain->stack.is_empty() && domain->stack[domain->stack.size() - 1] == ObjectID(get_instance_id());
}
void RNModalControl::_remove_presentation() {
	if (!presented || !domain) {
		return;
	}
	const bool overlay_alive = ObjectDB::get_instance(overlay_id) != nullptr;
	const bool top = is_top();
	// The overlay has left the tree already when its root did, but the focus
	// still goes back to another root's modal.
	Viewport *viewport = Object::cast_to<Viewport>(ObjectDB::get_instance(viewport_id));
	if (viewport && !viewport->is_inside_tree()) {
		viewport = nullptr;
	}
	Control *focus_owner = viewport ? RNEffectHost::focus_owner(viewport) : nullptr;
	const bool owns_focus = overlay_alive && (!focus_owner || focus_owner == overlay || overlay->is_ancestor_of(focus_owner));
	domain->stack.erase(ObjectID(get_instance_id()));
	open_modals.erase(ObjectID(get_instance_id()));
	presented = false;
	if (overlay_alive) {
		overlay->hide();
	}
	contain_focus(*domain);
	if (top && owns_focus) {
		Control *target = nullptr;
		if (!domain->stack.is_empty()) {
			auto *modal = Object::cast_to<RNModalControl>(ObjectDB::get_instance(domain->stack[domain->stack.size() - 1]));
			if (modal) {
				target = Object::cast_to<Control>(ObjectDB::get_instance(modal->last_focus));
				if (!target || !modal->overlay->is_ancestor_of(target)) {
					target = modal->overlay;
				}
			}
		} else {
			target = Object::cast_to<Control>(ObjectDB::get_instance(domain->saved_focus));
			auto *container = Object::cast_to<Control>(ObjectDB::get_instance(domain->container));
			if (!container || !target || (container != target && !container->is_ancestor_of(target) && !in_open_modal(target))) {
				target = nullptr;
			}
		}
		if (target && target->is_inside_tree() && target->is_visible_in_tree() && target->get_focus_mode() != FOCUS_NONE && viewport && !RNEffectHost::focus_owner(viewport)) {
			target->grab_focus();
		}
	}
}
void RNModalControl::request_presentation(bool p_visible, const Color &p_backdrop) {
	requested_visible = p_visible;
	requested_backdrop = p_backdrop;
	if (is_inside_tree()) {
		_apply_request();
	}
}
void RNModalControl::_overlay_resized() {
	if (presented && callbacks.geometry_changed) {
		callbacks.geometry_changed();
	}
}
// A native sub-window reports an empty visible rect until it is shown, so its
// own size is the area a modal covers.
Size2 RNModalControl::get_presentation_size() const {
	const Viewport *viewport = presentation_container(this)->get_viewport();
	const Window *native_window = Object::cast_to<Window>(viewport);
	if (native_window && native_window != get_tree()->get_root()) {
		return native_window->get_size();
	}
	return viewport->get_visible_rect().size;
}
void RNModalControl::_apply_request() {
	if (is_inside_tree()) {
		present(requested_visible, requested_backdrop);
	}
}
void RNModalOverlay::_notification(int p_what) {
	if (p_what == NOTIFICATION_ACCESSIBILITY_UPDATE) {
		const RID element = get_accessibility_element();
		ERR_FAIL_COND(!element.is_valid());
		AccessibilityServer::get_singleton()->update_set_role(element, AccessibilityServer::ROLE_DIALOG);
		AccessibilityServer::get_singleton()->update_set_flag(element, AccessibilityServer::FLAG_MODAL, true);
	}
}

// Presenting reparents the overlay, which the parent forbids while it is
// still adding this modal.
void RNModalControl::_notification(int p_what) {
	if (p_what == NOTIFICATION_ACCESSIBILITY_UPDATE) {
		rn_hide_inside_grouped_view(this);
	}
	if (p_what == NOTIFICATION_ENTER_TREE && requested_visible) {
		callable_mp(this, &RNModalControl::_apply_request).call_deferred();
	}
}
void RNModalControl::present(bool p_visible, const Color &p_backdrop) {
	const bool showing = p_visible && !presented;
	if (!p_visible) {
		const bool dismissing = presented;
		_remove_presentation();
		if (dismissing && callbacks.dismiss) {
			callbacks.dismiss();
		}
		return;
	}
	Control *container = presentation_container(this);
	if (overlay->get_parent() != container) {
		overlay->reparent(container, false);
	}
	viewport_id = container->get_viewport()->get_instance_id();
	Ref<StyleBoxFlat> backdrop;
	backdrop.instantiate();
	backdrop->set_bg_color(p_backdrop);
	overlay->add_theme_stylebox_override("panel", backdrop);
	if (showing) {
		domain = modal_domain(container);
		Control *focus_owner = RNEffectHost::focus_owner(container->get_viewport());
		const bool owns_focus = !focus_owner || focus_owner == container || container->is_ancestor_of(focus_owner) || in_open_modal(focus_owner);
		if (domain->stack.is_empty()) {
			domain->saved_focus = owns_focus && focus_owner ? focus_owner->get_instance_id() : ObjectID();
		} else {
			auto *previous = Object::cast_to<RNModalControl>(ObjectDB::get_instance(domain->stack[domain->stack.size() - 1]));
			if (previous && focus_owner && (previous->overlay == focus_owner || previous->overlay->is_ancestor_of(focus_owner))) {
				previous->last_focus = focus_owner->get_instance_id();
			}
		}
		domain->stack.push_back(ObjectID(get_instance_id()));
		open_modals.push_back(ObjectID(get_instance_id()));
		presented = true;
		container->move_child(overlay, container->get_child_count() - 1);
		overlay->show();
		contain_focus(*domain);
		if (owns_focus && overlay->is_visible_in_tree()) {
			overlay->grab_focus();
		}
		if (callbacks.show) {
			callbacks.show();
		}
	} else {
		overlay->show();
	}
	if (callbacks.geometry_changed) {
		callbacks.geometry_changed();
	}
}
void RNModalControl::request_close() {
	if (is_top() && callbacks.request_close) {
		callbacks.request_close();
	}
}
bool RNModalControl::in_open_modal(Control *p_control) {
	for (const ObjectID &id : open_modals) {
		auto *modal = Object::cast_to<RNModalControl>(ObjectDB::get_instance(id));
		if (modal && (modal->overlay == p_control || modal->overlay->is_ancestor_of(p_control))) {
			return true;
		}
	}
	return false;
}
RNModalControl *RNModalControl::last_shown(const Viewport *p_viewport) {
	for (int i = open_modals.size() - 1; i >= 0; --i) {
		auto *modal = Object::cast_to<RNModalControl>(ObjectDB::get_instance(open_modals[i]));
		if (modal && modal->overlay->is_visible_in_tree() && (!p_viewport || modal->overlay->get_viewport() == p_viewport)) {
			return modal;
		}
	}
	return nullptr;
}
// A modal reads input before the root does, so it closes before BackHandler
// hears of the press, as on Android.
void RNModalOverlay::_input(const Ref<InputEvent> &p_event) {
	if (is_visible_in_tree()) {
		modal->take_back_press(p_event);
	}
}
void RNModalControl::take_back_press(const Ref<InputEvent> &p_event) {
	ReactNativeRootView *root = owning_root(this);
	if (!root || !is_top() || !root->is_back_press(p_event)) {
		return;
	}
	// With focus outside, the press belongs to a control of the game above the
	// modal, or to the modal of another root.
	Viewport *viewport = overlay->get_viewport();
	Control *focus_owner = RNEffectHost::focus_owner(viewport);
	const bool takes_press = focus_owner ? focus_owner == overlay || overlay->is_ancestor_of(focus_owner) : last_shown(viewport) == this;
	if (!takes_press) {
		return;
	}
	root->take_back_press(viewport);
	request_close();
}
RNWindowContent::RNWindowContent() {
	set_mouse_filter(MOUSE_FILTER_PASS);
	set_process_input(true);
}
// The window's input bypasses the root's viewport, so the root sees it here.
void RNWindowContent::_input(const Ref<InputEvent> &p_event) {
	if (ReactNativeRootView *root = owning_root(this)) {
		root->_begin_input(p_event, get_viewport()->get_instance_id());
	}
}
RNWindowControl::RNWindowControl() {
	set_mouse_filter(MOUSE_FILTER_IGNORE);
	window = memnew(Window);
	window->hide();
	window->set_title("React Native");
	window->set_transient(true);
	add_child(window);
	content = memnew(RNWindowContent);
	window->add_child(content);
	window->connect("close_requested", callable_mp(this, &RNWindowControl::_close_requested));
	window->connect("size_changed", callable_mp(this, &RNWindowControl::_resized));
}
Size2 RNWindowControl::resolve_size(const Size2 &p_declared) const {
	return declared_size == p_declared ? Size2(window->get_size()) : p_declared;
}
void RNWindowControl::present(const String &p_title, const Size2 &p_size, const Size2 &p_declared_size, bool p_visible) {
	window->set_title(p_title);
	publishing = true;
	window->set_size(p_size);
	declared_size = p_declared_size;
	content->set_size(p_size);
	publishing = false;
	const bool changed = window->is_visible() != p_visible;
	window->set_visible(p_visible);
	if (changed && p_visible && callbacks.show) {
		callbacks.show();
	} else if (changed && !p_visible && callbacks.dismiss) {
		callbacks.dismiss();
	}
	if (callbacks.geometry_changed) {
		callbacks.geometry_changed();
	}
}
void RNWindowControl::_notification(int p_what) {
	if (p_what == NOTIFICATION_ACCESSIBILITY_UPDATE) {
		rn_hide_inside_grouped_view(this);
	}
}
void RNWindowControl::_close_requested() {
	if (callbacks.request_close) {
		callbacks.request_close();
	}
}
void RNWindowControl::_resized() {
	if (publishing) {
		return;
	}
	content->set_size(window->get_size());
	if (callbacks.resized) {
		callbacks.resized(window->get_size());
	}
}
