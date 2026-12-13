# Manufacturer keys (Ed25519) / Ключи производителя

**English** | [Русский](#русский)

This folder is the only place the build and the signing tools read the
manufacturer keys from. It ships with the component (this README is in git),
so it exists wherever the component was downloaded to. The keys themselves
are **never** in git.

Put here:

| File | What |
|---|---|
| `mfr_pk.pem` | manufacturer **PUBLIC** key (`BEGIN PUBLIC KEY`) |
| `mfr_sk.pem` | manufacturer **PRIVATE** key (`BEGIN PRIVATE KEY`) — for signing only |
| `device_signature.h` | this board's signature (generated per board) |

`manufacturer_key.h` is generated from `mfr_pk.pem` at build time.
`device_signature.bin` is the raw signature the signing tool writes.

**Never commit `mfr_sk.pem`.** Anyone with the private key can sign any
`deviceId`, and the manufacturer check becomes meaningless.

If any file is missing, the build stops and prints the exact path — always
relative to this folder, so it works wherever the component was downloaded.

## Русский

Эта папка — единственное место, откуда сборка и скрипты берут ключи
производителя. Она идёт вместе с компонентом (этот README в git), поэтому есть
там, куда компонент скачали. Сами ключи **никогда** не хранятся в git.

Положите сюда:

| Файл | Что это |
|---|---|
| `mfr_pk.pem` | **ОТКРЫТЫЙ** ключ производителя (`BEGIN PUBLIC KEY`) |
| `mfr_sk.pem` | **ЗАКРЫТЫЙ** ключ производителя (`BEGIN PRIVATE KEY`) — только для подписи |
| `device_signature.h` | подпись этой платы (генерируется под плату) |

`manufacturer_key.h` генерируется из `mfr_pk.pem` при сборке.
`device_signature.bin` — сырая подпись, которую пишет инструмент подписи.

**Никогда не коммитьте `mfr_sk.pem`.** Кто получит закрытый ключ — сможет
подписать любой `deviceId`, и проверка «наша ли плата» станет бессмысленной.

Если какого-то файла нет — сборка остановится и напечатает точный путь, всегда
относительный (от этой папки), поэтому годится для любого места, куда
компонент скачали.
