# Development Roadmap

## Phase 0 — Research & Protocol Capture *(current)*

**Goal**: Gather all information needed to write firmware without guessing.

- [ ] **E-Mount protocol capture**: attach a known Sony lens + logic analyzer
      (Saleae Logic or similar), capture LCLK/DATA/RDY traffic during power-on,
      lens query, aperture change, and shutter press sequences
- [ ] **Measure Praktica B pin voltages**: across f-stop range for each target lens
      (CZJ 50/1.8, CZJ 35/2.4, Pentacon 135/2.8, etc.)
- [ ] **NFC mechanical study**: measure inner diameter of candidate adapter body at
      the Praktica B end; confirm NTAG213 round coil (40 mm OD) fits
- [ ] **Power budget measurement**: measure current draw profile of a7 III lens bus
      at idle and during query
- [ ] **Review 3rdparty protocol reference material** (see `3rdparty/`)

**Exit criteria**: Protocol byte-level transactions documented, voltages measured,
mechanical feasibility confirmed.

---

## Phase 1 — MCU Bring-Up & E-Mount Emulation Skeleton

**Goal**: Camera recognizes the adapter as a valid (if minimal) lens.

- [ ] Select and order MCU development board (RP2040-based or STM32G4 Nucleo)
- [ ] Wire MCU to E-Mount test contacts on bench (not in adapter body yet)
- [ ] Implement PIO program for E-Mount bus (LCLK slave, bidirectional DATA)
- [ ] Respond to camera power-on query with hardcoded lens descriptor
- [ ] Verify camera shows lens name in viewfinder
- [ ] Verify EXIF in captured image contains correct lens name

**Exit criteria**: Camera boots with adapter, lens name visible, EXIF correct.

---

## Phase 2 — Aperture Readout

**Goal**: Aperture value from Praktica B pin correctly reported to camera.

- [ ] Implement ADC read on aperture pin
- [ ] Build voltage-to-f-stop lookup table / linear mapping
- [ ] Validate with target lenses (CZJ 50/1.8, 35/2.4, Pentacon 135/2.8)
- [ ] Report live aperture value in E-Mount protocol response
- [ ] Verify EXIF aperture in captured images

**Exit criteria**: EXIF FNumber matches physically set aperture on lens.

---

## Phase 3 — NFC Lens Identification

**Goal**: Lens name and focal length read from NFC tag on mount.

- [ ] Design and wind/order round NFC coil for adapter (40–44 mm OD)
- [ ] Program NTAG213 tags with NDEF records for each lens
- [ ] Implement PN532 or ST25DV I2C driver on MCU
- [ ] On power-on: read NFC tag, load lens profile (name, FL, aperture range)
- [ ] Handle "no tag found" gracefully (fallback to generic profile)
- [ ] Validate with multiple lenses

**Exit criteria**: Swapping lenses (each with NFC tag) auto-updates EXIF lens name
and focal length correctly.

---

## Phase 4 — Lens Profile Management

**Goal**: User can add/edit lens profiles without recompiling firmware.

- [ ] Define lens profile data structure (binary, in MCU flash)
- [ ] Implement USB CDC serial interface for profile management
- [ ] Write host-side CLI tool (`src/tools/profile-manager/`)
- [ ] Document NDEF tag format
- [ ] Test round-trip: edit profile → flash → verify EXIF

**Exit criteria**: New lens can be added without touching firmware source.

---

## Phase 5 — Hardware Integration (Prototype PCB)

**Goal**: All electronics fit inside or alongside a modified adapter body.

- [ ] Finalize schematic in KiCad (`hardware/schematics/`)
- [ ] Design PCB: ring-shaped or arc-segment form factor
- [ ] Order PCB (JLCPCB / OSHPark)
- [ ] Assemble and test in bench form first
- [ ] Integrate into adapter body (modified commercial or 3D-printed)
- [ ] Validate mechanical clearance (flange distance must be maintained exactly)

**Exit criteria**: Electronics assembled and functional inside adapter body.

---

## Phase 6 — Field Testing & Calibration

**Goal**: Reliable operation across all target lenses in real shooting conditions.

- [ ] Test all target lenses
- [ ] Calibrate aperture lookup tables per lens
- [ ] Test hot/cold temperature range
- [ ] Validate NFC read reliability at different orientations
- [ ] Long-duration power-on stability test
- [ ] Test camera firmware update compatibility

**Exit criteria**: 100+ shots across all lenses, EXIF correct, no lockups.

---

## Phase 7 — PCB v1.0 & Documentation

**Goal**: Clean, documented, reproducible hardware design.

- [ ] Finalize PCB v1.0 with all Phase 6 fixes applied
- [ ] Write assembly guide
- [ ] Publish BOM with distributor part numbers
- [ ] Release firmware v1.0
- [ ] Write user manual

---

## Deferred / Stretch Goals

- **OTA firmware update via NFC** (write firmware pages via phone app)
- **Bluetooth companion app** for real-time aperture display / lens profile editor
- **Support for M42 mount lenses** (also common with Zeiss Jena glass)
- **Auto-detect lens without NFC** (pattern-match aperture curve)
