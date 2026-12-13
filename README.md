# Ed25519 — manufacturer signature verification

**English** | [Русский](README.ru.md)

A standalone ESP-IDF (ESP32-S3) project with a reusable `ed25519` component.
The board verifies an Ed25519 signature over its own **deviceId** (the MAC
address) using the manufacturer's public key.

## Features

- `ed25519::verify(deviceId, signature)` — verify a 64-byte signature.
- `ed25519::signature(out)` — read the manufacturer signature baked into the
  firmware for this board (from `device_signature.h`).
- TweetNaCl (`crypto_sign_open`) under the hood — no dynamic allocation.
- Console demo: type `<MAC|deviceId> <128 hex>` and get `верно` / `неверно`.

## How it works

- The manufacturer public key is `manufacturer_key.h` (32 bytes).
- The signed message is the `deviceId`: the board MAC as a little-endian
  `uint64`, then encoded big-endian (8 bytes).
- Verification uses TweetNaCl (`crypto_sign_open`), see
  `components/ed25519/src/manufacturer_signature.cpp`.

## Layout

```
Ed25519/
├── CMakeLists.txt                  project (ESP-IDF)
├── certs/
│   ├── mfr_pk.pem                  manufacturer PUBLIC key (committed)
│   ├── mfr_sk.pem                  manufacturer PRIVATE key (git-ignored)
│   └── README.md
├── tools/
│   └── sign_mac.ps1                signs a board MAC -> device_signature.h
├── components/ed25519/             the reusable component
│   ├── include/
│   │   ├── ed25519.h               C++ facade (namespace ed25519)
│   │   ├── manufacturer_key.h      manufacturer public key (from certs/mfr_pk.pem)
│   │   ├── manufacturer_signature.h
│   │   ├── device_signature.h      per-board signature (git-ignored)
│   │   └── init_result.h
│   ├── src/
│   └── third_party/tweetnacl/
├── main/                           console demo
└── device_signature.h.example      template for device_signature.h
```

## Keys and certificates

The manufacturer key pair lives in `certs/` — this is the only place the
build and the tools read it from.

| File | What | In git |
|---|---|---|
| `certs/mfr_pk.pem` | public key (`BEGIN PUBLIC KEY`, Ed25519) | yes — it is public |
| `certs/mfr_sk.pem` | private key (`BEGIN PRIVATE KEY`) | **no** — a secret |
| `certs/device_signature.bin` | per-board signature | no |

**Never commit `mfr_sk.pem`.** Anyone with the private key can sign any
deviceId and the manufacturer check becomes meaningless. Put it into `certs/`
locally — it is already in `.gitignore`.

The public key baked into `manufacturer_key.h` is the 32-byte key from
`certs/mfr_pk.pem`.

## Create the keys (first time)

```powershell
.\tools\gen_keys.ps1     # certs/mfr_sk.pem + certs/mfr_pk.pem
```

If keys already exist, `-Force` overwrites them (old ones are backed up).
Changing the keys invalidates all previous `device_signature.h`.

## Sign a board

```powershell
.\tools\sign_mac.ps1 -Mac D8:85:AC:CB:91:44
```

Reads `certs/mfr_sk.pem`, signs the deviceId (MAC) and writes
`components/ed25519/include/device_signature.h` + `certs/device_signature.bin`.

## API

```cpp
namespace ed25519
{
    constexpr std::size_t kSignatureSize = 64;

    // Verify a signature over deviceId (MAC as uint64).
    bool verify(uint64_t deviceId, const uint8_t *signature);

    // Read the manufacturer signature baked into this firmware.
    bool signature(uint8_t out[kSignatureSize]);
}
```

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
