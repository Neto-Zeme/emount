# Host Tools

PC-side utilities for the adapter.

## Planned Tools

### `profile-manager/` (Phase 4)
CLI tool to manage lens profiles stored in MCU flash.

```
Usage:
  profile-manager list                     List all profiles in MCU flash
  profile-manager add <lens.json>          Add or update a lens profile
  profile-manager remove <lens-name>       Remove a profile
  profile-manager export <file.json>       Export all profiles to JSON
  profile-manager flash-firmware <fw.uf2>  Flash firmware (via picotool)
```

Technology: Python 3.11+ with `pyserial` (USB CDC), `click` (CLI).

### `nfc-tagger/` (Phase 3)
Android/desktop app or script to write NDEF records to NTAG213 tags.

```
Usage:
  nfc-tagger write --lens "CZJ Pancolar 50/1.8 MC" --fl 50 --maxap 1.8 --minap 16
```

Technology: Python with `nfcpy` or Android NFC API.

### `aperture-calibrator/` (Phase 2)
Interactive tool to calibrate the ADC → f-stop mapping for a specific lens.
Reads live ADC values over USB CDC and builds the lookup table interactively.
