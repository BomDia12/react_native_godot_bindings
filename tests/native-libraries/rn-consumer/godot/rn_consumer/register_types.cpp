#include "register_types.h"

#include "rn_provider/rn_provider_node.h"

#include "core/object/class_db.h"
#include "core/string/print_string.h"

#include <react/renderer/components/RNProviderSpec/Props.h>

class RNConsumerNode : public RNProviderNode {
	GDCLASS(RNConsumerNode, RNProviderNode);

protected:
	static void _bind_methods() {}
};

void initialize_rn_consumer_module(ModuleInitializationLevel p_level) {
	print_line(vformat("rn_consumer initialized at level %d", static_cast<int>(p_level)));
	if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
		return;
	}
	ClassDB::register_class<RNConsumerNode>();
	RNConsumerNode *node = memnew(RNConsumerNode);
	print_line(vformat("rn_consumer made an RNConsumerNode that is an RNProviderNode: %s, and provides %d", node->is_class("RNProviderNode") ? "yes" : "no", static_cast<int>(node->get("value"))));
	Timer *timer = node->make_timer();
	print_line(vformat("rn_consumer made a %s through rn_provider", timer->get_class()));
	memdelete(timer);
	memdelete(node);
	print_line(vformat("rn_consumer read the default size %d from rn_provider's spec", facebook::react::RNProviderBadgeProps().size));
}

void uninitialize_rn_consumer_module(ModuleInitializationLevel p_level) {
	print_line(vformat("rn_consumer uninitialized at level %d", static_cast<int>(p_level)));
}
