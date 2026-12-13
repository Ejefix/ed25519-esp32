# Ed25519 — проверка подписи производителя

[English](README.md) | **Русский**

Отдельный проект ESP-IDF (ESP32-S3) с переиспользуемым компонентом `ed25519`.
Плата проверяет Ed25519-подпись над своим **deviceId** (MAC-адресом) открытым
ключом производителя.

## Возможности

- `ed25519::verify(deviceId, signature)` — проверить 64-байтную подпись.
- `ed25519::signature(out)` — прочитать подпись производителя, зашитую в
  прошивку для этой платы (из `device_signature.h`).
- Внутри — TweetNaCl (`crypto_sign_open`), без динамического выделения памяти.
- Демо-консоль: ввести `<MAC|deviceId> <128 hex>` и получить `верно` / `неверно`.

## Как это работает

- Открытый ключ производителя — `manufacturer_key.h` (32 байта).
- Подписываемое сообщение — `deviceId`: MAC платы как little-endian `uint64`,
  затем big-endian (8 байт).
- Проверка — TweetNaCl (`crypto_sign_open`), см.
  `components/ed25519/src/manufacturer_signature.cpp`.

## Состав

```
Ed25519/
├── CMakeLists.txt                  проект (ESP-IDF)
├── components/ed25519/             переиспользуемый компонент
│   ├── include/
│   │   ├── ed25519.h               C++-фасад (namespace ed25519)
│   │   ├── manufacturer_key.h      открытый ключ производителя
│   │   ├── manufacturer_signature.h
│   │   ├── device_signature.h      подпись платы (в git не хранится)
│   │   └── init_result.h
│   ├── src/
│   └── third_party/tweetnacl/
├── main/                           консольное демо
└── device_signature.h.example      шаблон для device_signature.h
```

## API

```cpp
namespace ed25519
{
    constexpr std::size_t kSignatureSize = 64;

    // Проверить подпись над deviceId (MAC как uint64).
    bool verify(uint64_t deviceId, const uint8_t *signature);

    // Прочитать подпись производителя, зашитую в эту прошивку.
    bool signature(uint8_t out[kSignatureSize]);
}
```

## Подключение как компонент

В другом проекте ESP-IDF:

```cmake
set(EXTRA_COMPONENT_DIRS "<path>/Ed25519/components")
```

и добавить `REQUIRES ed25519` в использующий компонент.

## Сборка

```powershell
# Подпись платы в git не лежит: скопировать шаблон и вписать свою подпись.
copy device_signature.h.example device_signature.h

idf.py set-target esp32s3
idf.py build
idf.py -p COMx flash monitor
```

## Лицензия

MIT — см. [LICENSE](LICENSE).
