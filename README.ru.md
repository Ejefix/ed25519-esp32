# Ed25519 — проверка подписи производителя

[English](README.md) | **Русский**

Часть проекта [MIDCA](https://midca.by/) — открытые компоненты системы управления MIDCA.

Отдельный проект ESP-IDF (ESP32-S3) с переиспользуемым компонентом `ed25519`.
Плата проверяет Ed25519-подпись над своим **deviceId** (MAC-адресом) открытым
ключом производителя.

## Возможности

- `ed25519::verify(deviceId, signature)` — проверить 64-байтную подпись.
- `ed25519::signature(out)` — прочитать подпись производителя, зашитую в
  прошивку для этой платы (из `device_signature.h`).
- Внутри — TweetNaCl (`crypto_sign_open`), без динамического выделения памяти.
- Демо-консоль: ввести `<MAC|deviceId> <128 hex>` и получить `valid` / `invalid`
  (вывод на английском).

## Как это работает

- Открытый ключ производителя — `manufacturer_key.h` (32 байта), генерируется
  из `certs/mfr_pk.pem`.
- Подписываемое сообщение — `deviceId`: MAC платы как little-endian `uint64`,
  затем big-endian (8 байт).
- Проверка — TweetNaCl (`crypto_sign_open`), см.
  `components/ed25519/src/manufacturer_signature.cpp`.

## Состав

```
Ed25519/
├── CMakeLists.txt                  проект (ESP-IDF)
├── certs/                          ключи производителя (в git их нет)
│   ├── mfr_pk.pem                  ОТКРЫТЫЙ ключ производителя
│   ├── mfr_sk.pem                  ЗАКРЫТЫЙ ключ производителя
│   └── README.md
├── tools/
│   ├── gen_keys.ps1                создаёт пару ключей в certs/
│   ├── sign_mac.ps1                подписывает MAC платы -> device_signature.h
│   └── embed_pubkey.py             certs/mfr_pk.pem -> manufacturer_key.h
├── components/ed25519/             переиспользуемый компонент
│   ├── include/
│   │   ├── ed25519.h               C++-фасад (namespace ed25519)
│   │   ├── manufacturer_key.h      из certs/mfr_pk.pem (в git не хранится)
│   │   ├── manufacturer_signature.h
│   │   ├── device_signature.h      подпись платы (в git не хранится)
│   │   └── ed25519_result.h
│   ├── src/
│   └── third_party/tweetnacl/
├── main/                           консольное демо
└── device_signature.h.example      шаблон для device_signature.h
```

## Ключи и сертификаты

Пара ключей производителя лежит в `certs/` — это единственное место, откуда
их берут сборка и скрипты. **Ни один ключ в git не хранится.**

| Файл | Что это | В git |
|---|---|---|
| `certs/mfr_pk.pem` | **ОТКРЫТЫЙ** ключ производителя (`BEGIN PUBLIC KEY`) | нет |
| `certs/mfr_sk.pem` | **ЗАКРЫТЫЙ** ключ производителя (`BEGIN PRIVATE KEY`) | нет |
| `certs/device_signature.bin` | подпись MAC конкретной платы (64 байта) | нет |

`manufacturer_key.h` генерируется из `certs/mfr_pk.pem` при сборке
(`tools/embed_pubkey.py`), поэтому открытый ключ существует только в `certs/`.

**Никогда не публикуйте `mfr_sk.pem`.** Кто получит закрытый ключ — сможет
подписать любой deviceId, и проверка «наша ли плата» станет бессмысленной.

В свежем клоне ключей нет: сборка остановится с сообщением на двух языках,
пока вы не положите их в `certs/`.

## Создать ключи (первый раз)

```powershell
.\tools\gen_keys.ps1     # certs/mfr_sk.pem + certs/mfr_pk.pem
```

Если ключи уже есть, `-Force` перезапишет (старые сохранятся как `*.bak-*`).
Смена ключей делает недействительными все прежние `device_signature.h`.

Если у вас уже есть пара ключей производителя — просто скопируйте
`mfr_pk.pem` и `mfr_sk.pem` в `certs/`, генерировать новые не нужно.

## Подписать плату

```powershell
.\tools\sign_mac.ps1 -Mac D8:85:AC:CB:91:44
```

Читает `certs/mfr_sk.pem`, подписывает deviceId (MAC) и пишет
`components/ed25519/include/device_signature.h` + `certs/device_signature.bin`.

### Переподписать / обновить подпись

`device_signature.h` — под конкретную плату: прошивка, подписанная под одну
плату, не пройдёт проверку на другой (в логе будет `[ALERT ED25519]`). Переподпишите
под нужную плату и пересоберите:

```powershell
.\tools\sign_mac.ps1 -Mac <MAC или deviceId>
idf.py build
```

`deviceId` — это MAC как little-endian uint64, его печатает сама плата:
`local deviceId: ...`.

## API

```cpp
namespace ed25519
{
    constexpr std::size_t kSignatureSize = 64;

    // Проверить подпись над deviceId (MAC как uint64).
    Ed25519Result verify(uint64_t deviceId, const uint8_t *signature);

    // Прочитать подпись производителя, зашитую в эту прошивку.
    Ed25519Result signature(uint8_t out[kSignatureSize]);
}
```

Возвращает `Ed25519Result`: `Ok`, `BadArgument`, `SignatureMissing`, `SignatureInvalid`.

## Подключение как компонент

В другом проекте ESP-IDF:

```cmake
set(EXTRA_COMPONENT_DIRS "<path>/Ed25519/components")
```

и добавить `REQUIRES ed25519` в использующий компонент.

## Сборка

```powershell
# 1. Ключи (один раз): certs/mfr_pk.pem + certs/mfr_sk.pem.
.\tools\gen_keys.ps1

# 2. Подписать эту плату: components/ed25519/include/device_signature.h.
.\tools\sign_mac.ps1 -Mac D8:85:AC:CB:91:44

# 3. Собрать и прошить.
idf.py set-target esp32s3
idf.py build
idf.py -p COMx flash monitor
```

Если PowerShell блокирует скрипты, запустите так:
`powershell -ExecutionPolicy Bypass -File .\tools\gen_keys.ps1`.

Без ключей сборка останавливается с сообщением на английском и русском.

## Лицензия

MIT — см. [LICENSE](LICENSE).
