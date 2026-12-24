#pragma once

// Upstream DevServerHelper hashes the device identity with OpenSSL; Godot ships
// mbedTLS, so this header provides the same calls over Godot's HashingContext.
#include "rn_godot.h"

#include <godot_cpp/classes/hashing_context.hpp>

#include <cstddef>
#include <cstring>

#define SHA256_DIGEST_LENGTH 32

struct SHA256_CTX {
	Ref<HashingContext> context;
};

inline int SHA256_Init(SHA256_CTX *p_context) {
	p_context->context.instantiate();
	return p_context->context->start(HashingContext::HASH_SHA256) == OK;
}

// HashingContext rejects empty chunks, which OpenSSL accepts.
inline int SHA256_Update(SHA256_CTX *p_context, const void *p_data, size_t p_length) {
	if (p_length == 0) {
		return 1;
	}
	PackedByteArray chunk;
	chunk.resize(p_length);
	memcpy(chunk.ptrw(), p_data, p_length);
	return p_context->context->update(chunk) == OK;
}

inline int SHA256_Final(unsigned char *p_digest, SHA256_CTX *p_context) {
	const PackedByteArray digest = p_context->context->finish();
	memcpy(p_digest, digest.ptr(), SHA256_DIGEST_LENGTH);
	return digest.size() == SHA256_DIGEST_LENGTH;
}
