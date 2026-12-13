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

# manufacturer_key.h is generated from certs/mfr_pk.pem (the header is not in git).
# So the public key lives only in certs/, not in the sources.
idf_build_get_property(_python PYTHON)

set(_pubkey_pem "${CMAKE_CURRENT_LIST_DIR}/../../certs/mfr_pk.pem")
set(_pubkey_header "${CMAKE_CURRENT_LIST_DIR}/include/manufacturer_key.h")
set(_embed_script "${CMAKE_CURRENT_LIST_DIR}/../../tools/embed_pubkey.py")

if(EXISTS "${_pubkey_pem}")
    add_custom_command(
        OUTPUT "${_pubkey_header}"
        COMMAND "${_python}" "${_embed_script}" "${_pubkey_pem}" "${_pubkey_header}"
        DEPENDS "${_pubkey_pem}" "${_embed_script}"
        COMMENT "Generating manufacturer_key.h from certs/mfr_pk.pem"
        VERBATIM
    )

    add_custom_target(generate_manufacturer_key DEPENDS "${_pubkey_header}")
    add_dependencies(${COMPONENT_LIB} generate_manufacturer_key)
endif()
