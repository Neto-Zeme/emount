# E-Mount Contact Pinout & Electrical Spec

## Physical Layout (Camera Body, Front View)

```
         ┌────────────────────────────────┐
         │         Sony E-Mount           │
         │     (camera body, front)       │
         │                                │
         │    ●  ●  ●  ●  ●              │
         │    1  2  3  4  5              │
         │                                │
         │    ●  ●  ●  ●  ●              │
         │    6  7  8  9  10             │
         │                                │
         └────────────────────────────────┘
```

> ⚠️ Contact numbering and exact positions vary between sources.
> Verify against physical measurements or teardown references.

## Contact Functions (Community-Documented, ⚠️ verify)

| Contact | Name | Level | Function |
|---|---|---|---|
| 1 | VBAT | 3.3 V | Lens power supply |
| 2 | GND | 0 V | Ground |
| 3 | GND | 0 V | Ground |
| 4 | LCLK | 3.3 V logic | SPI clock, camera drives |
| 5 | DATA | 3.3 V logic | SPI data, bidirectional |
| 6 | RDY | 3.3 V logic | Lens ready/data valid (lens drives) |
| 7 | VDD | 3.3 V | Secondary power (may be same as VBAT) |
| 8 | — | — | TBD — possibly CS or secondary signal |
| 9 | — | — | TBD |
| 10 | — | — | TBD |

## Electrical Characteristics (⚠️ to be measured)

| Parameter | Value | Source |
|---|---|---|
| VBAT voltage | 3.3 V | Community consensus |
| Max lens current | ~200 mA | Estimated (Sony does not publish) |
| LCLK frequency | ~1 MHz | Community capture |
| Logic levels | 3.3 V CMOS | Inferred from VBAT |
| DATA pull-up | Internal to camera | Assumed |

## Power Budget Analysis

Our adapter target:

| Component | Active | Idle | Notes |
|---|---|---|---|
| RP2040 @ 48 MHz | ~15 mA | ~2 mA | Reduced clock during idle poll |
| PN532 NFC (active scan) | ~150 mA | 1 mA | Scan only at power-on |
| PN532 NFC (standby) | 1 mA | 1 mA | Standby after initial read |
| ADC + divider | ~0.5 mA | 0.5 mA | |
| Misc passives, regulator | ~1 mA | 1 mA | |
| **Total (scan phase)** | **~168 mA** | — | ⚠️ May exceed camera budget |
| **Total (operating)** | **~18 mA** | ~5 mA | After NFC read complete |

### Mitigation for NFC Power Peak
- Use **ST25DV04K** instead of PN532: RF frontend is power-gated, I2C host
  interface draws < 5 mA, NFC tag stores data passively
- Or: cap NFC scan time to 500 ms, then cut power to PN532 via GPIO-controlled MOSFET

## Notes for PCB Design

- Decouple VBAT at adapter with 10 µF + 100 nF ceramic caps
- RP2040 power input via 3.3 V LDO from VBAT (if LDO not built into module)
  or direct if using 3.3 V module (Pico has onboard SMPS from 5 V — use RP2040
  bare chip or a 3.3 V direct module)
- ESD protection on LCLK, DATA, RDY pins (e.g., PRTR5V0U2X)
- Keep DATA line < 5 cm, avoid parallel runs with LCLK to minimize crosstalk
