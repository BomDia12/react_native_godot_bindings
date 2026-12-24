#pragma once

#include "core/string/ustring.h"
#include "core/variant/variant.h"

// A value's place in what is checked or converted, as a chain of stack frames
// that becomes text only when something fails.
class RNPath {
	const RNPath *parent = nullptr;
	const String *name = nullptr;
	int64_t index = -1;

public:
	explicit RNPath(const String &p_root) :
			name(&p_root) {}
	RNPath(const RNPath &p_parent, const String &p_field) :
			parent(&p_parent), name(&p_field) {}
	RNPath(const RNPath &p_parent, int64_t p_index) :
			parent(&p_parent), index(p_index) {}

	String text() const {
		if (!parent) {
			return *name;
		}
		const String base = parent->text();
		if (index >= 0) {
			return vformat("%s[%d]", base, index);
		}
		return base.is_empty() ? *name : base + "." + *name;
	}
};
