#include "rn_provider_node.h"

int RNProviderNode::provided_value() const {
	return 42;
}

Timer *RNProviderNode::make_timer() const {
	return memnew(Timer);
}
