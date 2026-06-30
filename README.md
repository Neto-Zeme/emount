# Sony E-Mount Smart Adapter — Praktica B-Mount (Carl Zeiss Jena / Pentacon)

[![Project Status: Active WIP](https://img.shields.io/badge/status-WIP-yellow)](.github/ROADMAP.md)

A smart lens adapter that bridges **Praktica B-Mount lenses** (Carl Zeiss Jena, Pentacon) to Sony **E-Mount cameras** (primary target: Sony α7 III), with full automatic EXIF metadata injection via the E-Mount serial protocol.

## Goals

- Physical mount conversion: Praktica B → Sony E-Mount
- Auto-identify attached lens via **NFC tag** embedded in the lens ring
- Read current aperture setting via **analog voltage** from Praktica B contact pins
- Report all data to the camera via **native E-Mount serial protocol** (SPI-like bus)
- Zero button presses — metadata is injected natively on every shot
- Enable correct **Sony IBIS** operation (requires accurate focal length reporting)

## Key Features

| Feature | Mechanism |
|---|---|
| Lens identification | NFC tag in lens ring, reader in adapter |
| Aperture readout | ADC on Praktica B analog pin (0–Vcc → f/1.4–f/22) |
| Camera communication | E-Mount serial protocol (SPI-like, lens emulation) |
| MCU | RP2040 (PIO for deterministic timing) or STM32G4 |
| Power source | E-Mount VBAT (3.3 V, supplied by camera) |

## Repository Structure

```
├── .github/          # Project management, workflows, issue templates
├── src/
│   ├── firmware/     # MCU firmware (C/C++, pico-sdk or STM32 HAL)
│   └── tools/        # Host-side tools (lens profile editor, firmware flasher)
├── hardware/
│   ├── schematics/   # KiCad / EasyEDA schematics
│   ├── pcb/          # PCB layout files
│   ├── bom/          # Bill of Materials
│   └── docs/         # Pinout diagrams, mechanical drawings
├── docs/
│   ├── protocols/    # E-Mount & A-Mount protocol reverse-engineering notes
│   ├── lens-data/    # Praktica B mount & Carl Zeiss Jena lens specifications
│   └── research/     # Feasibility studies, alternative approaches
└── 3rdparty/         # Git submodules for external reference projects
```

## Getting Started

See [.github/PROJECT.md](.github/PROJECT.md) for the full project plan and current status.  
See [.github/ROADMAP.md](.github/ROADMAP.md) for phased development plan.

## Contributing / Git Workflow

This project uses **Git Flow**:

- `main` — stable, tagged releases
- `develop` — integration branch (PRs merge here)
- `feature/<name>` — individual features / research spikes
- `release/<version>` — release preparation
- `hotfix/<name>` — emergency fixes on main

## License

TBD — likely CERN OHL v2 (hardware) + MIT (software)
