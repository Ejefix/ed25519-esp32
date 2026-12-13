# Ed25519 — manufacturer signature verification

**English** | [Русский](README.ru.md)

Part of the [MIDCA](https://midca.by/en/) project — open components of the MIDCA control system.

A standalone ESP-IDF (ESP32-S3) project with a reusable `ed25519` component.
The board verifies an Ed25519 signature over its own **deviceId** (the MAC
address) using the manufacturer's public key.

## Features

- `ed25519::verify(deviceId, signature)` — verify a 64-byte signature.
- `ed25519::signature(out)` — read the manufacturer signature baked into the
  firmware for this board (from `device_signature.h`).
- TweetNaCl (`crypto_sign_open`) under the hood — no dynamic allocation.
- Console demo: type `<MAC|deviceId> <128 hex>` and get `valid` / `invalid`.

## How it works

- The manufacturer public key is `manufacturer_key.h` (32 bytes), generated
  from `certs/mfr_pk.pem`.
- The signed message is the `deviceId`: the board MAC as a little-endian
  `uint64`, then encoded big-endian (8 bytes).
- Verification uses TweetNaCl (`crypto_sign_open`), see
  `components/ed25519/src/manufacturer_signature.cpp`.

## Layout

```
Ed25519/
├── CMakeLists.txt                  project (ESP-IDF)
├── certs/                          manufacturer keys (not in git)
│   ├── mfr_pk.pem                  manufacturer PUBLIC key
│   ├── mfr_sk.pem                  manufacturer PRIVATE key
│   └── README.md
├── tools/
│   ├── gen_keys.ps1                creates the key pair in certs/
│   ├── sign_mac.ps1                signs a board MAC -> device_signature.h
│   └── embed_pubkey.py             certs/mfr_pk.pem -> manufacturer_key.h
├── components/ed25519/             the reusable component
│   ├── include/
│   │   ├── ed25519.h               C++ facade (namespace ed25519)
│   │   ├── manufacturer_key.h      generated from certs/mfr_pk.pem (not in git)
│   │   ├── manufacturer_signature.h
│   │   ├── device_signature.h      per-board signature (not in git)
│   │   └── ed25519_result.h
│   ├── src/
│   └── third_party/tweetnacl/
├── main/                           console demo
└── device_signature.h.example      template for device_signature.h
```

## Keys and certificates

The manufacturer key pair lives in `certs/` — this is the only place the
build and the tools read it from. **None of the keys is stored in git.**

| File | What | In git |
|---|---|---|
| `certs/mfr_pk.pem` | manufacturer **PUBLIC** key (`BEGIN PUBLIC KEY`) | no |
| `certs/mfr_sk.pem` | manufacturer **PRIVATE** key (`BEGIN PRIVATE KEY`) | no |
| `certs/device_signature.bin` | per-board signature (64 bytes) | no |

`manufacturer_key.h` is generated from `certs/mfr_pk.pem` at build time
(`tools/embed_pubkey.py`), so the public key exists only in `certs/`.

**Never publish `mfr_sk.pem`.** Anyone with the private key can sign any
deviceId and the manufacturer check becomes meaningless.

A fresh clone has no keys: the build stops with a bilingual message until you
put them into `certs/`.

## Create the keys (first time)

```powershell
.\tools\gen_keys.ps1     # certs/mfr_sk.pem + certs/mfr_pk.pem
```

If keys already exist, `-Force` overwrites them (old ones are backed up).
Changing the keys invalidates all previous `device_signature.h`.

If you already have the manufacturer key pair, just copy `mfr_pk.pem` and
`mfr_sk.pem` into `certs/` — no need to generate new ones.

## Sign a board

```powershell
.\tools\sign_mac.ps1 -Mac D8:85:AC:CB:91:44
```

Reads `certs/mfr_sk.pem`, signs the deviceId (MAC) and writes
`components/ed25519/include/device_signature.h` + `certs/device_signature.bin`.

### Re-sign / update the signature

`device_signature.h` is per-board: a firmware signed for one board fails on
another (the check prints `[ALERT ED25519]`). Re-sign with the target board's MAC (or
deviceId) and rebuild:

```powershell
.\tools\sign_mac.ps1 -Mac <MAC or deviceId>
idf.py build
```

`deviceId` is the MAC as a little-endian uint64 — the value the board prints as
`local deviceId: ...`.

## API

```cpp
namespace ed25519
{
    constexpr std::size_t kSignatureSize = 64;

    // Verify a signature over deviceId (MAC as uint64).
    Ed25519Result verify(uint64_t deviceId, const uint8_t *signature);

    // Read the manufacturer signature baked into this firmware.
    Ed25519Result signature(uint8_t out[kSignatureSize]);
}
```

Returns `Ed25519Result`: `Ok`, `BadArgument`, `SignatureMissing`, `SignatureInvalid`.

## Use as a component

In another ESP-IDF project:

```cmake
set(EXTRA_COMPONENT_DIRS "<path>/Ed25519/components")
```

and add `REQUIRES ed25519` to the consuming component.

## Build

```powershell
# 1. Keys (once): certs/mfr_pk.pem + certs/mfr_sk.pem.
.\tools\gen_keys.ps1

# 2. Sign this board: components/ed25519/include/device_signature.h.
.\tools\sign_mac.ps1 -Mac D8:85:AC:CB:91:44

# 3. Build and flash.
idf.py set-target esp32s3
idf.py build
idf.py -p COMx flash monitor
```

If PowerShell blocks the scripts, run them with
`powershell -ExecutionPolicy Bypass -File .\tools\gen_keys.ps1`.

Without the keys the build stops with a bilingual (EN/RU) message.

## License

MIT — see [LICENSE](LICENSE).
