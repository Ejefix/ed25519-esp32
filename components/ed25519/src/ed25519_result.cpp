#include "ed25519_result.h"

const char *ed25519ResultText(Ed25519Result result)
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
