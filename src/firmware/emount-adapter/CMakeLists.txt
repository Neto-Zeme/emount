add_executable(emount-adapter
    main.c
    emount/emount.c
    nfc/pn532.c
    nfc/ndef_parser.c
    aperture/aperture.c
    profile/profile.c
)

# Generate C header from PIO program
pico_generate_pio_header(emount-adapter
    ${CMAKE_CURRENT_SOURCE_DIR}/emount/emount_pio.pio
)

target_include_directories(emount-adapter PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(emount-adapter
    pico_stdlib
    pico_multicore
    hardware_pio
    hardware_dma
    hardware_i2c
    hardware_adc
    hardware_flash
    hardware_sync
)

# USB CDC for debug output; UART disabled (no spare pins inside adapter)
pico_enable_stdio_usb(emount-adapter  1)
pico_enable_stdio_uart(emount-adapter 0)

# Generate .uf2, .bin, .hex, .dis
pico_add_extra_outputs(emount-adapter)
