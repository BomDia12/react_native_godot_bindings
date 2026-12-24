#pragma once
#include "react_native_bindings/rn_godot.h"

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/timer.hpp>

class RNProviderNode : public Node {
	GDCLASS(RNProviderNode, Node);

protected:
	static void _bind_methods();

public:
	int provided_value() const;
	godot::Timer *make_timer() const;
};
