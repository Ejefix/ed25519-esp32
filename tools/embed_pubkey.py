#!/usr/bin/env python3
"""Generate manufacturer_key.h from an Ed25519 public key in PEM format.

Usage: embed_pubkey.py <certs/mfr_pk.pem> <manufacturer_key.h>

The PEM body is the SubjectPublicKeyInfo DER:
    302a300506032b6570032100  +  32-byte Ed25519 public key
"""

import base64
import sys

SPKI_PREFIX = bytes.fromhex("302a300506032b6570032100")


def main() -> int:
    if len(sys.argv) != 3:
        print("usage: embed_pubkey.py <pubkey.pem> <manufacturer_key.h>", file=sys.stderr)
        return 1

    pem_path, out_path = sys.argv[1], sys.argv[2]

    text = open(pem_path, encoding="utf-8").read()
    body = "".join(line.strip() for line in text.splitlines() if not line.startswith("-----"))
    der = base64.b64decode(body)

    if len(der) != len(SPKI_PREFIX) + 32 or der[: len(SPKI_PREFIX)] != SPKI_PREFIX:
        print(f"unexpected Ed25519 SPKI (len {len(der)})", file=sys.stderr)
        return 1

    key = der[len(SPKI_PREFIX):]
    rows = []
    for i in range(0, len(key), 8):
        rows.append("    " + ", ".join(f"0x{b:02x}" for b in key[i:i + 8]) + ",")

    header = "\n".join(
        [
            "#pragma once",
            "#include <cstdint>",
            "",
            "/*",
            " * Публичный ключ производителя Ed25519 (32 байта).",
            " * SPKI DER = 302a300506032b6570032100 + 32 байта ключа.",
            " * Сгенерирован из certs/mfr_pk.pem — вручную не редактировать.",
            " */",
            "static const uint8_t kManufacturerPublicKey[32] = {",
            *rows,
            "};",
            "",
        ]
    )

    open(out_path, "w", encoding="utf-8", newline="\n").write(header)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
