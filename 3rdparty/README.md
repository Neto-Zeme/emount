# Third-Party Dependencies & Reference Projects

This directory contains git submodules for external reference implementations
and libraries used by this project.

## Planned Submodules

| Path | Repository | Purpose | Status |
|---|---|---|---|
| `pico-sdk` | `https://github.com/raspberrypi/pico-sdk` | RP2040 SDK | ⬜ Not added yet |
| `emount-protocol-ref` | TBD — see below | E-Mount protocol reference | 🔍 Searching |

## Adding Submodules

```bash
# pico-sdk (will be needed in Phase 1)
git submodule add https://github.com/raspberrypi/pico-sdk 3rdparty/pico-sdk
git submodule update --init --recursive 3rdparty/pico-sdk

# E-Mount reference (add URL once verified):
# git submodule add <URL> 3rdparty/emount-protocol-ref
```

## E-Mount Protocol Reference — Search Notes

> ⚠️ No single authoritative open-source E-Mount protocol implementation has been
> verified as of project start. The following leads should be investigated:

1. **Logic analyzer capture first** (Phase 0): Before relying on any third-party
   implementation, capture actual camera↔lens traffic with a Saleae Logic or
   DSLogic to have ground truth.

2. **Community implementations to evaluate**:
   - Search GitHub for: `sony e-mount spi lens emulator firmware`
   - Search GitHub for: `emount protocol arduino stm32 rp2040`
   - Check Hackaday.io projects: search "sony e-mount"
   - Check DPReview Adapted Lens Talk forum for linked GitHub repos

3. **Commercial adapter analysis**:
   - Techart Pro TZE-01 PCB teardowns (see iFixit-style teardown blogs)
   - Sigma MC-11 protocol captures shared by community members

4. **Once a verified repo is found**:
   - Confirm it works on a7 III (generation matters — protocol has minor revisions)
   - Add as submodule
   - Update the table above
   - Open a Research Finding issue with link and notes

## License Notes

All submodules must be compatible with the project's intended license
(CERN OHL v2 for hardware, MIT for software). Verify before adding.
