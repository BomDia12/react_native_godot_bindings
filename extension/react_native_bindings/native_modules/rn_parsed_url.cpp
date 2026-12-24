#include "rn_parsed_url.h"

#include <algorithm>
#include <cctype>

namespace {
bool is_scheme(const String &p_scheme) {
	for (int i = 0; i < p_scheme.length(); ++i) {
		const char32_t character = p_scheme[i];
		if (!(character < 128 && std::isalnum(int(character))) && character != '+' && character != '-' && character != '.') {
			return false;
		}
	}
	return true;
}
// Splits a URL as String::parse_url() does, which the extension API doesn't expose.
bool split_url(String p_url, RNParsedURL &r_url) {
	int position = p_url.find("://");
	if (position != -1 && is_scheme(p_url.substr(0, position))) {
		r_url.scheme = p_url.substr(0, position + 3).to_lower();
		p_url = p_url.substr(position + 3);
	}
	position = p_url.find("#");
	if (position != -1) {
		p_url = p_url.substr(0, position);
	}
	position = p_url.find("/");
	if (position != -1) {
		r_url.path = p_url.substr(position);
		p_url = p_url.substr(0, position);
	}
	position = p_url.find("@");
	if (position != -1) {
		p_url = p_url.substr(position + 1);
	}
	if (p_url.begins_with("[")) {
		position = p_url.rfind("]");
		if (position == -1) {
			return false;
		}
		r_url.host = p_url.substr(1, position - 1);
		p_url = p_url.substr(position + 1);
	} else {
		if (p_url.get_slice_count(":") > 2) {
			return false;
		}
		position = p_url.rfind(":");
		r_url.host = position == -1 ? p_url : p_url.substr(0, position);
		p_url = position == -1 ? String() : p_url.substr(position);
	}
	if (r_url.host.is_empty()) {
		return false;
	}
	if (p_url.begins_with(":")) {
		p_url = p_url.substr(1);
		if (!p_url.is_valid_int() || p_url.to_int() < 1 || p_url.to_int() > 65535) {
			return false;
		}
		r_url.port = p_url.to_int();
	}
	return true;
}
} // namespace

bool RNParsedURL::parse(const String &p_url, RNParsedURL &r_url) {
	String source = p_url;
	const int authority_start = source.find("://") + 3;
	const int query = source.find("?", authority_start);
	const int slash = source.find("/", authority_start);
	const int hash = source.find("#", authority_start);
	if (query >= 0 && (slash < 0 || query < slash) && (hash < 0 || query < hash)) {
		source = source.insert(query, "/");
	}
	r_url = RNParsedURL();
	if (!split_url(source, r_url)) {
		return false;
	}
	r_url.scheme = r_url.scheme.trim_suffix("://").to_lower();
	r_url.host = r_url.host.to_lower();
	if (r_url.path.is_empty()) {
		r_url.path = "/";
	}
	if (r_url.port == 0) {
		r_url.port = r_url.scheme == "https" || r_url.scheme == "wss" ? 443 : 80;
	}
	return !r_url.host.is_empty() && !r_url.host.contains("@");
}
String RNParsedURL::origin() const {
	return scheme + "://" + (host.contains(":") ? "[" + host + "]" : host) + ":" + itos(port);
}
bool RNParsedURL::resolve(const String &p_base, const String &p_reference, String &r_url) {
	RNParsedURL base;
	if (!parse(p_base, base)) {
		return false;
	}
	String reference = p_reference;
	String fragment;
	const int hash = reference.find("#");
	if (hash >= 0) {
		fragment = reference.substr(hash);
		reference = reference.substr(0, hash);
	}
	const int colon = reference.find(":");
	const int slash = reference.find("/");
	const int question = reference.find("?");
	String path;
	String authority = base.origin();
	if (reference.begins_with("//") || (colon >= 0 && (slash < 0 || colon < slash) && (question < 0 || colon < question))) {
		RNParsedURL absolute;
		if (!parse(reference.begins_with("//") ? base.scheme + ":" + reference : reference, absolute) || (absolute.scheme != "http" && absolute.scheme != "https")) {
			return false;
		}
		authority = absolute.origin();
		path = absolute.path;
	} else if (reference.is_empty()) {
		path = base.path;
	} else if (reference.begins_with("?")) {
		path = base.path.get_slice("?", 0) + reference;
	} else if (reference.begins_with("/")) {
		path = reference;
	} else {
		const String base_path = base.path.get_slice("?", 0);
		path = base_path.substr(0, base_path.rfind("/") + 1) + reference;
	}
	String query;
	const int query_start = path.find("?");
	if (query_start >= 0) {
		query = path.substr(query_start);
		path = path.substr(0, query_start);
	}
	String output;
	while (!path.is_empty()) {
		if (path.begins_with("../") || path.begins_with("./")) {
			path = path.substr(path.begins_with("../") ? 3 : 2);
		} else if (path.begins_with("/./") || path == "/.") {
			path = path == "/." ? String("/") : "/" + path.substr(3);
		} else if (path.begins_with("/../") || path == "/..") {
			path = path == "/.." ? String("/") : "/" + path.substr(4);
			output = output.substr(0, std::max<int64_t>(0, output.rfind("/")));
		} else if (path == "." || path == "..") {
			path = "";
		} else {
			const int end = path.find("/", path.begins_with("/") ? 1 : 0);
			output += end < 0 ? path : path.substr(0, end);
			path = end < 0 ? String() : path.substr(end);
		}
	}
	r_url = authority + (output.is_empty() ? String("/") : output) + query + fragment;
	return true;
}
