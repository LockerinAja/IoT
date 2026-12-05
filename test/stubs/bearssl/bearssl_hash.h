#pragma once
// Stub host-test: SHA-256 BearSSL dipetakan ke OpenSSL supaya PinHash.cpp bisa dites di laptop.
#include <openssl/sha.h>
#include <stddef.h>

typedef SHA256_CTX br_sha256_context;
inline void br_sha256_init(br_sha256_context* ctx) { SHA256_Init(ctx); }
inline void br_sha256_update(br_sha256_context* ctx, const void* data, size_t len) { SHA256_Update(ctx, data, len); }
inline void br_sha256_out(br_sha256_context* ctx, void* out) {
  SHA256_CTX copy = *ctx;
  SHA256_Final(static_cast<unsigned char*>(out), &copy);
}
