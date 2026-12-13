# ---------------------------------------------------------------------------
# Two per-deployment inputs are NEVER stored in git. The component does not
# look for them anywhere outside the project: it REQUIRES them inside the
# project that is being built, at a fixed place relative to that project —
# no matter where the project was downloaded to:
#
#     <project>/certs/mfr_pk.pem          manufacturer PUBLIC key
#     <project>/certs/device_signature.h  this board's signature
#
# <project> is the project directory (CMAKE_SOURCE_DIR), so there is no
# absolute path anywhere and moving the project to another disk changes
# nothing. manufacturer_key.h is generated into the component itself.
#
# Optional overrides (plain variables, not cached, so they never go stale):
#     ED25519_PUBKEY_PEM           - full path to mfr_pk.pem
#     ED25519_DEVICE_SIGNATURE_DIR - directory holding device_signature.h
# ---------------------------------------------------------------------------
set(_project_certs "${CMAKE_SOURCE_DIR}/certs")

set(_pubkey_pem "${ED25519_PUBKEY_PEM}")
if(NOT _pubkey_pem)
    set(_pubkey_pem "${_project_certs}/mfr_pk.pem")
endif()

set(_sig_dir "${ED25519_DEVICE_SIGNATURE_DIR}")
if(NOT _sig_dir)
    set(_sig_dir "${_project_certs}")
endif()

set(_include_dirs "include" "third_party/tweetnacl")

if(EXISTS "${_sig_dir}/device_signature.h")
    # The project signature must win over any stale copy inside the component.
    list(INSERT _include_dirs 0 "${_sig_dir}")
endif()

idf_component_register(
    SRCS
        "src/ed25519.cpp"
        "src/manufacturer_signature.cpp"
        "third_party/tweetnacl/tweetnacl.c"
        "third_party/tweetnacl/randombytes.c"
    INCLUDE_DIRS
        ${_include_dirs}
    PRIV_REQUIRES
        esp_hw_support
)

# TweetNaCl is third-party code (public domain): build it without warnings.
set_source_files_properties("third_party/tweetnacl/tweetnacl.c"
    PROPERTIES COMPILE_OPTIONS "-w")

if(NOT EXISTS "${_pubkey_pem}")
    message(FATAL_ERROR
        "\n[EN] Manufacturer PUBLIC key is missing.\n"
        "     Put it here: ${_project_certs}/mfr_pk.pem\n"
        "     (the keys are never in git; this path is inside the project,\n"
        "      so it works wherever the project was downloaded to)\n"
        "\n[RU] Нет ОТКРЫТОГО ключа производителя.\n"
        "     Положите его сюда: ${_project_certs}/mfr_pk.pem\n"
        "     (ключи не хранятся в git; путь внутри проекта, поэтому годится\n"
        "      для любого места, куда проект скачали)\n")
endif()

if(NOT EXISTS "${_sig_dir}/device_signature.h")
    message(FATAL_ERROR
        "\n[EN] This board's signature is missing.\n"
        "     Put it here: ${_sig_dir}/device_signature.h\n"
        "     (generate it with the signing tool for the MAC of your board)\n"
        "\n[RU] Нет подписи этой платы.\n"
        "     Положите её сюда: ${_sig_dir}/device_signature.h\n"
        "     (сгенерируйте подписывающим инструментом по MAC вашей платы)\n")
endif()

set(_pubkey_header "${CMAKE_CURRENT_LIST_DIR}/include/manufacturer_key.h")
set(_embed_script "${CMAKE_CURRENT_LIST_DIR}/tools/embed_pubkey.py")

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
