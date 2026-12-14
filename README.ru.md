# Ed25519 — проверка подписи производителя

[English](README.md) | **Русский**

Часть проекта [MIDCA](https://midca.by/) — открытые компоненты системы управления MIDCA.

Отдельный проект ESP-IDF (ESP32-S3) с переиспользуемым компонентом `ed25519`.
Плата проверяет Ed25519-подпись над своим **deviceId** (MAC-адресом) открытым
ключом производителя.

## Возможности

- `ed25519API::verify(deviceId, signature)` — проверить 64-байтную подпись.
- `ed25519API::signature(out)` — прочитать подпись производителя, зашитую в
  прошивку для этой платы (из `device_signature.h`).
- Внутри — TweetNaCl (`crypto_sign_open`), без динамического выделения памяти.
- Демо-консоль: ввести `<MAC|deviceId> <128 hex>` и получить `valid` / `invalid`.

## Как это работает

- Открытый ключ производителя — `manufacturer_key.h` (32 байта), генерируется
  из ОТКРЫТОГО ключа при сборке.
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
│   │   ├── ed25519.h               C++-фасад (namespace ed25519API)
│   │   ├── ed25519_result.h
│   │   ├── manufacturer_signature.h
│   │   └── manufacturer_key.h      из ОТКРЫТОГО ключа (в git не хранится)
│   ├── certs/                      ключи и подпись (см. ниже)
│   │   ├── README.md               «что сюда положить» (в git)
│   │   ├── device_signature.h.example  шаблон (в git)
│   │   ├── mfr_pk.pem              ОТКРЫТЫЙ ключ (в git нет; может быть ссылкой)
│   │   ├── mfr_sk.pem              ЗАКРЫТЫЙ ключ (в git нет; может быть ссылкой)
│   │   └── device_signature.h      подпись этой платы (генерируется, в git нет)
│   ├── tools/embed_pubkey.py       ОТКРЫТЫЙ ключ -> manufacturer_key.h
│   ├── src/
│   └── third_party/tweetnacl/
├── tools/
│   ├── gen_keys.ps1                создаёт пару ключей
│   ├── sign_mac.ps1                подписывает MAC платы -> device_signature.h
│   └── generate_device_signature.ps1  находит плату и подписывает её
└── main/                           консольное демо
```

## Ключи и сертификаты

Пара ключей производителя и подпись платы лежат в `components/ed25519/certs/` —
компонент читает их оттуда, куда бы его ни скачали. **Ни один ключ в git не
хранится.**

| Файл | Что это | В git |
|---|---|---|
| `certs/mfr_pk.pem` | **ОТКРЫТЫЙ** ключ производителя (`BEGIN PUBLIC KEY`) | нет |
| `certs/mfr_sk.pem` | **ЗАКРЫТЫЙ** ключ производителя (`BEGIN PRIVATE KEY`) | нет |
| `certs/device_signature.h` | подпись этой платы (генерируется) | нет |
| `certs/device_signature.h.example` | шаблон подписи | **да** |

На машине разработчика `.pem`-файлы можно сделать **ссылками** на один общий
каталог (например, папку вне репозитория), чтобы не копировать ключи. Это локальное
удобство — сам компонент лишь требует, чтобы файлы лежали в `certs/`.

**Никогда не публикуйте `mfr_sk.pem`.** Кто получит закрытый ключ — сможет
подписать любой `deviceId`, и проверка «наша ли плата» станет бессмысленной.

В свежем клоне нет ни ключей, ни подписи: сборка остановится с сообщением на
двух языках, где точно указано, какой файл и куда положить.

## Создать ключи (первый раз)

```powershell
.\tools\gen_keys.ps1     # пишет mfr_sk.pem + mfr_pk.pem в components/ed25519/certs
```

Если ключи уже есть — `-Force` перезапишет (старые сохранятся). Смена ключей
делает недействительными все прежние `device_signature.h`.

Если пара ключей уже есть — просто скопируйте `mfr_pk.pem` и `mfr_sk.pem` в
`components/ed25519/certs/`, генерировать заново не нужно.

## Подписать плату

Подпись уникальна для MAC платы, поэтому в git её не кладут. Генерируется
инструментом — вручную или автоматически.

**Вручную** (явный MAC или deviceId):

```powershell
.\tools\sign_mac.ps1 -Mac D8:85:AC:CB:91:44
```

**Автоматически** (сам найдёт подключённую плату через esptool):

```powershell
.\tools\generate_device_signature.ps1
```

Оба пишут `components/ed25519/certs/device_signature.h` (+ сырой
`device_signature.bin`). Закоммиченный `device_signature.h.example` — только
шаблон: показывает формат и не компилируется.

### Переподписать / обновить подпись

`device_signature.h` — под конкретную плату: прошивка, подписанная под одну
плату, не пройдёт проверку на другой (в логе `[ALERT ED25519]`). Переподпишите
под нужную плату и пересоберите:

```powershell
.\tools\sign_mac.ps1 -Mac <MAC или deviceId>
idf.py build
```

`deviceId` — это MAC как little-endian uint64, его печатает сама плата:
`local deviceId: ...`.

## API

```cpp
namespace ed25519API
{
    constexpr std::size_t mSignatureSize = 64;

    // Проверить подпись над deviceId (MAC как uint64).
    Ed25519Result verify(uint64_t deviceId, const uint8_t *signature);

    // Прочитать подпись производителя, зашитую в эту прошивку.
    Ed25519Result signature(uint8_t out[mSignatureSize]);
}
```

Возвращает `Ed25519Result`: `Ok`, `BadArgument`, `SignatureMissing`, `SignatureInvalid`.

## Подключение как компонент

В другом проекте ESP-IDF (компонент самодостаточен, поэтому работает и как
git-зависимость через компонентный менеджер):

```cmake
set(EXTRA_COMPONENT_DIRS "<path>/Ed25519/components")
```

и добавить `REQUIRES ed25519` в использующий компонент.

## Сборка

```powershell
# 1. Ключи (один раз): положить mfr_pk.pem + mfr_sk.pem в components/ed25519/certs/.
.\tools\gen_keys.ps1

# 2. Подписать эту плату -> components/ed25519/certs/device_signature.h.
.\tools\sign_mac.ps1 -Mac D8:85:AC:CB:91:44

# 3. Собрать и прошить.
idf.py set-target esp32s3
idf.py build
idf.py -p COMx flash monitor
```

Если PowerShell блокирует скрипты, запустите так:
`powershell -ExecutionPolicy Bypass -File .\tools\gen_keys.ps1`.

Без ключей или без подписи сборка останавливается с сообщением на английском и
русском.

## Лицензия

MIT — см. [LICENSE](LICENSE).
