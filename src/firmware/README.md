# Firmware Source

Firmware for the adapter MCU (RP2040).

## Directory Structure (to be created in Phase 1)

```
firmware/
├── CMakeLists.txt
├── emount-adapter/          # Main adapter firmware
│   ├── CMakeLists.txt
│   ├── main.c
│   ├── emount/              # E-Mount protocol layer
│   │   ├── emount.c/.h      # High-level lens emulation
│   │   ├── emount_pio.pio   # PIO program for SPI-like bus
│   │   └── lens_descriptor.h
│   ├── nfc/                 # NFC reader driver (PN532 or ST25DV)
│   │   ├── nfc.c/.h
│   │   └── ndef_parser.c/.h
│   ├── aperture/            # ADC + f-stop lookup
│   │   ├── aperture.c/.h
│   │   └── lut.c/.h
│   └── profile/             # Lens profile storage (flash)
│       ├── profile.c/.h
│       └── profile_store.c/.h
└── bootloader/              # Custom bootloader (Phase 4+, OTA via NFC)
    └── (future)
```

## Build Requirements

- CMake >= 3.28
- arm-none-eabi-gcc >= 13
- pico-sdk (submodule at `3rdparty/pico-sdk`)

## Build Instructions (Phase 1+)

```bash
# Initialize submodules first
git submodule update --init --recursive

# Configure
cmake -S src/firmware -B build/firmware \
  -DPICO_SDK_PATH=3rdparty/pico-sdk \
  -DCMAKE_BUILD_TYPE=Release

# Build
cmake --build build/firmware --parallel

# Flash (picotool or openocd via SWD)
picotool load build/firmware/emount-adapter/emount-adapter.uf2
```

## Coding Conventions

- C17 standard (`-std=gnu17`)
- clang-format, style: LLVM with 4-space indent (`.clang-format` in repo root)
- No dynamic memory allocation after init
- All E-Mount ISR/PIO handlers: no blocking calls, no heap
- Core 0: E-Mount bus communication (PIO + DMA)
- Core 1: NFC, ADC sampling, profile management, USB CDC
