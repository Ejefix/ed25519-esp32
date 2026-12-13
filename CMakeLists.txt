cmake_minimum_required(VERSION 3.16)

# Отдельный проект Ed25519: прямая прошивка через свой main/.
# Библиотека лежит в components/ed25519/ (её же подключают другие прошивки).
#
# Состав:
#   certs/                 — ключи производителя (в git их нет, кладутся вручную)
#   main/                  — приложение (app_main, демо)
#   components/ed25519/    — компонент: C++-фасад + ManufacturerSignature + TweetNaCl

set(_certs_dir "${CMAKE_CURRENT_LIST_DIR}/certs")

# Ключи и подпись нужны для сборки. Если их нет — говорим об этом понятно,
# по-английски и по-русски, вместо непонятной ошибки компилятора.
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
