#pragma once

#include "../rn_godot.h"
#include "rn_framed_component_view.h"

#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/node.hpp>

#include <functional>

// Shows one instance of a PackedScene loaded on a resource-loader thread.
// Controls fill the host; other nodes, such as Node2D or Node3D scenes, are
// shown through a SubViewport that the host's size stretches.
class RNGodotSceneHost : public Control {
	GDCLASS(RNGodotSceneHost, Control);

	String source;
	String loading;
	// GDScript receives the instance and can free or reparent it, so the host
	// finds it, and the node it added, again before touching them.
	ObjectID instance;
	ObjectID shown;
	std::function<void(Node *)> loaded;
	std::function<void(const String &)> failed;

	void _poll();
	void _show(Node *p_instance);
	void _clear();
	void _cancel_load();

protected:
	static void _bind_methods() {}
	void _notification(int p_what);

public:
	RNGodotSceneHost();
	void set_callbacks(std::function<void(Node *p_instance)> p_loaded, std::function<void(const String &p_message)> p_failed);
	void set_source(const String &p_source);
	Node *get_instance() const { return Object::cast_to<Node>(ObjectDB::get_instance(instance)); }
};

class RNGodotSceneComponentView : public RNFramedComponentView {
	RNGodotSceneHost *host;
	facebook::react::EventEmitter::Shared emitter;

	void _loaded(Node *p_instance);
	void _failed(const String &p_message);

public:
	explicit RNGodotSceneComponentView(facebook::react::Tag p_tag);
	~RNGodotSceneComponentView() override;
	void update_props(const facebook::react::Props::Shared &p_old, const facebook::react::Props::Shared &p_new) override;
	void update_event_emitter(const facebook::react::EventEmitter::Shared &p_emitter) override;
	Node *get_native_node() const override { return host->get_instance(); }
};
