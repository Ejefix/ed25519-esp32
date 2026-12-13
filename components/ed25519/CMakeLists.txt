idf_component_register(
    SRCS
        "src/ed25519.cpp"
        "src/manufacturer_signature.cpp"
        "third_party/tweetnacl/tweetnacl.c"
        "third_party/tweetnacl/randombytes.c"
    INCLUDE_DIRS
        "include"
        "third_party/tweetnacl"
    REQUIRES
        esp_hw_support
)

# TweetNaCl — сторонний код (public domain): собираем без предупреждений.
set_source_files_properties("third_party/tweetnacl/tweetnacl.c"
    PROPERTIES COMPILE_OPTIONS "-w")
