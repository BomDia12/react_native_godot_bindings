#pragma once

#include "core/error/error_list.h"
#include "core/object/class_db.h"
#include "core/object/object.h"
#include "core/string/ustring.h"
#include "core/variant/variant.h"

class ReactNativeFileSingleton : public Object {
	GDCLASS(ReactNativeFileSingleton, Object);

	static ReactNativeFileSingleton *singleton;

	String configured_path;
	PackedByteArray cached_content;
	uint64_t last_modified_time = 0;
	bool file_exists = false;

	Error _reload_content(bool p_force_emit);
	void _forget_file(bool p_force_emit);
	void _emit_change();

protected:
	static void _bind_methods();

public:
	ReactNativeFileSingleton();
	~ReactNativeFileSingleton() override;

	static ReactNativeFileSingleton *get_singleton();

	void set_monitored_file(const String &p_path);
	String get_monitored_file() const;

	PackedByteArray get_file_content() const;
	bool has_file() const;

	void force_refresh();
};
