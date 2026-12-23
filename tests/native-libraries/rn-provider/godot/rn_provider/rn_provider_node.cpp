#include "rn_provider_node.h"

#include "core/object/class_db.h"

void RNProviderNode::_bind_methods() {
	ClassDB::bind_method(D_METHOD("provided_value"), &RNProviderNode::provided_value);
	ADD_PROPERTY(PropertyInfo(Variant::INT, "value"), "", "provided_value");
	ADD_SIGNAL(MethodInfo("value_changed"));
}

int RNProviderNode::provided_value() const {
	return 42;
}

Timer *RNProviderNode::make_timer() const {
	return memnew(Timer);
}
