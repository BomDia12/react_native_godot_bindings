#include "../components/rn_progress_component_views.h"
#include "../components/rn_scroll_component_view.h"
#include "../components/rn_slider_component_view.h"
#include "../components/rn_small_component_views.h"
#include "../components/rn_view_component_view.h"
#include "../host/rn_main_thread_queue.h"
#include "../mounting/rn_component_view_registry.h"
#include "support/rn_upstream_test_macros.h"

#include "scene/gui/color_rect.h"
#include "scene/main/scene_tree.h"
#include "scene/main/window.h"
#include "scene/resources/image_texture.h"
#include "scene/resources/material.h"
#include "scene/resources/shader.h"
#include "scene/resources/style_box_flat.h"

#include <hermes/hermes.h>
#include <react/renderer/components/scrollview/ScrollViewComponentDescriptor.h>
#include <react/renderer/components/scrollview/ScrollViewProps.h>
#include <react/renderer/core/EventBeat.h>
#include <react/renderer/core/EventDispatcher.h>
#include <react/renderer/graphics/Color.h>
#include <react/renderer/runtimescheduler/RuntimeScheduler.h>

#include <atomic>
#include <thread>

namespace TestRNComponentViews {

using namespace facebook::react;

ShadowView view(Tag p_tag, const Rect &p_frame, SharedColor p_background = {}) {
	auto props = std::make_shared<ViewProps>();
	props->backgroundColor = p_background;
	ShadowView result;
	result.componentName = "View";
	result.tag = p_tag;
	result.props = props;
	result.layoutMetrics.frame = p_frame;
	return result;
}

// Counts the warnings whose text contains a word while it lives.
struct WarningCounter {
	ErrorHandlerList handler;
	String word;
	int count = 0;

	explicit WarningCounter(const String &p_word) :
			word(p_word) {
		handler.userdata = this;
		handler.errfunc = [](void *p_self, const char *, const char *, int, const char *p_error, const char *, bool, ErrorHandlerType p_type) {
			WarningCounter *self = static_cast<WarningCounter *>(p_self);
			self->count += p_type == ERR_HANDLER_WARNING && String::utf8(p_error).contains(self->word) ? 1 : 0;
		};
		add_error_handler(&handler);
	}
	~WarningCounter() { remove_error_handler(&handler); }
};

::Vector<Tag> react_order(Control *p_container) {
	::Vector<Tag> tags;
	for (int i = 0; i < p_container->get_child_count(); ++i) {
		if (p_container->get_child(i)->has_meta("_react_native_tag")) {
			tags.push_back(int(p_container->get_child(i)->get_meta("_react_native_tag")));
		}
	}
	return tags;
}

TEST_CASE("[ReactNativeBindings][ComponentViews][SceneTree] mutations keep identity, React order and authored children") {
	Control *container = memnew(Control);
	SceneTree::get_singleton()->get_root()->add_child(container);
	Control *authored = memnew(Control);
	container->add_child(authored);
	auto factories = std::make_shared<RNComponentViewFactories>();
	factories->add("View", [](const ShadowView &p_view) { return std::make_unique<RNViewComponentView>(p_view.tag); });
	RNRootComponentView root(1, container);
	RNComponentViewRegistry registry(factories);
	registry.register_root(1, &root);

	const ShadowView first = view(2, { .origin = { .x = 4, .y = 6 }, .size = { .width = 40, .height = 20 } });
	const ShadowView second = view(3, { .origin = { .x = 0, .y = 30 }, .size = { .width = 10, .height = 10 } });
	registry.apply({
			ShadowViewMutation::CreateMutation(first),
			ShadowViewMutation::CreateMutation(second),
			ShadowViewMutation::InsertMutation(1, first, 0),
			ShadowViewMutation::InsertMutation(1, second, 1),
	});
	Control *first_control = registry.find(2)->get_control();
	CHECK(container->get_child(0) == authored);
	CHECK(react_order(container) == ::Vector<Tag>({ 2, 3 }));
	CHECK(first_control->get_position() == Point2(4, 6));
	CHECK(first_control->get_size() == Size2(40, 20));

	registry.apply({
			ShadowViewMutation::RemoveMutation(1, first, 0),
			ShadowViewMutation::InsertMutation(1, first, 1),
	});
	CHECK(react_order(container) == ::Vector<Tag>({ 3, 2 }));
	CHECK(registry.find(2)->get_control() == first_control);

	const ShadowView recolored = view(2, first.layoutMetrics.frame, colorFromComponents({ .red = 1, .green = 0, .blue = 0, .alpha = 1 }));
	registry.apply({ ShadowViewMutation::UpdateMutation(first, recolored, 1) });
	const Ref<RNStyleBox> style = first_control->get_theme_stylebox("panel");
	REQUIRE(style.is_valid());
	CHECK(style->get_paint().background.is_equal_approx(::Color(1, 0, 0, 1)));

	const ShadowView nested = view(4, { .origin = { .x = 1, .y = 1 }, .size = { .width = 2, .height = 2 } });
	registry.apply({ ShadowViewMutation::CreateMutation(nested), ShadowViewMutation::InsertMutation(2, nested, 0) });
	CHECK(registry.find(4)->get_control()->get_parent() == first_control);

	registry.apply({
			ShadowViewMutation::RemoveMutation(1, second, 0),
			ShadowViewMutation::DeleteMutation(second),
	});
	CHECK(registry.find(3) == nullptr);
	CHECK(react_order(container) == ::Vector<Tag>({ 2 }));
	CHECK(container->get_child(0) == authored);

	registry.clear();
	memdelete(container);
}

LayoutMetrics frame_metrics(const Rect2 &p_frame) {
	LayoutMetrics metrics;
	metrics.frame = { .origin = { .x = p_frame.position.x, .y = p_frame.position.y }, .size = { .width = p_frame.size.width, .height = p_frame.size.height } };
	return metrics;
}

TEST_CASE("[ReactNativeBindings][ComponentViews][SceneTree] stock-based controls take React's frame below their own minimum") {
	Control *container = memnew(Control);
	SceneTree::get_singleton()->get_root()->add_child(container);
	RNProgressBarComponentView progress(2);
	RNSwitchComponentView toggle(3);
	for (RNComponentView *view : { static_cast<RNComponentView *>(&progress), static_cast<RNComponentView *>(&toggle) }) {
		Control *control = view->get_control();
		view->update_layout(frame_metrics(Rect2(3, 5, 4, 4)));
		container->add_child(control);
		REQUIRE(control->get_minimum_size().y > 4);
		MessageQueue::get_singleton()->flush();
		CHECK(control->get_position() == Point2(3, 5));
		CHECK(control->get_size() == Size2(4, 4));

		view->update_layout(frame_metrics(Rect2(0, 0, 120, 30)));
		CHECK(control->get_size() == Size2(120, 30));
		view->update_layout(frame_metrics(Rect2(1, 2, 2, 3)));
		CHECK(control->get_position() == Point2(1, 2));
		CHECK(control->get_size() == Size2(2, 3));
		container->remove_child(control);
	}
	memdelete(container);
}

TEST_CASE("[ReactNativeBindings][ComponentViews][SceneTree] a control laid out twice out of the tree enters it at the second, larger frame") {
	Control *container = memnew(Control);
	SceneTree::get_singleton()->get_root()->add_child(container);
	RNProgressBarComponentView progress(2);
	RNSwitchComponentView toggle(3);
	for (RNComponentView *view : { static_cast<RNComponentView *>(&progress), static_cast<RNComponentView *>(&toggle) }) {
		Control *control = view->get_control();
		view->update_layout(frame_metrics(Rect2(3, 5, 4, 4)));
		view->update_layout(frame_metrics(Rect2(1, 2, 120, 30)));
		container->add_child(control);
		MessageQueue::get_singleton()->flush();
		CHECK(control->get_position() == Point2(1, 2));
		CHECK(control->get_size() == Size2(120, 30));
		container->remove_child(control);
	}
	memdelete(container);
}

TEST_CASE("[ReactNativeBindings][ComponentViews][SceneTree] a slider follows its host's size at once, below its own minimum") {
	RNSliderHost *host = memnew(RNSliderHost);
	host->set_vertical(true);
	SceneTree::get_singleton()->get_root()->add_child(host);
	host->set_size(Size2(40, 200));
	MessageQueue::get_singleton()->flush();
	REQUIRE(host->get_slider()->get_minimum_size().x > 10);

	host->set_size(Size2(10, 10));
	CHECK(host->get_slider()->get_size() == Size2(10, 10));
	host->set_size(Size2(30, 150));
	CHECK(host->get_slider()->get_size() == Size2(30, 150));
	memdelete(host);
}

TEST_CASE("[ReactNativeBindings][ComponentViews][SceneTree] unknown components mount a fallback and report once") {
	Control *container = memnew(Control);
	auto factories = std::make_shared<RNComponentViewFactories>();
	factories->set_fallback([](const ShadowView &p_view) { return std::make_unique<RNViewComponentView>(p_view.tag); });
	CHECK_FALSE(factories->has("Mystery"));
	RNRootComponentView root(1, container);
	RNComponentViewRegistry registry(factories);
	registry.register_root(1, &root);
	ShadowView mystery = view(5, { .size = { .width = 3, .height = 3 } });
	mystery.componentName = "Mystery";
	ERR_PRINT_OFF;
	registry.apply({ ShadowViewMutation::CreateMutation(mystery), ShadowViewMutation::InsertMutation(1, mystery, 0) });
	ERR_PRINT_ON;
	REQUIRE(registry.find(5) != nullptr);
	CHECK(registry.find(5)->get_control()->get_parent() == container);
	registry.clear();
	memdelete(container);
}

struct Surface {
	Control *container = memnew(Control);
	std::shared_ptr<RNComponentViewFactories> factories = std::make_shared<RNComponentViewFactories>();
	std::unique_ptr<RNRootComponentView> root;
	std::unique_ptr<RNComponentViewRegistry> registry;

	Surface() {
		SceneTree::get_singleton()->get_root()->add_child(container);
		factories->add("View", [](const ShadowView &p_view) { return std::make_unique<RNViewComponentView>(p_view.tag); });
		factories->add("ScrollView", [](const ShadowView &p_view) { return std::make_unique<RNScrollComponentView>(p_view.tag); });
		root = std::make_unique<RNRootComponentView>(1, container);
		registry = std::make_unique<RNComponentViewRegistry>(factories);
		registry->register_root(1, root.get());
	}
	~Surface() {
		registry.reset();
		root.reset();
		memdelete(container);
	}
};

ShadowView with_props(ShadowView p_view, const std::function<void(ViewProps &)> &p_change) {
	auto props = std::make_shared<ViewProps>(static_cast<const ViewProps &>(*p_view.props));
	p_change(*props);
	p_view.props = props;
	return p_view;
}

TEST_CASE("[ReactNativeBindings][ComponentViews][SceneTree] a move inside one transaction keeps the focused control") {
	Surface surface;
	const ShadowView first = with_props(view(2, { .size = { .width = 10, .height = 10 } }), [](ViewProps &p_props) { p_props.focusable = true; });
	const ShadowView second = view(3, { .size = { .width = 10, .height = 10 } });
	surface.registry->apply({
			ShadowViewMutation::CreateMutation(first),
			ShadowViewMutation::CreateMutation(second),
			ShadowViewMutation::InsertMutation(1, first, 0),
			ShadowViewMutation::InsertMutation(1, second, 1),
	});
	Control *focused = surface.registry->find(2)->get_control();
	focused->grab_focus();
	REQUIRE(focused->has_focus());
	surface.registry->apply({
			ShadowViewMutation::RemoveMutation(1, first, 0),
			ShadowViewMutation::InsertMutation(1, first, 1),
	});
	CHECK(react_order(surface.container) == ::Vector<Tag>({ 3, 2 }));
	CHECK(focused->has_focus());
}

TEST_CASE("[ReactNativeBindings][ComponentViews][SceneTree] a child moved out of a parent deleted in the same transaction survives") {
	Surface surface;
	const ShadowView parent = view(2, { .size = { .width = 20, .height = 20 } });
	const ShadowView child = view(3, { .size = { .width = 5, .height = 5 } });
	surface.registry->apply({
			ShadowViewMutation::CreateMutation(parent),
			ShadowViewMutation::CreateMutation(child),
			ShadowViewMutation::InsertMutation(1, parent, 0),
			ShadowViewMutation::InsertMutation(2, child, 0),
	});
	Control *child_control = surface.registry->find(3)->get_control();
	surface.registry->apply({
			ShadowViewMutation::RemoveMutation(2, child, 0),
			ShadowViewMutation::RemoveMutation(1, parent, 0),
			ShadowViewMutation::DeleteMutation(parent),
			ShadowViewMutation::InsertMutation(1, child, 0),
	});
	REQUIRE(surface.registry->find(3) != nullptr);
	CHECK(ObjectDB::get_instance(child_control->get_instance_id()) == child_control);
	CHECK(child_control->get_parent() == surface.container);
}

TEST_CASE("[ReactNativeBindings][ComponentViews][SceneTree] transforms use the offset transform and report skew once") {
	Surface surface;
	const ShadowView moved = with_props(view(2, { .origin = { .x = 4, .y = 6 }, .size = { .width = 10, .height = 10 } }), [](ViewProps &p_props) {
		p_props.transform = Transform::Translate(10, 20, 0) * Transform::Scale(2, 3, 1);
	});
	surface.registry->apply({ ShadowViewMutation::CreateMutation(moved), ShadowViewMutation::InsertMutation(1, moved, 0) });
	Control *control = surface.registry->find(2)->get_control();
	CHECK(control->get_position() == Point2(4, 6));
	CHECK(control->is_offset_transform_enabled());
	CHECK(control->get_offset_transform_scale().is_equal_approx(Vector2(2, 3)));
	// Upstream transforms are relative to the view's center.
	CHECK(control->get_offset_transform().xform(Vector2(5, 5)).is_equal_approx(Vector2(15, 25)));

	const ShadowView skewed = with_props(moved, [](ViewProps &p_props) { p_props.transform = Transform::Skew(0.5, 0); });
	const ShadowView skewed_more = with_props(moved, [](ViewProps &p_props) { p_props.transform = Transform::Skew(0.8, 0); });
	WarningCounter skew_warnings("skew");
	ERR_PRINT_OFF;
	surface.registry->apply({ ShadowViewMutation::UpdateMutation(moved, skewed, 0) });
	surface.registry->apply({ ShadowViewMutation::UpdateMutation(skewed, skewed_more, 0) });
	ERR_PRINT_ON;
	CHECK(skew_warnings.count == 1);

	const ShadowView plain = with_props(moved, [](ViewProps &p_props) { p_props.transform = Transform::Identity(); });
	surface.registry->apply({ ShadowViewMutation::UpdateMutation(skewed_more, plain, 0) });
	CHECK_FALSE(control->is_offset_transform_enabled());
	CHECK(control->get_position() == Point2(4, 6));
}

TEST_CASE("[ReactNativeBindings][ComponentViews][SceneTree] input controls resolve to the view that owns them") {
	Surface surface;
	const ShadowView scroll = view(2, { .size = { .width = 50, .height = 50 } });
	ShadowView scroll_view = scroll;
	scroll_view.componentName = "ScrollView";
	scroll_view.props = std::make_shared<ScrollViewProps>();
	const ShadowView item = view(3, { .size = { .width = 10, .height = 10 } });
	surface.registry->apply({
			ShadowViewMutation::CreateMutation(scroll_view),
			ShadowViewMutation::CreateMutation(item),
			ShadowViewMutation::InsertMutation(1, scroll_view, 0),
			ShadowViewMutation::InsertMutation(2, item, 0),
	});
	auto *scroll_component = static_cast<RNScrollComponentView *>(surface.registry->find(2));
	CHECK(surface.registry->find_for_control(scroll_component->get_scroll_control()->get_v_scroll_bar()) == scroll_component);
	CHECK(surface.registry->find_for_control(surface.registry->find(3)->get_control()) == surface.registry->find(3));
	Control *authored = memnew(Control);
	surface.registry->find(3)->get_control()->add_child(authored);
	CHECK(surface.registry->find_for_control(authored) == nullptr);
}

TEST_CASE("[ReactNativeBindings][ComponentViews][SceneTree] pointerEvents none disables the whole Godot subtree") {
	Surface surface;
	const ShadowView parent = with_props(view(2, { .size = { .width = 20, .height = 20 } }), [](ViewProps &p_props) { p_props.pointerEvents = PointerEventsMode::None; });
	const ShadowView child = view(3, { .size = { .width = 5, .height = 5 } });
	surface.registry->apply({
			ShadowViewMutation::CreateMutation(parent),
			ShadowViewMutation::CreateMutation(child),
			ShadowViewMutation::InsertMutation(1, parent, 0),
			ShadowViewMutation::InsertMutation(2, child, 0),
	});
	Control *child_control = surface.registry->find(3)->get_control();
	CHECK(child_control->get_mouse_filter_with_override() == Control::MOUSE_FILTER_IGNORE);
	const ShadowView enabled = with_props(parent, [](ViewProps &p_props) { p_props.pointerEvents = PointerEventsMode::Auto; });
	surface.registry->apply({ ShadowViewMutation::UpdateMutation(parent, enabled, 0) });
	CHECK(child_control->get_mouse_filter_with_override() == Control::MOUSE_FILTER_PASS);
}

TEST_CASE("[ReactNativeBindings][ComponentViews][SceneTree] overflow clips children in the view unless its borders would be cut") {
	Surface surface;
	const ShadowView parent = view(2, { .size = { .width = 40, .height = 40 } });
	const ShadowView child = view(3, { .size = { .width = 10, .height = 10 } });
	surface.registry->apply({ ShadowViewMutation::CreateMutation(parent), ShadowViewMutation::CreateMutation(child), ShadowViewMutation::InsertMutation(1, parent, 0), ShadowViewMutation::InsertMutation(2, child, 0) });
	auto *component = static_cast<RNViewComponentView *>(surface.registry->find(2));
	Control *control = component->get_control();
	Control *child_control = surface.registry->find(3)->get_control();
	CHECK(child_control->get_parent() == control);

	const ShadowView rounded = with_props(parent, [](ViewProps &p_props) {
		p_props.yogaStyle.setOverflow(facebook::yoga::Overflow::Hidden);
		p_props.borderRadii.all = ValueUnit(12, UnitType::Point);
	});
	surface.registry->apply({ ShadowViewMutation::UpdateMutation(parent, rounded, 0) });
	CHECK_FALSE(component->get_clip_host());
	CHECK(child_control->get_parent() == control);
	CHECK(control->get_material().is_valid());
	CHECK(child_control->get_use_parent_material());

	const ShadowView square = with_props(rounded, [](ViewProps &p_props) { p_props.borderRadii.all = ValueUnit(0, UnitType::Point); });
	surface.registry->apply({ ShadowViewMutation::UpdateMutation(rounded, square, 0) });
	CHECK(control->is_clipping_contents());
	CHECK(control->get_material().is_null());
	CHECK_FALSE(child_control->get_use_parent_material());

	const ShadowView bordered = with_props(rounded, [](ViewProps &p_props) { p_props.yogaStyle.setBorder(facebook::yoga::Edge::All, facebook::yoga::StyleLength::points(2)); });
	surface.registry->apply({ ShadowViewMutation::UpdateMutation(square, bordered, 0) });
	REQUIRE(component->get_clip_host());
	CHECK(child_control->get_parent() == component->get_clip_host());
	CHECK(component->get_clip_host()->get_material().is_valid());
	CHECK_FALSE(control->is_clipping_contents());
	CHECK(control->get_material().is_null());
	CHECK(child_control->get_use_parent_material());

	surface.registry->apply({ ShadowViewMutation::UpdateMutation(bordered, parent, 0) });
	CHECK_FALSE(component->get_clip_host());
	CHECK(child_control->get_parent() == control);
	CHECK_FALSE(control->is_clipping_contents());
	CHECK_FALSE(child_control->get_use_parent_material());
}

TEST_CASE("[ReactNativeBindings][ComponentViews][SceneTree] a view inside a rounded clip that becomes rounded clips with its own material") {
	Surface surface;
	const ShadowView outer = with_props(view(2, { .size = { .width = 40, .height = 40 } }), [](ViewProps &p_props) {
		p_props.yogaStyle.setOverflow(facebook::yoga::Overflow::Hidden);
		p_props.borderRadii.all = ValueUnit(12, UnitType::Point);
	});
	const ShadowView inner = view(3, { .size = { .width = 30, .height = 30 } });
	surface.registry->apply({ ShadowViewMutation::CreateMutation(outer), ShadowViewMutation::CreateMutation(inner), ShadowViewMutation::InsertMutation(1, outer, 0), ShadowViewMutation::InsertMutation(2, inner, 0) });
	Control *inner_control = surface.registry->find(3)->get_control();
	CHECK(inner_control->get_use_parent_material());

	const ShadowView rounded_inner = with_props(inner, [](ViewProps &p_props) {
		p_props.yogaStyle.setOverflow(facebook::yoga::Overflow::Hidden);
		p_props.borderRadii.all = ValueUnit(6, UnitType::Point);
	});
	surface.registry->apply({ ShadowViewMutation::UpdateMutation(inner, rounded_inner, 0) });
	CHECK(inner_control->get_material().is_valid());
	CHECK_FALSE(inner_control->get_use_parent_material());

	surface.registry->apply({ ShadowViewMutation::UpdateMutation(rounded_inner, inner, 0) });
	CHECK(inner_control->get_material().is_null());
	CHECK(inner_control->get_use_parent_material());
}

TEST_CASE("[ReactNativeBindings][ComponentViews][SceneTree] rounded clips leave the material choice of a game node with its own material alone") {
	Surface surface;
	const ShadowView outer = with_props(view(2, { .size = { .width = 40, .height = 40 } }), [](ViewProps &p_props) {
		p_props.yogaStyle.setOverflow(facebook::yoga::Overflow::Hidden);
		p_props.borderRadii.all = ValueUnit(12, UnitType::Point);
	});
	const ShadowView inner = view(3, { .size = { .width = 30, .height = 30 } });
	surface.registry->apply({ ShadowViewMutation::CreateMutation(outer), ShadowViewMutation::CreateMutation(inner), ShadowViewMutation::InsertMutation(1, outer, 0), ShadowViewMutation::InsertMutation(2, inner, 0) });
	ColorRect *game_node = memnew(ColorRect);
	game_node->set_material(memnew(ShaderMaterial));
	game_node->set_use_parent_material(true);
	surface.registry->find(3)->get_control()->add_child(game_node);

	const ShadowView square_outer = with_props(outer, [](ViewProps &p_props) { p_props.borderRadii.all = ValueUnit(0, UnitType::Point); });
	surface.registry->apply({ ShadowViewMutation::UpdateMutation(outer, square_outer, 0) });
	surface.registry->apply({ ShadowViewMutation::UpdateMutation(square_outer, outer, 0) });
	CHECK(game_node->get_use_parent_material());
}

TEST_CASE("[ReactNativeBindings][ComponentViews][SceneTree] a view's own rounded clip leaves its whole box hittable") {
	Surface surface;
	const ShadowView parent = with_props(view(2, { .size = { .width = 40, .height = 40 } }), [](ViewProps &p_props) {
		p_props.yogaStyle.setOverflow(facebook::yoga::Overflow::Hidden);
		p_props.borderRadii.all = ValueUnit(20, UnitType::Point);
	});
	const ShadowView child = view(3, { .size = { .width = 40, .height = 40 } });
	surface.registry->apply({ ShadowViewMutation::CreateMutation(parent), ShadowViewMutation::CreateMutation(child), ShadowViewMutation::InsertMutation(1, parent, 0), ShadowViewMutation::InsertMutation(2, child, 0) });
	Control *control = surface.registry->find(2)->get_control();
	Control *child_control = surface.registry->find(3)->get_control();
	const Point2 corner = control->get_global_transform().xform(Point2(1, 1));
	const Point2 center = control->get_global_transform().xform(Point2(20, 20));
	CHECK(rn_clip_contains(rn_clip_stack(control->get_parent()), corner));
	CHECK_FALSE(rn_clip_contains(rn_clip_stack(child_control->get_parent()), corner));
	CHECK(rn_clip_contains(rn_clip_stack(child_control->get_parent()), center));
}

TEST_CASE("[ReactNativeBindings][ComponentViews][SceneTree] effect hosts render children in their viewport and bridge focus") {
	Surface surface;
	const ShadowView parent = with_props(view(2, { .size = { .width = 40, .height = 40 } }, colorFromComponents({ .red = 1, .green = 0, .blue = 0, .alpha = 1 })), [](ViewProps &p_props) {
		p_props.filter = { FilterFunction{ .type = FilterType::Grayscale, .parameters = Float(1) } };
	});
	const ShadowView child = with_props(view(3, { .size = { .width = 10, .height = 10 } }), [](ViewProps &p_props) { p_props.focusable = true; });
	surface.registry->apply({ ShadowViewMutation::CreateMutation(parent), ShadowViewMutation::CreateMutation(child), ShadowViewMutation::InsertMutation(1, parent, 0), ShadowViewMutation::InsertMutation(2, child, 0) });
	auto *component = static_cast<RNViewComponentView *>(surface.registry->find(2));
	RNEffectHost *host = component->get_effect_host();
	REQUIRE(host);
	Control *child_control = surface.registry->find(3)->get_control();
	CHECK(child_control->get_parent() == host->get_painter());
	CHECK(child_control->get_viewport() == host->get_effect_viewport());
	CHECK(Object::cast_to<RNViewControl>(component->get_control())->get_style()->get_paint().background.a == 0);
	CHECK(host->get_painter()->get_style()->get_paint().background.is_equal_approx(::Color(1, 0, 0)));

	child_control->set_focus_next(NodePath("authored"));
	host->grab_focus();
	CHECK(host->get_effect_viewport()->gui_get_focus_owner() == child_control);
	CHECK_FALSE(host->has_focus());

	// A control added while focus is inside becomes the way out on the next Tab,
	// even when focus reached it without passing through the host.
	const ShadowView added = with_props(view(4, { .size = { .width = 10, .height = 10 } }), [](ViewProps &p_props) { p_props.focusable = true; });
	const ShadowView outside = with_props(view(5, { .size = { .width = 10, .height = 10 } }), [](ViewProps &p_props) { p_props.focusable = true; });
	surface.registry->apply({ ShadowViewMutation::CreateMutation(added), ShadowViewMutation::CreateMutation(outside), ShadowViewMutation::InsertMutation(2, added, 1), ShadowViewMutation::InsertMutation(1, outside, 1) });
	Control *added_control = surface.registry->find(4)->get_control();
	Ref<InputEventAction> tab;
	tab.instantiate();
	tab->set_action("ui_focus_next");
	tab->set_pressed(true);
	added_control->grab_focus();
	SceneTree::get_singleton()->get_root()->push_input(tab);
	CHECK(surface.registry->find(5)->get_control()->has_focus());
	CHECK(child_control->get_focus_next() == NodePath("authored"));
	surface.registry->find(5)->get_control()->release_focus();

	surface.registry->apply({ ShadowViewMutation::UpdateMutation(parent, with_props(parent, [](ViewProps &p_props) { p_props.filter = {}; }), 0) });
	CHECK_FALSE(component->get_effect_host());
	CHECK(child_control->get_parent() == component->get_control());
	// Tearing the host down gives back the focus path it replaced.
	CHECK(child_control->get_focus_next() == NodePath("authored"));
}

class KeyCounter : public Node {
public:
	int keys = 0;
	KeyCounter() { set_process_input(true); }
	void input(const Ref<InputEvent> &p_event) override {
		keys += Object::cast_to<InputEventKey>(*p_event) ? 1 : 0;
	}
};

TEST_CASE("[ReactNativeBindings][ComponentViews][SceneTree] an effect host forwards a key to its viewport once while focus is outside it") {
	RNEffectHost *host = memnew(RNEffectHost);
	SceneTree::get_singleton()->get_root()->add_child(host);
	KeyCounter *counter = memnew(KeyCounter);
	host->get_effect_viewport()->add_child(counter);
	const auto press = [] {
		Ref<InputEventKey> key;
		key.instantiate();
		key->set_keycode(Key::A);
		key->set_pressed(true);
		SceneTree::get_singleton()->get_root()->push_input(key);
	};

	press();
	CHECK(counter->keys == 1);
	host->get_effect_viewport()->set_disable_input(true);
	press();
	CHECK(counter->keys == 1);
	memdelete(host);
}

TEST_CASE("[ReactNativeBindings][ComponentViews][SceneTree] Tab leaves an effect host nested in another") {
	Surface surface;
	const auto filtered = [](const ShadowView &p_view) {
		return with_props(p_view, [](ViewProps &p_props) { p_props.filter = { FilterFunction{ .type = FilterType::Grayscale, .parameters = Float(1) } }; });
	};
	const auto focusable = [](const ShadowView &p_view) {
		return with_props(p_view, [](ViewProps &p_props) { p_props.focusable = true; });
	};
	const ShadowView outer = filtered(view(2, { .size = { .width = 40, .height = 40 } }));
	const ShadowView inner = filtered(view(3, { .size = { .width = 20, .height = 20 } }));
	const ShadowView inside = focusable(view(4, { .size = { .width = 10, .height = 10 } }));
	const ShadowView before = focusable(view(5, { .size = { .width = 10, .height = 10 } }));
	const ShadowView after = focusable(view(6, { .size = { .width = 10, .height = 10 } }));
	surface.registry->apply({
			ShadowViewMutation::CreateMutation(outer),
			ShadowViewMutation::CreateMutation(inner),
			ShadowViewMutation::CreateMutation(inside),
			ShadowViewMutation::CreateMutation(before),
			ShadowViewMutation::CreateMutation(after),
			ShadowViewMutation::InsertMutation(1, before, 0),
			ShadowViewMutation::InsertMutation(1, outer, 1),
			ShadowViewMutation::InsertMutation(1, after, 2),
			ShadowViewMutation::InsertMutation(2, inner, 0),
			ShadowViewMutation::InsertMutation(3, inside, 0),
	});
	REQUIRE(static_cast<RNViewComponentView *>(surface.registry->find(3))->get_effect_host());
	Control *inside_control = surface.registry->find(4)->get_control();
	const auto press = [](const StringName &p_action) {
		Ref<InputEventAction> event;
		event.instantiate();
		event->set_action(p_action);
		event->set_pressed(true);
		SceneTree::get_singleton()->get_root()->push_input(event);
	};

	inside_control->grab_focus();
	press("ui_focus_next");
	CHECK(surface.registry->find(6)->get_control()->has_focus());

	inside_control->grab_focus();
	press("ui_focus_prev");
	CHECK(surface.registry->find(5)->get_control()->has_focus());
	surface.registry->find(5)->get_control()->release_focus();
}

TEST_CASE("[ReactNativeBindings][ComponentViews][SceneTree] cursors inherit from the nearest React ancestor") {
	Surface surface;
	const ShadowView parent = with_props(view(2, { .size = { .width = 40, .height = 40 } }), [](ViewProps &p_props) { p_props.cursor = Cursor::Pointer; });
	const ShadowView child = view(3, { .size = { .width = 10, .height = 10 } });
	surface.registry->apply({ ShadowViewMutation::CreateMutation(parent), ShadowViewMutation::CreateMutation(child), ShadowViewMutation::InsertMutation(1, parent, 0), ShadowViewMutation::InsertMutation(2, child, 0) });
	Control *child_control = surface.registry->find(3)->get_control();
	CHECK(surface.registry->find(2)->get_control()->get_default_cursor_shape() == Control::CURSOR_POINTING_HAND);
	CHECK(child_control->get_default_cursor_shape() == Control::CURSOR_POINTING_HAND);

	surface.registry->apply({ ShadowViewMutation::UpdateMutation(parent, with_props(parent, [](ViewProps &p_props) { p_props.cursor = Cursor::NSResize; }), 0) });
	CHECK(child_control->get_default_cursor_shape() == Control::CURSOR_VSIZE);
	surface.registry->apply({ ShadowViewMutation::UpdateMutation(child, with_props(child, [](ViewProps &p_props) { p_props.cursor = Cursor::Text; }), 0) });
	CHECK(child_control->get_default_cursor_shape() == Control::CURSOR_IBEAM);
}

TEST_CASE("[ReactNativeBindings][ComponentViews][SceneTree] a malformed command is reported and the main-thread queue keeps running") {
	RNScrollComponentView scroll(2);
	RNMainThreadQueue queue;
	const auto malformed = [&scroll] { scroll.handle_command("scrollTo", folly::dynamic::array(nullptr, 0, true)); };
	bool ran = false;
	ERR_PRINT_OFF;
	queue.post(malformed);
	queue.post([&ran] { ran = true; });
	queue.drain();
	CHECK(ran);
	std::atomic<bool> finished = false;
	std::atomic<bool> succeeded = true;
	std::thread worker([&] {
		succeeded = queue.run_sync(malformed);
		finished = true;
	});
	while (!finished) {
		queue.drain();
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
	}
	worker.join();
	CHECK_FALSE(succeeded);
	CHECK_FALSE(queue.run_sync(malformed));
	ERR_PRINT_ON;
}

struct InducedEventBeat : EventBeat {
	using EventBeat::EventBeat;
	using EventBeat::induce;
};

// A real event dispatcher whose event beat hands over each state update, as
// the UIManager would receive it, and drops events before they reach React.
struct DispatchedStateUpdates {
	std::unique_ptr<facebook::jsi::Runtime> runtime = facebook::hermes::makeHermesRuntime();
	RuntimeScheduler scheduler{ [this](std::function<void(facebook::jsi::Runtime &)> &&p_work) { p_work(*runtime); } };
	std::shared_ptr<EventBeat::OwnerBox> owner = std::make_shared<EventBeat::OwnerBox>();
	InducedEventBeat *beat = nullptr;
	std::shared_ptr<EventDispatcher> dispatcher;
	std::shared_ptr<const EventListener> drop_events = std::make_shared<const EventListener>([](const RawEvent &) { return true; });
	std::vector<StateUpdate> updates;

	DispatchedStateUpdates() {
		EventQueueProcessor processor([](facebook::jsi::Runtime &, EventTarget *, const std::string &, ReactEventPriority, const EventPayload &, HighResTimeStamp) {}, [](facebook::jsi::Runtime &) {}, [this](const StateUpdate &p_update) { updates.push_back(p_update); }, {});
		auto event_beat = std::make_unique<InducedEventBeat>(owner, scheduler);
		beat = event_beat.get();
		dispatcher = std::make_shared<EventDispatcher>(processor, std::move(event_beat), [](const StateUpdate &) {}, std::weak_ptr<EventLogger>());
		owner->owner = dispatcher;
		dispatcher->addListener(drop_events);
	}
	void flush() const { beat->induce(); }
};

TEST_CASE("[ReactNativeBindings][ComponentViews][SceneTree] a scroll keeps the content size of a commit that is not mounted yet") {
	DispatchedStateUpdates dispatched;
	ScrollViewComponentDescriptor descriptor({ dispatched.dispatcher, std::make_shared<const ContextContainer>(), nullptr });
	auto family = descriptor.createFamily({ 2, 1, nullptr });
	RNScrollComponentView scroll(2);
	scroll.update_props(nullptr, std::make_shared<ScrollViewProps>());
	LayoutMetrics metrics;
	metrics.frame.size = { .width = 300, .height = 300 };
	scroll.update_layout(metrics);
	scroll.update_event_emitter(std::make_shared<ScrollViewEventEmitter>(nullptr, dispatched.dispatcher));
	const ScrollViewState mounted({ 0, 0 }, { { 0, 0 }, { 300, 2520 } }, 0);
	scroll.update_state(std::make_shared<const ConcreteState<ScrollViewState>>(std::make_shared<const ScrollViewState>(mounted), family));
	SceneTree::get_singleton()->get_root()->add_child(scroll.get_control());

	scroll.get_scroll_control()->set_v_scroll(2220);
	dispatched.flush();
	REQUIRE(dispatched.updates.size() == 1);

	ScrollViewState committed({ 0, 0 }, { { 0, 0 }, { 300, 2820 } }, 12);
	committed.disableViewCulling = true;
	const auto applied = std::static_pointer_cast<const ScrollViewState>(dispatched.updates[0].callback(std::make_shared<const ScrollViewState>(committed)));
	REQUIRE(applied);
	CHECK((applied->contentOffset == Point{ 0, 2220 }));
	CHECK((applied->getContentSize() == Size{ 300, 2820 }));
	CHECK(applied->scrollAwayPaddingTop == 12);
	CHECK(applied->disableViewCulling);
	CHECK(dispatched.updates[0].callback(applied) == nullptr);
}

TEST_CASE("[ReactNativeBindings][ComponentViews][SceneTree] removing and deleting a long list examines no pending removals") {
	Surface surface;
	const ShadowView list = view(2, { .size = { .width = 100, .height = 100 } });
	ShadowViewMutationList mount = { ShadowViewMutation::CreateMutation(list), ShadowViewMutation::InsertMutation(1, list, 0) };
	std::vector<ShadowView> rows;
	for (int i = 0; i < 2000; ++i) {
		rows.push_back(view(10 + i, { .origin = { .x = 0, .y = Float(i) }, .size = { .width = 10, .height = 1 } }));
		mount.push_back(ShadowViewMutation::CreateMutation(rows.back()));
		mount.push_back(ShadowViewMutation::InsertMutation(2, rows.back(), i));
	}
	surface.registry->apply(mount);
	Control *list_control = surface.registry->find(2)->get_control();
	CHECK(react_order(list_control).size() == 2000);
	CHECK(int(list_control->get_child(1999)->get_meta("_react_native_tag")) == 2009);

	ShadowViewMutationList unmount;
	for (int i = 1999; i >= 0; --i) {
		unmount.push_back(ShadowViewMutation::RemoveMutation(2, rows[i], i));
	}
	for (const ShadowView &row : rows) {
		unmount.push_back(ShadowViewMutation::DeleteMutation(row));
	}
	surface.registry->apply(unmount);
	CHECK(list_control->get_child_count() == 0);
	CHECK(surface.registry->get_removal_checks() == 0);
}

TEST_CASE("[ReactNativeBindings][ComponentViews][SceneTree] inserts in the middle keep React order beside authored children") {
	Surface surface;
	Control *authored = memnew(Control);
	surface.container->add_child(authored);
	const ShadowView a = view(2, {});
	const ShadowView b = view(3, {});
	const ShadowView c = view(4, {});
	const ShadowView d = view(5, {});
	surface.registry->apply({
			ShadowViewMutation::CreateMutation(a),
			ShadowViewMutation::CreateMutation(b),
			ShadowViewMutation::CreateMutation(c),
			ShadowViewMutation::InsertMutation(1, a, 0),
			ShadowViewMutation::InsertMutation(1, c, 1),
			ShadowViewMutation::InsertMutation(1, b, 1),
	});
	CHECK(react_order(surface.container) == ::Vector<Tag>({ 2, 3, 4 }));
	surface.registry->apply({
			ShadowViewMutation::CreateMutation(d),
			ShadowViewMutation::RemoveMutation(1, c, 2),
			ShadowViewMutation::InsertMutation(1, d, 0),
			ShadowViewMutation::InsertMutation(1, c, 1),
	});
	CHECK(react_order(surface.container) == ::Vector<Tag>({ 5, 4, 2, 3 }));
	CHECK(surface.container->get_child(0) == authored);
}

TEST_CASE("[ReactNativeBindings][ComponentViews][SceneTree] opacity-only updates leave the other prop groups as they are") {
	RNViewComponentView view(2);
	SceneTree::get_singleton()->get_root()->add_child(view.get_control());
	auto props = std::make_shared<ViewProps>();
	props->accessibilityLabel = "Health";
	props->tooltip = "Party health";
	view.update_props(nullptr, props);
	Control *control = view.get_control();
	control->set_accessibility_name("sentinel");
	control->set_tooltip_text("sentinel");
	control->set_meta("react_native_test_id", "sentinel");
	RNViewControl *view_control = Object::cast_to<RNViewControl>(control);
	REQUIRE(view_control);
	RNAccessibility sentinel;
	sentinel.role_description = "sentinel";
	view_control->set_accessibility(sentinel);
	std::shared_ptr<const ViewProps> previous = props;
	for (int i = 1; i <= 100; ++i) {
		auto next = std::make_shared<ViewProps>(*previous);
		next->opacity = i / 100.0f;
		view.update_props(previous, next);
		previous = next;
	}
	CHECK(control->get_accessibility_name() == "sentinel");
	CHECK(control->get_tooltip_text() == "sentinel");
	CHECK(String(control->get_meta("react_native_test_id")) == "sentinel");
	CHECK(view_control->get_accessibility().role_description == "sentinel");
	CHECK(control->get_modulate().a == doctest::Approx(1.0));
	auto relabeled = std::make_shared<ViewProps>(*previous);
	relabeled->accessibilityLabel = "Mana";
	relabeled->opacity = 0.5f;
	view.update_props(previous, relabeled);
	CHECK(control->get_accessibility_name() == "Mana");
	CHECK(control->get_modulate().a == doctest::Approx(0.5));
}

TEST_CASE("[ReactNativeBindings][ComponentViews][SceneTree] removing a StyleBox or drag preview prop takes the resource off the view") {
	Ref<StyleBoxFlat> skin;
	skin.instantiate();
	skin->set_path("res://rn_test_removed_skin.tres", true);
	Ref<ImageTexture> preview = ImageTexture::create_from_image(Image::create_empty(4, 4, false, Image::FORMAT_RGBA8));
	preview->set_path("res://rn_test_removed_preview.tres", true);
	Ref<Shader> shader;
	shader.instantiate();
	shader->set_code("shader_type canvas_item;");
	Ref<ShaderMaterial> material;
	material.instantiate();
	material->set_shader(shader);
	material->set_path("res://rn_test_removed_material.tres", true);
	const auto effect_hosts = [](Control *p_control) {
		int count = 0;
		for (int i = 0; i < p_control->get_child_count(true); ++i) {
			count += Object::cast_to<RNEffectHost>(p_control->get_child(i, true)) ? 1 : 0;
		}
		return count;
	};
	RNViewComponentView view(2);
	SceneTree::get_singleton()->get_root()->add_child(view.get_control());
	RNViewControl *control = Object::cast_to<RNViewControl>(view.get_control());
	REQUIRE(control);
	auto styled = std::make_shared<ViewProps>();
	styled->godotStyleBox = "res://rn_test_removed_skin.tres";
	styled->godotDragPreview = folly::dynamic::object("uri", "res://rn_test_removed_preview.tres");
	view.update_props(nullptr, styled);
	LayoutMetrics layout;
	layout.frame.size = { 40, 20 };
	view.update_layout(layout);
	CHECK(control->get_skin() == skin);
	CHECK(control->get_drag_preview() == preview);
	auto plain = std::make_shared<ViewProps>(*styled);
	plain->godotStyleBox = "";
	plain->godotDragPreview = nullptr;
	view.update_props(styled, plain);
	CHECK(control->get_skin().is_null());
	CHECK(control->get_drag_preview().is_null());
	auto shaded = std::make_shared<ViewProps>(*plain);
	shaded->godotMaterial = "res://rn_test_removed_material.tres";
	view.update_props(plain, shaded);
	CHECK(effect_hosts(control) == 1);
	view.update_props(shaded, plain);
	CHECK(effect_hosts(control) == 0);
}

} // namespace TestRNComponentViews

void rn_force_link_component_view_tests() {}
