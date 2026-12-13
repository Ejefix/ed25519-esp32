idf_component_register(
    SRCS "main.cpp"
    REQUIRES
        ed25519
        console
        esp_driver_usb_serial_jtag
        esp_hw_support
        freertos
)
