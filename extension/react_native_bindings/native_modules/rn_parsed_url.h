#pragma once
#include "../rn_godot.h"

struct RNParsedURL {
	String scheme;
	String host;
	int port = 0;
	String path;
	static bool parse(const String &p_url, RNParsedURL &r_url);
	static bool resolve(const String &p_base, const String &p_reference, String &r_url);
	String origin() const;
};
