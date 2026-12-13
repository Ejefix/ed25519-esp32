cmake_minimum_required(VERSION 3.16)

# Standalone Ed25519 project: flash directly through its own main/.
# The library lives in components/ed25519/ and can be required by other firmware.
#
# Layout:
#   certs/                 - manufacturer keys (not in git, placed manually)
#   main/                  - application (app_main, demo)
#   components/ed25519/    - component: C++ facade + ManufacturerSignature + TweetNaCl

set(_certs_dir "${CMAKE_CURRENT_LIST_DIR}/certs")

# Keys and signature are required for the build. If they are missing, say so
# clearly (English and Russian) instead of an obscure compiler error.
set(_missing "")
if(NOT EXISTS "${_certs_dir}/mfr_pk.pem")
    list(APPEND _missing "certs/mfr_pk.pem")
endif()
if(NOT EXISTS "${_certs_dir}/mfr_sk.pem")
    list(APPEND _missing "certs/mfr_sk.pem")
endif()
if(NOT EXISTS "${CMAKE_CURRENT_LIST_DIR}/components/ed25519/include/device_signature.h")
    list(APPEND _missing "certs/device_signature.h (signed board)")
endif()

if(_missing)
    string(REPLACE ";" "\n  - " _missing_text "${_missing}")
    message(FATAL_ERROR
        "\n"
        "[EN] Manufacturer keys are missing from the 'certs' folder:\n"
        "  - ${_missing_text}\n"
        "\n"
        "     Put two Ed25519 keys there:\n"
        "       certs/mfr_pk.pem  - manufacturer PUBLIC  key (BEGIN PUBLIC KEY)\n"
        "       certs/mfr_sk.pem  - manufacturer PRIVATE key (BEGIN PRIVATE KEY)\n"
        "     Then sign the board (writes device_signature.h):\n"
        "       tools\\sign_mac.ps1 -Mac <MAC>\n"
        "\n"
        "[RU] В папке 'certs' нет ключей производителя:\n"
        "  - ${_missing_text}\n"
        "\n"
        "     Положите туда два ключа Ed25519:\n"
        "       certs/mfr_pk.pem  - ОТКРЫТЫЙ ключ производителя (BEGIN PUBLIC KEY)\n"
        "       certs/mfr_sk.pem  - ЗАКРЫТЫЙ ключ производителя (BEGIN PRIVATE KEY)\n"
        "     Затем подпишите плату (создаст device_signature.h):\n"
        "       tools\\sign_mac.ps1 -Mac <MAC>\n"
        "\n"
        "     Подробнее: certs/README.md\n"
        "\n"
    )
endif()

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(Ed25519)
