# Schematics

KiCad schematic files will be placed here in Phase 5.

## Planned Schematic Modules

- `emount-adapter-main.kicad_sch` — Top-level schematic
- `mcu-rp2040.kicad_sch` — RP2040 minimal design (crystal, decoupling, SWD)
- `nfc-reader.kicad_sch` — PN532 or ST25DV I2C interface
- `emount-interface.kicad_sch` — Level protection + E-Mount connector
- `praktica-b-interface.kicad_sch` — Aperture ADC + protection
- `power.kicad_sch` — 3.3 V regulation, bulk decoupling

## Design Rules

- Supply voltage: 3.3 V (from E-Mount VBAT)
- No 5 V components on signal paths (camera bus is 3.3 V CMOS)
- ESD protection on all external-facing pins (E-Mount + Praktica B contacts)
- Max PCB height above mounting surface: TBD (depends on adapter body cavity)
- Target PCB size: ring segment or small rectangular < 25 × 30 mm
