# Ed25519 — manufacturer signature verification

**English** | [Русский](README.ru.md)

Part of the [MIDCA](https://midca.by/en/) project — open components of the MIDCA control system.

A standalone ESP-IDF (ESP32-S3) project with a reusable `ed25519` component.
The board verifies an Ed25519 signature over its own **deviceId** (the MAC
address) using the manufacturer's public key.

## Features

- `ed25519API::verify(deviceId, signature)` — verify a 64-byte signature.
- `ed25519API::signature(out)` — read the manufacturer signature baked into the
  firmware for this board (from `device_signature.h`).
- TweetNaCl (`crypto_sign_open`) under the hood — no dynamic allocation.
- Console demo: type `<MAC|deviceId> <128 hex>` and get `valid` / `invalid`.

## How it works

- The manufacturer public key is `manufacturer_key.h` (32 bytes), generated
  from the PUBLIC key at build time.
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
│   │   ├── ed25519.h               C++ facade (namespace ed25519API)
│   │   ├── ed25519_result.h
│   │   ├── manufacturer_signature.h
│   │   └── manufacturer_key.h      generated from the PUBLIC key (not in git)
│   ├── certs/                      keys and signature (see below)
│   │   ├── README.md               "what goes here" (in git)
│   │   ├── device_signature.h.example  template (in git)
│   │   ├── mfr_pk.pem              PUBLIC key (not in git; may be a link)
│   │   ├── mfr_sk.pem              PRIVATE key (not in git; may be a link)
│   │   └── device_signature.h      this board's signature (generated, not in git)
│   ├── tools/embed_pubkey.py       PUBLIC key -> manufacturer_key.h
│   ├── src/
│   └── third_party/tweetnacl/
├── tools/
│   ├── gen_keys.ps1                creates the key pair
│   ├── sign_mac.ps1                signs a board MAC -> device_signature.h
│   └── generate_device_signature.ps1  finds the board and signs it
└── main/                           console demo
```

## Keys and certificates

The manufacturer key pair and the per-board signature live in
`components/ed25519/certs/` — the component reads them from there, wherever the
component was downloaded to. **None of the keys is stored in git.**

| File | What | In git |
|---|---|---|
| `certs/mfr_pk.pem` | manufacturer **PUBLIC** key (`BEGIN PUBLIC KEY`) | no |
| `certs/mfr_sk.pem` | manufacturer **PRIVATE** key (`BEGIN PRIVATE KEY`) | no |
| `certs/device_signature.h` | this board's signature (generated) | no |
| `certs/device_signature.h.example` | template of the signature | **yes** |

On a developer machine the `.pem` files can be **links** to one shared folder
(e.g. a folder outside the repository) so the keys are not copied around. That is a local
convenience — the component itself only requires the files to be present in
`certs/`.

**Never publish `mfr_sk.pem`.** Anyone with the private key can sign any
`deviceId`, and the manufacturer check becomes meaningless.

A fresh clone has no keys and no signature: the build stops with a bilingual
message telling exactly where to put each missing file.

## Create the keys (first time)

```powershell
.\tools\gen_keys.ps1     # writes mfr_sk.pem + mfr_pk.pem into components/ed25519/certs
```

If keys already exist, `-Force` overwrites them (old ones are backed up).
Changing the keys invalidates all previous `device_signature.h`.

If you already have the manufacturer key pair, just copy `mfr_pk.pem` and
`mfr_sk.pem` into `components/ed25519/certs/` — no need to generate new ones.

## Sign a board

A signature is unique to a board's MAC, so it cannot be committed. Generate it
with the tool — manually, or automatically.

**Manual** (explicit MAC or deviceId):

```powershell
.\tools\sign_mac.ps1 -Mac D8:85:AC:CB:91:44
```

**Automatic** (finds the connected board via esptool):

```powershell
.\tools\generate_device_signature.ps1
```

Both write `components/ed25519/certs/device_signature.h` (+ the raw
`device_signature.bin`). The committed `device_signature.h.example` is only a
template — it shows the format and is never compiled.

### Re-sign / update the signature

`device_signature.h` is per-board: a firmware signed for one board fails on
another (the check prints `[ALERT ED25519]`). Re-sign with the target board's MAC
(or deviceId) and rebuild:

```powershell
.\tools\sign_mac.ps1 -Mac <MAC or deviceId>
idf.py build
```

`deviceId` is the MAC as a little-endian uint64 — the value the board prints as
`local deviceId: ...`.

## API

```cpp
namespace ed25519API
{
    constexpr std::size_t mSignatureSize = 64;

    // Verify a signature over deviceId (MAC as uint64).
    Ed25519Result verify(uint64_t deviceId, const uint8_t *signature);

    // Read the manufacturer signature baked into this firmware.
    Ed25519Result signature(uint8_t out[mSignatureSize]);
}
```

Returns `Ed25519Result`: `Ok`, `BadArgument`, `SignatureMissing`, `SignatureInvalid`.

## Use as a component

In another ESP-IDF project (the component is self-contained, so it also works
as a git dependency via the IDF component manager):

```cmake
set(EXTRA_COMPONENT_DIRS "<path>/Ed25519/components")
```

and add `REQUIRES ed25519` to the consuming component.

## Build

```powershell
# 1. Keys (once): put mfr_pk.pem + mfr_sk.pem into components/ed25519/certs/.
.\tools\gen_keys.ps1

# 2. Sign this board -> components/ed25519/certs/device_signature.h.
.\tools\sign_mac.ps1 -Mac D8:85:AC:CB:91:44

# 3. Build and flash.
idf.py set-target esp32s3
idf.py build
idf.py -p COMx flash monitor
```

If PowerShell blocks the scripts, run them with
`powershell -ExecutionPolicy Bypass -File .\tools\gen_keys.ps1`.

Without the keys or the signature the build stops with a bilingual (EN/RU)
message.

## License

MIT — see [LICENSE](LICENSE).
