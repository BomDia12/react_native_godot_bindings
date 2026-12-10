#pragma once

#include "scene/main/node.h"

class RNProviderNode : public Node {
	GDCLASS(RNProviderNode, Node);

protected:
	static void _bind_methods() {}

public:
	int provided_value() const;
};
