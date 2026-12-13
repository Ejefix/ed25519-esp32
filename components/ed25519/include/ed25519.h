#pragma once
#include <cstddef>
#include <cstdint>

/*
 * ed25519 — C++-фасад проверки подписи производителя.
 *
 * Внутри — класс ManufacturerSignature (TweetNaCl + открытый ключ);
 * потребителю детали (tweetnacl, ключ, device_signature.h) не видны.
 * Ровно две функции: проверить чужую подпись и получить свою.
 */
namespace ed25519
{
    /* Длина подписи Ed25519, байт. */
    constexpr std::size_t kSignatureSize = 64;

    /*
     * verify — проверить подпись производителя.
     * deviceId  — идентификатор устройства (MAC как uint64, little-endian);
     * signature — 64 байта подписи Ed25519.
     * Возврат: true — подпись верна для этого deviceId; false — нет.
     */
    bool verify(uint64_t deviceId, const uint8_t *signature);

    /*
     * signature — заполнить out своей подписью производителя (64 байта).
     * Возврат: true — подпись есть и скопирована в out; false — подписи нет.
     */
    bool signature(uint8_t out[kSignatureSize]);
} // namespace ed25519
