#pragma once
#include <cstddef>
#include <cstdint>

/*
 * ed25519 — C++ facade for manufacturer signature verification.
 *
 * Internally it wraps the ManufacturerSignature class (TweetNaCl + the public
 * key); the consumer does not see the details (tweetnacl, the key,
 * device_signature.h). It exposes exactly two functions: verify a foreign
 * signature and read the local one.
 */
namespace ed25519
{
    /* Ed25519 signature length, bytes. */
    constexpr std::size_t kSignatureSize = 64;

    /*
     * verify — check a manufacturer signature.
     * deviceId  — device id (MAC as uint64, little-endian);
     * signature — 64 bytes of the Ed25519 signature.
     * Returns true if the signature is valid for this deviceId, false otherwise.
     */
    bool verify(uint64_t deviceId, const uint8_t *signature);

    /*
     * signature — fill out with the local manufacturer signature (64 bytes).
     * Returns true if the signature exists and was copied to out, false if not.
     */
    bool signature(uint8_t out[kSignatureSize]);
} // namespace ed25519
