#include "ed25519_api.h"

#include "manufacturer_signature.h"

#include <cstring>

/*
 * Facade between the C++ API (namespace ed25519API) and the ManufacturerSignature
 * class. No logic here — method calls only.
 */

namespace ed25519API
{
    Ed25519Result verify(uint64_t deviceId, const uint8_t *signature)
    {
        if (signature == nullptr || deviceId == 0)
        {
            return Ed25519Result::BadArgument;
        }

        return ManufacturerSignature::verifyForMac(deviceId, signature);
    }

    Ed25519Result signature(uint8_t out[mSignatureSize])
    {
        if (out == nullptr)
        {
            return Ed25519Result::BadArgument;
        }

        static bool loaded = false;

        if (!loaded)
        {
            const Ed25519Result load = ManufacturerSignature::init(); // signature from device_signature.h
            if (load != Ed25519Result::Ok)
            {
                return load; // нет/битая подпись — сообщаем наверх, не молчим
            }

            loaded = true;
        }

        const uint8_t *sig = ManufacturerSignature::data();

        if (sig == nullptr)
        {
            return Ed25519Result::SignatureMissing;
        }

        std::memcpy(out, sig, mSignatureSize);
        return Ed25519Result::Ok;
    }
} // namespace ed25519API
