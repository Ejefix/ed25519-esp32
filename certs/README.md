# Manufacturer keys (Ed25519) / Ключи производителя

**English** | [Русский](#русский)

The manufacturer key pair lives in this folder — it is the only place the build
and the tools read it from. Neither key is stored in git.

| File | What | In git |
|---|---|---|
| `mfr_pk.pem` | manufacturer **PUBLIC** key (`BEGIN PUBLIC KEY`) | no |
| `mfr_sk.pem` | manufacturer **PRIVATE** key (`BEGIN PRIVATE KEY`) | no |
| `device_signature.bin` | per-board signature (64 bytes) | no |

`manufacturer_key.h` is generated from `mfr_pk.pem` at build time.

**Never commit `mfr_sk.pem`.** Anyone with the private key can sign any
`deviceId`, and the manufacturer check becomes meaningless.

## Create the keys (first time)

```powershell
.\tools\gen_keys.ps1
```

Creates `certs/mfr_sk.pem` and `certs/mfr_pk.pem` with openssl
(`genpkey -algorithm ED25519`). If keys already exist, `-Force` overwrites them
(old ones are backed up as `*.bak-<timestamp>`).

Changing the keys invalidates all previous `device_signature.h` — sign the
boards again.

## Sign a board

```powershell
.\tools\sign_mac.ps1 -Mac D8:85:AC:CB:91:44
```

Reads `certs/mfr_sk.pem`, signs the deviceId (MAC) and writes
`components/ed25519/include/device_signature.h` + `certs/device_signature.bin`.

---

## Русский

Пара ключей производителя лежит в этой папке — это единственное место, откуда
их берут сборка и скрипты. Ни один ключ в git не хранится.

| Файл | Что это | В git |
|---|---|---|
| `mfr_pk.pem` | **ОТКРЫТЫЙ** ключ производителя (`BEGIN PUBLIC KEY`) | нет |
| `mfr_sk.pem` | **ЗАКРЫТЫЙ** ключ производителя (`BEGIN PRIVATE KEY`) | нет |
| `device_signature.bin` | подпись MAC конкретной платы (64 байта) | нет |

`manufacturer_key.h` генерируется из `mfr_pk.pem` при сборке.

**Никогда не коммитьте `mfr_sk.pem`.** Кто получит закрытый ключ — сможет
подписать любой `deviceId`, и проверка «наша ли плата» станет бессмысленной.

## Создать ключи (первый раз)

```powershell
.\tools\gen_keys.ps1
```

Создаёт `certs/mfr_sk.pem` и `certs/mfr_pk.pem` через openssl
(`genpkey -algorithm ED25519`). Если ключи уже есть — `-Force` перезапишет
(старые сохранятся как `*.bak-<время>`).

Смена ключей делает недействительными все прежние `device_signature.h` —
платы надо подписать заново.

## Подписать плату

```powershell
.\tools\sign_mac.ps1 -Mac D8:85:AC:CB:91:44
```

Читает `certs/mfr_sk.pem`, подписывает deviceId (MAC) и пишет
`components/ed25519/include/device_signature.h` + `certs/device_signature.bin`.

## Если ключей нет

Сборка остановится и попросит положить ключи в эту папку