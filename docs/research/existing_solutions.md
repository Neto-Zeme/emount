# Existing Solutions & Alternative Approaches

## Option A: Direct E-Mount Lens Emulation (Selected Approach)

**Description**: MCU in the adapter emulates a native Sony E-Mount lens by
responding to the camera's SPI-like protocol directly.

**Pros**:
- Minimal mechanical footprint (no intermediary adapter)
- No extra cost beyond the MCU + NFC reader
- Immediate, zero-latency data delivery on lens mount
- Correct IBIS operation

**Cons**:
- Protocol is not officially documented; relies on community reverse engineering
- Timing requirements are strict (~few µs response window)
- Risk of camera firmware updates breaking compatibility (low in practice)

**Verdict**: ✅ Primary approach. RP2040 PIO makes timing non-issue.

---

## Option B: A-Mount Intermediary (LA-EA4/LA-EA5 + Custom A-Mount Emulator)

**Description**: Build a Praktica B → A-Mount smart adapter, then use a commercial
Sony LA-EA4 or LA-EA5 to bridge A-Mount → E-Mount. The Sony LA-EA4 has its own
MCU performing exactly the A→E translation.

**Pros**:
- A-Mount protocol is somewhat better documented (Minolta heritage, longer history)
- LA-EA4 handles E-Mount side entirely
- Sony officially supports this pathway

**Cons**:
- Requires buying a LA-EA4 ($150–250) in addition to our adapter
- Two-adapter stack: significantly more bulk, longer flange distance, alignment issues
- LA-EA4 flange distance math: Praktica B back focus ≠ A-Mount back focus exactly
- Adds ~40 mm to total length

**Verdict**: ❌ Too bulky and expensive. Only viable as a quick prototype to test
the EXIF injection concept before E-Mount emulation firmware is ready.

---

## Option C: Sony Bluetooth Remote SDK / USB SDK

**Description**: Sony offers an official SDK for communicating with cameras over
Bluetooth (Camera Remote SDK) and USB.

**Pros**:
- Official, documented API
- Can set any EXIF field programmatically
- No protocol reverse engineering needed

**Cons**:
- USB requires a physical USB connector — too large for an adapter body
- Bluetooth pairing takes 3–10 seconds; not practical for a lens attachment
- SDK designed for remote shutter/settings control, not lens metadata injection
- Requires keeping a separate Bluetooth device powered and paired

**Verdict**: ❌ Not suitable for this use case. Mentioned for completeness.

---

## Option D: Post-Processing EXIF Injection (Software Only)

**Description**: Accept that EXIF will be incomplete in-camera; inject correct
lens data via desktop software (ExifTool) after import.

**Pros**:
- Zero hardware required
- Trivial to implement per-shooting-session

**Cons**:
- No in-camera IBIS optimization (requires correct focal length at shoot time)
- Manual step required after every shoot
- Cannot inject per-shot aperture (only fixed values)
- User experience is poor; defeats the purpose

**Verdict**: ❌ Not a real solution; useful as a temporary workaround during
Phase 0 testing before firmware is ready.

---

## Option E: Modified Commercial Smart Adapter

**Description**: Purchase an existing "smart" adapter for a different mount pair
(e.g., Techart Pro for Leica M, or Viltrox EF-E II for Canon EF) and hack the
firmware to respond with Praktica B lens data.

**Pros**:
- Hardware is already miniaturized and production-quality
- E-Mount protocol emulation is already working

**Cons**:
- Wrong physical mount — mechanical modification required
- Firmware is typically locked/encrypted
- No access to Praktica B aperture pins
- No NFC reader present

**Verdict**: ❌ Not practical. Could be interesting for protocol analysis (use
as a reference to capture E-Mount traffic from a known-working adapter).

---

## Protocol Documentation Quality Assessment

The community reverse engineering of the E-Mount protocol is **sufficient for
this project**. Evidence:

1. Multiple hobbyist projects have successfully emulated E-Mount lenses on Arduino
   and STM32 platforms (with basic lens info reporting)
2. Commercial adapters (Techart Pro, Sigma MC-11) work reliably on all Sony bodies
   including a7 III — the underlying protocol is stable
3. The key transactions needed (power-on handshake, lens descriptor, periodic poll,
   aperture update) have all been observed and partially decoded

The main gaps are:
- Exact byte-level encoding for some fields (aperture, focus distance)
- Timing margins (safe vs. required response window)
- Behavior on edge cases (lens unrecognized, capability mismatch)

These gaps are filled by **one logic analyzer session** (Phase 0 exit criteria).

---

## Recommended Protocol Reference Projects

> When verified GitHub repos are found, add them as git submodules in `3rdparty/`.
> See `3rdparty/README.md` for current submodule status.

Known community resources to search:
- DPReview Adapted Lens Talk forum threads on E-Mount electronics
- sonyalpharumors.com community reverse engineering posts
- Hackaday.io projects tagged "sony-emount" or "lens-emulator"
- GitHub searches: "e-mount lens emulator", "sony emount spi protocol"
