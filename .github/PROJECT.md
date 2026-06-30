# Project Overview: Praktica B → Sony E-Mount Smart Adapter

## Summary

A **microcontroller-based smart lens adapter** converting Praktica B-Mount lenses
(Carl Zeiss Jena, Pentacon) to Sony E-Mount cameras. The adapter emulates a native
Sony E-Mount lens to the camera, injecting correct EXIF data (lens name, focal
length, aperture) automatically on every shutter press — with no post-processing
and no user interaction beyond attaching the lens.

## Problem Statement

Existing Praktica B → Sony E-Mount adapters are "dumb" — they are purely mechanical
with no electronics. The camera cannot determine lens identity, focal length, or
aperture, so EXIF metadata is either missing or incorrect, and Sony's IBIS cannot
compensate optimally without knowing the focal length.

## Architecture

```
┌─────────────────────────────────────────────────────┐
│                  ADAPTER BODY                        │
│                                                      │
│  ┌───────────────────┐     ┌─────────────────────┐  │
│  │  PRAKTICA B SIDE  │     │   E-MOUNT SIDE      │  │
│  │                   │     │                     │  │
│  │  Mech. mount      │     │  Mech. mount        │  │
│  │  Pin 1: GND       │     │  VBAT (3.3 V) ─────────────┐
│  │  Pin 2: Aperture  │──ADC│  GND           │    │  │   │
│  │  Pin 3: Lens det. │──IO │  LCLK ──────── PIO  │  │   │
│  │                   │     │  DATA ──────── PIO  │  │   │
│  │  NFC coil (round) │──I2C│  RDY  ──────── GPIO │  │   │
│  └───────────────────┘     └──────────┬──────────┘  │   │
│                                       │             │   │
│                             ┌─────────┴──────────┐  │   │
│                             │   MCU (RP2040)      │◄─────┘
│                             │   - PIO: E-Mount    │  │
│                             │   - ADC: Aperture   │  │
│                             │   - I2C/SPI: NFC    │  │
│                             │   - Flash: profiles │  │
│                             └────────────────────-┘  │
└─────────────────────────────────────────────────────┘
```

## Component Selection Rationale

### MCU: RP2040 (Raspberry Pi Pico / custom)
- **PIO state machines** handle the E-Mount SPI-like protocol with sub-microsecond
  determinism, independent of the Cortex-M0+ CPU
- Dual-core: Core 0 runs lens emulation; Core 1 handles NFC, ADC, profile management
- 3.3 V native — no level shifting needed for E-Mount bus
- Very small packages available (RP2040 bare die: 7×7 mm QFN56)
- Well-known to the user (Teensy background translates directly)
- **Alternative**: STM32G4 (better FPU, more timers, but more complex toolchain)

### NFC: PN532 (I2C mode) or ST25DV04K
- PN532: Mature, well-documented, I2C/SPI interface, ~50–150 mA active
- ST25DV04K: Ultra-low power dynamic NFC tag, single-chip (no separate MCU needed
  for the tag side), I2C host interface — **preferred for power budget**
- NFC tags in lenses: NTAG213/215 (ISO 14443A, 13.56 MHz)
  - Stores: lens name string, focal length, max aperture, min aperture, tag version
  - 144–540 bytes sufficient; NTAG213 (144 bytes NDEF) is enough

### Aperture: ADC (12-bit internal to RP2040)
- Praktica B pin 2 provides 0–Vcc analog voltage proportional to aperture
- 12-bit ADC → 4096 steps → well under 1/10-stop resolution
- Voltage divider may be needed to adapt level if Praktica supplies > 3.3 V

### Power: E-Mount VBAT (3.3 V)
- See [docs/protocols/emount_protocol.md](../docs/protocols/emount_protocol.md) for
  current budget analysis
- Total target: < 80 mA average, < 150 mA peak

## Open Questions / Risks

| # | Question | Risk | Status |
|---|---|---|---|
| 1 | Exact E-Mount timing windows | HIGH | Research phase |
| 2 | Praktica B aperture pin voltage range | MEDIUM | Needs measurement |
| 3 | NFC coil geometry inside adapter ring | MEDIUM | Needs mechanical study |
| 4 | Camera firmware updates breaking emulation | LOW | Monitor |
| 5 | Power budget with PN532 active | MEDIUM | May require ST25DV |
| 6 | Wire length inside adapter body | LOW | < 5 cm, negligible at 1 MHz |
| 7 | Thermal management in sealed adapter | LOW | MCU dissipates < 200 mW |

## Further Considerations

### Firmware Update Path
The adapter will be sealed in use. Options:
- **USB-C port** on the adapter edge (for bench use, not field)
- **NFC-based OTA**: Write firmware pages via NFC to the ST25DV from a phone app —
  requires a custom bootloader on the MCU

### Lens Profile Database
Each lens tag stores identity; the MCU flash holds a lookup table mapping NFC UID
or NDEF name → focal length, aperture range, lens name string for EXIF.
Profiles can be updated via host tool over USB.

### IBIS Benefit
Reporting accurate focal length to the a7 III enables the 5-axis IBIS to select
the correct compensation algorithm — a tangible image quality benefit.

### Focus Distance
Praktica B has no electronic focus coupling. Return a fixed value (e.g., 3.0 m) or
0xFFFF (infinity/unknown) depending on what the camera accepts gracefully.

### Mechanical Approach
Two options under evaluation:
1. **Modified commercial adapter** — buy an existing dumb adapter, drill/mill a
   cavity for the PCB, run wires to E-Mount contacts and Praktica B pins.
   Lower cost, faster prototype, less machining.
2. **Custom designed adapter** — full PCB-integrated adapter body (3D-printed
   shell + custom PCB). Cleaner but requires more design effort.

See [hardware/docs/](../hardware/docs/) for mechanical constraints.

## Current Status

- [x] Project repository created
- [x] Architecture defined
- [ ] E-Mount protocol capture (need logic analyzer session)
- [ ] Praktica B pin voltage measurement
- [ ] MCU prototype board selection
- [ ] NFC coil feasibility test
- [ ] First firmware prototype (bare E-Mount emulation)

---
*Last updated: 2026-06-30*
