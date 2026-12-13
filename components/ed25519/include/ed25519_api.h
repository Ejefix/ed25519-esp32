#pragma once
#include <cstddef>
#include <cstdint>

#include "ed25519_result.h"

/*
 * ed25519 — C++ facade for manufacturer signature verification.
 *
 * Internally it wraps the ManufacturerSignature class (TweetNaCl + the public
 * key); the consumer does not see the details (tweetnacl, the key,
 * device_signature.h). It exposes exactly two functions: verify a foreign
 * signature and read the local one.
 */
namespace ed25519API
{
    /* Ed25519 signature length, bytes. */
    constexpr std::size_t kSignatureSize = 64;

    /*
     * verify — check a manufacturer signature.
     * deviceId  — device id (MAC as uint64, little-endian);
     * signature — 64 bytes of the Ed25519 signature.
     * Returns Ok when the signature is valid for this deviceId,
     * SignatureInvalid when it does not match, BadArgument otherwise.
     */
    Ed25519Result verify(uint64_t deviceId, const uint8_t *signature);

    /*
     * signature — fill out with the local manufacturer signature (64 bytes).
     * Returns Ok when the signature was copied, SignatureMissing when the
     * firmware has no signature, BadArgument for a null pointer.
     */
    Ed25519Result signature(uint8_t out[kSignatureSize]);
} // namespace ed25519API
