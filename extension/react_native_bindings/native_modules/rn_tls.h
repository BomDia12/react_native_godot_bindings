#pragma once

#include "../interop/rn_error.h"
#include "../rn_godot.h"

#include <godot_cpp/classes/tls_options.hpp>

// Trusts the certificates Godot trusts and, unless p_certificate_file is empty, the ones in it.
bool rn_trusted_tls_options(const String &p_certificate_file, Ref<TLSOptions> &r_options, RNError &r_error);
