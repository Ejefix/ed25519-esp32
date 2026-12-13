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

// Подпись вшита в прошивку — длина должна совпадать с Ed25519.
static_assert(sizeof(kDeviceSignature) == 64, "device_signature.h должен содержать 64 байта");

bool ManufacturerSignature::init()
{
    ready = false;
    std::memset(signature, 0, sizeof(signature));

    // Подпись вшита в прошивку рядом с кодом (device_signature.h). Файл не
    // нужен: прошивка уникальна для каждого устройства, потому что подпись
    // зависит от его MAC.
    std::memcpy(signature, kDeviceSignature, kLength);
    ready = true;

    std::printf("[SIG] подпись производителя взята из прошивки\n");
    print();
    return true;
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

    std::printf("[SIG] sig = %s\n", text);
}

bool ManufacturerSignature::verifyForMac(const uint64_t mac, const uint8_t *signature)
{
    if (mac == 0 || signature == nullptr)
    {
        return false;
    }

    // get_mac_ESP() возвращает deviceId: MAC, прочитанный как uint64 little-endian.
    // sign_mac.ps1 подписывает 8 байт BE этого числа — их и собираем.
    uint8_t message[8]{};

    for (size_t i = 0; i < sizeof(message); ++i)
    {
        message[i] = static_cast<uint8_t>(mac >> (8 * (sizeof(message) - 1 - i)));
    }

    // TweetNaCl ожидает склейку: подпись(64) || сообщение.
    uint8_t signedMessage[64 + sizeof(message)]{};
    std::memcpy(signedMessage, signature, 64);
    std::memcpy(signedMessage + 64, message, sizeof(message));

    uint8_t opened[sizeof(signedMessage)]{};
    unsigned long long openedLen = 0;

    // Возвращает 0, если подпись верна.
    return crypto_sign_open(opened, &openedLen, signedMessage, sizeof(signedMessage),
                            kManufacturerPublicKey) == 0;
}
