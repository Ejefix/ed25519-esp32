idf_component_register(
    SRCS
        "src/ed25519.cpp"
        "src/manufacturer_signature.cpp"
        "third_party/tweetnacl/tweetnacl.c"
        "third_party/tweetnacl/randombytes.c"
    INCLUDE_DIRS
        "include"
        "third_party/tweetnacl"
    PRIV_REQUIRES
        esp_hw_support
)

# TweetNaCl is third-party code (public domain): build it without warnings.
set_source_files_properties("third_party/tweetnacl/tweetnacl.c"
    PROPERTIES COMPILE_OPTIONS "-w")

# ---------------------------------------------------------------------------
# manufacturer_key.h is generated from the manufacturer PUBLIC key (mfr_pk.pem).
#
# The key is not stored in git, so this component is self-contained and takes
# the key location from the consumer:
#
#     set(ED25519_PUBKEY_PEM "<path>/mfr_pk.pem" CACHE FILEPATH "")
#
# ...set before project(). If it is not set, the key of the source project is
# used (certs/ next to components/), which keeps the standalone build working.
# ---------------------------------------------------------------------------
set(_pubkey_pem "${ED25519_PUBKEY_PEM}")
if(NOT _pubkey_pem)
    set(_pubkey_pem "${CMAKE_CURRENT_LIST_DIR}/../../certs/mfr_pk.pem")
endif()

set(_pubkey_header "${CMAKE_CURRENT_LIST_DIR}/include/manufacturer_key.h")
set(_embed_script "${CMAKE_CURRENT_LIST_DIR}/tools/embed_pubkey.py")

if(NOT EXISTS "${_pubkey_pem}")
    message(FATAL_ERROR
        "[EN] Manufacturer public key not found: ${_pubkey_pem}\n"
        "     Put mfr_pk.pem there, or set ED25519_PUBKEY_PEM to its path\n"
        "     (cache variable, before project()).\n"
        "[RU] Не найден открытый ключ производителя: ${_pubkey_pem}\n"
        "     Положите mfr_pk.pem туда или задайте ED25519_PUBKEY_PEM\n"
        "     (кэш-переменная, до project()).")
endif()

idf_build_get_property(_python PYTHON)

add_custom_command(
    OUTPUT "${_pubkey_header}"
    COMMAND "${_python}" "${_embed_script}" "${_pubkey_pem}" "${_pubkey_header}"
    DEPENDS "${_pubkey_pem}" "${_embed_script}"
    COMMENT "Generating manufacturer_key.h from the manufacturer public key"
    VERBATIM
)

add_custom_target(generate_manufacturer_key DEPENDS "${_pubkey_header}")
add_dependencies(${COMPONENT_LIB} generate_manufacturer_key)
