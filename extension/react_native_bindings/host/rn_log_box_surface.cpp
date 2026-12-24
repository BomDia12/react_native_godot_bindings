#include "rn_log_box_surface.h"

#include "../godot_compat.h"
#include "../root_view/react_native_root_view.h"
#include "rn_main_thread_queue.h"

#include <godot_cpp/classes/canvas_layer.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/window.hpp>

RNLogBoxSurface::RNLogBoxSurface(std::shared_ptr<RNMainThreadQueue> p_main_thread) :
		main_thread(std::move(p_main_thread)) {
}

void RNLogBoxSurface::createContentView(std::string p_application_key) {
	application_key = std::move(p_application_key);
	ready = true;
}

void RNLogBoxSurface::destroyContentView() {
	ready = false;
	hide();
}

void RNLogBoxSurface::show() {
	showing = true;
	main_thread->post([this, key = application_key] { _open(key); });
}

void RNLogBoxSurface::hide() {
	showing = false;
	main_thread->post([this] { close(); });
}

void RNLogBoxSurface::_open(const std::string &p_application_key) {
	SceneTree *tree = SceneTree::get_singleton();
	if (ObjectDB::get_instance(layer) || !tree || !tree->get_root()) {
		return;
	}
	CanvasLayer *canvas = memnew(CanvasLayer);
	canvas->set_layer(RenderingServer::CANVAS_LAYER_MAX);
	// LogBox stays usable, and keeps JavaScript running, while the game is paused.
	canvas->set_process_mode(Node::PROCESS_MODE_ALWAYS);
	ReactNativeRootView *root = memnew(ReactNativeRootView);
	root->set_application_key(String::utf8(p_application_key.c_str()));
	root->set_anchors_and_offsets_preset(Control::PRESET_FULL_RECT);
	canvas->add_child(root);
	tree->get_root()->add_child(canvas, false, Node::INTERNAL_MODE_BACK);
	layer = canvas->get_instance_id();
}

void RNLogBoxSurface::close() {
	if (Node *canvas = Object::cast_to<Node>(ObjectDB::get_instance(layer))) {
		canvas->get_parent()->remove_child(canvas);
		memdelete(canvas);
	}
	layer = ObjectID();
}
