#pragma once
#include <cstdint>

/*
 * Ed25519Result — result of an Ed25519 operation.
 *
 * Ok == 0; every other value names a concrete failure.
 */
enum class Ed25519Result : uint8_t
{
    Ok = 0,
    BadArgument,      // null pointer or zero deviceId
    SignatureMissing, // device_signature.h has no signature
    SignatureInvalid  // signature does not match the deviceId
};

/* Error text for logs. */
inline const char *ed25519ResultText(Ed25519Result result)
{
    switch (result)
    {
    case Ed25519Result::Ok:
        return "Ok";
    case Ed25519Result::BadArgument:
        return "BadArgument";
    case Ed25519Result::SignatureMissing:
        return "SignatureMissing";
    case Ed25519Result::SignatureInvalid:
        return "SignatureInvalid";
    default:
        return "Unknown";
    }
}
