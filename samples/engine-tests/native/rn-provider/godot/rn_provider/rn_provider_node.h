#pragma once

#include "scene/main/node.h"
#include "scene/main/timer.h"

class RNProviderNode : public Node {
	GDCLASS(RNProviderNode, Node);

protected:
	static void _bind_methods() {}

public:
	int provided_value() const;
	Timer *make_timer() const;
};
