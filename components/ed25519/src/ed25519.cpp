#include "ed25519.h"

#include "manufacturer_signature.h"

#include <cstring>

/*
 * Фасад между C++-API (namespace ed25519) и классом ManufacturerSignature.
 * Никакой логики здесь нет — только вызовы методов.
 */

namespace ed25519
{
    bool verify(uint64_t deviceId, const uint8_t *signature)
    {
        return ManufacturerSignature::verifyForMac(deviceId, signature);
    }

    bool signature(uint8_t out[kSignatureSize])
    {
        static bool loaded = false;

        if (!loaded)
        {
            ManufacturerSignature::init(); // подпись из device_signature.h
            loaded = true;
        }

        const uint8_t *sig = ManufacturerSignature::data();

        if (sig == nullptr || out == nullptr)
        {
            return false;
        }

        std::memcpy(out, sig, kSignatureSize);
        return true;
    }
} // namespace ed25519

