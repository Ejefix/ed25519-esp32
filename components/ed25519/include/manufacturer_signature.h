#pragma once
#include <cstddef>
#include <cstdint>

/*
 * ManufacturerSignature — Подпись-Производителя.
 *
 * Назначение: хранит 64-байтную подпись Ed25519, которой производитель
 * подписал идентификатор устройства (MAC). Подпись генерируется скриптом
 * tools/generate_device_signature.ps1 и вшивается в прошивку (device_signature.h).
 *
 * Обязанности:
 *  - взять подпись из прошивки при старте;
 *  - сказать, есть ли подпись;
 *  - отдать подпись для кадра авторизации;
 *  - напечатать подпись в лог в hex (для проверки).
 *
 * Если подписи нет, устройство всё равно работает, но железо/сервер ответят
 * отказом — это режим разработки, а не штатный.
 */
class ManufacturerSignature
{
public:
    ManufacturerSignature() = delete;

    /*
     * init — Инициализировать.
     * Что делает: копирует подпись из прошивки в статический буфер.
     * Результат: true, если подпись взята.
     */
    static bool init();

    // valid — подпись прочитана.
    static bool valid();

    // data — указатель на 64 байта подписи или nullptr.
    static const uint8_t *data();

    // size — длина подписи (64) или 0.
    static size_t size();

    // print — вывести подпись в лог в hex.
    static void print();

    /*
     * verifyForMac — ПроверитьПодписьПроизводителя.
     * Что делает: проверяет Ed25519-подпись, пришедшую от устройства с MAC mac.
     * Сообщение: 8 байт — ID устройства big-endian (00 00 + MAC в обратном порядке),
     * ровно то, что подписывает sign_mac.ps1.
     * Результат: true — подпись валидна для этого MAC.
     */
    static bool verifyForMac(const uint64_t mac, const uint8_t *signature);

private:
    static constexpr size_t kLength = 64; // длина подписи Ed25519, байт
    static uint8_t signature[kLength];    // сама подпись
    static bool ready;                    // подпись прочитана
};
