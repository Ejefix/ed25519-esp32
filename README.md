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
├── components/ed25519/             the reusable component
│   ├── include/
│   │   ├── ed25519.h               C++ facade (namespace ed25519)
│   │   ├── manufacturer_key.h      manufacturer public key
│   │   ├── manufacturer_signature.h
│   │   ├── device_signature.h      per-board signature (git-ignored)
│   │   └── init_result.h
│   ├── src/
│   └── third_party/tweetnacl/
├── main/                           console demo
└── device_signature.h.example      template for device_signature.h
```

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
# The per-board signature is not in git: copy the template and fill it in.
copy device_signature.h.example device_signature.h

idf.py set-target esp32s3
idf.py build
idf.py -p COMx flash monitor
```

## License

MIT — see [LICENSE](LICENSE).
