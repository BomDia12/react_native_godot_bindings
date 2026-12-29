#pragma once

#include "../rn_godot.h"

#include <functional>
#include <utility>
#include <vector>

// Messages that Godot posts before the components they are for have started to
// listen, in order.
class RNHeldMessages {
	struct Message {
		String name;
		Variant payload;
	};
	// A game may post every frame while its bundle can't load.
	static constexpr size_t MAX_MESSAGES = 1024;

	std::vector<Message> messages;
	bool holding = true;

public:
	bool is_holding() const { return holding; }
	void hold() { holding = true; }
	void add(const String &p_name, const Variant &p_payload) {
		if (messages.size() == MAX_MESSAGES) {
			WARN_PRINT(vformat("The message '%s' was dropped because %d others already wait for React Native to start.", p_name, int64_t(MAX_MESSAGES)));
			return;
		}
		messages.push_back({ p_name, p_payload });
	}
	void release(const std::function<void(const String &, const Variant &)> &p_send) {
		holding = false;
		for (const Message &message : std::exchange(messages, {})) {
			p_send(message.name, message.payload);
		}
	}
	void clear() { messages.clear(); }
};
