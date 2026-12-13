#include "manufacturer_signature.h"

#include <cstdio>
#include <cstring>

#include "device_signature.h"
#include "manufacturer_key.h"

extern "C"
{
#include "tweetnacl.h"
}

uint8_t ManufacturerSignature::signature[kLength]{};
bool ManufacturerSignature::ready{false};

// The signature is baked into the firmware — its length must match Ed25519.
static_assert(sizeof(kDeviceSignature) == 64, "device_signature.h must contain 64 bytes");

Ed25519Result ManufacturerSignature::init()
{
    ready = false;
    std::memset(signature, 0, sizeof(signature));

    // The signature is baked into the firmware next to the code
    // (device_signature.h). No file is needed: the firmware is unique per
    // device, because the signature depends on its MAC.
    std::memcpy(signature, kDeviceSignature, kLength);
    ready = true;

    std::printf("[Ed25519] manufacturer signature taken from the firmware\n");
    print();
    return Ed25519Result::Ok;
}

bool ManufacturerSignature::valid()
{
    return ready;
}

const uint8_t *ManufacturerSignature::data()
{
    return ready ? signature : nullptr;
}

size_t ManufacturerSignature::size()
{
    return ready ? kLength : 0;
}

void ManufacturerSignature::print()
{
    if (!ready)
    {
        return;
    }

    static const char kHex[] = "0123456789abcdef";
    char text[kLength * 2 + 1]{};

    for (size_t i = 0; i < kLength; ++i)
    {
        text[i * 2] = kHex[signature[i] >> 4];
        text[i * 2 + 1] = kHex[signature[i] & 0x0F];
    }

    std::printf("[Ed25519] sig = %s\n", text);
}

Ed25519Result ManufacturerSignature::verifyForMac(const uint64_t mac, const uint8_t *signature)
{
    if (mac == 0 || signature == nullptr)
    {
        return Ed25519Result::BadArgument;
    }

    // get_mac_ESP() returns deviceId: the MAC read as a little-endian uint64.
    // sign_mac.ps1 signs the 8 BE bytes of that number — build exactly those.
    uint8_t message[8]{};

    for (size_t i = 0; i < sizeof(message); ++i)
    {
        message[i] = static_cast<uint8_t>(mac >> (8 * (sizeof(message) - 1 - i)));
    }

    // TweetNaCl expects signature(64) || message concatenated.
    uint8_t signedMessage[64 + sizeof(message)]{};
    std::memcpy(signedMessage, signature, 64);
    std::memcpy(signedMessage + 64, message, sizeof(message));

    uint8_t opened[sizeof(signedMessage)]{};
    unsigned long long openedLen = 0;

    // Returns 0 when the signature is valid.
    const bool valid = crypto_sign_open(opened, &openedLen, signedMessage, sizeof(signedMessage),
                                       kManufacturerPublicKey) == 0;
    return valid ? Ed25519Result::Ok : Ed25519Result::SignatureInvalid;
}
