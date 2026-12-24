#include "rn_tls.h"

#include "../godot_compat.h"
#include "../interop/rn_resource_path.h"

#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/x509_certificate.hpp>

namespace {

// A trust chain given to TLSOptions replaces Godot's own, so it has to repeat it.
String godot_certificates() {
	const String override_file = rn_global_get("network/tls/certificate_bundle_override");
	return override_file.is_empty() ? OS::get_singleton()->get_system_ca_certificates() : FileAccess::get_file_as_string(override_file);
}

} // namespace

bool rn_trusted_tls_options(const String &p_certificate_file, Ref<TLSOptions> &r_options, RNError &r_error) {
	if (p_certificate_file.is_empty()) {
		r_options = TLSOptions::client();
		return true;
	}
	String path;
	if (!rn_normalize_local_resource_path(p_certificate_file, path, r_error)) {
		return false;
	}
	const String certificates = FileAccess::get_file_as_string(path);
	Ref<X509Certificate> extra;
	extra.instantiate();
	Ref<X509Certificate> trusted;
	trusted.instantiate();
	if (extra->load_from_string(certificates) != OK || trusted->load_from_string(godot_certificates() + "\n" + certificates) != OK) {
		r_error = RNError::make(RNErrorCode::VALIDATION, vformat("the trusted certificates '%s' could not be loaded", p_certificate_file), "network.tls", "react_native/network/tls/trusted_certificates");
		return false;
	}
	r_options = TLSOptions::client(trusted);
	return true;
}
