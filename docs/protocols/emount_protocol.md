# Sony E-Mount Protocol — Reverse Engineering Notes

> **Status**: Research phase. Values marked ⚠️ must be verified with a logic analyzer
> against a known Sony lens before writing firmware.

## Physical Interface

The Sony E-Mount exposes 10 electrical contacts on the camera body:

| Contact | Name | Direction | Description |
|---|---|---|---|
| 1 | VBAT | Camera → Lens | 3.3 V power supply |
| 2 | GND | — | Signal and power ground |
| 3 | GND | — | Additional ground |
| 4 | LCLK | Camera → Lens | Clock, ~1 MHz, camera is SPI master |
| 5 | DATA | Bidirectional | Serial data, half-duplex |
| 6 | RDY | Lens → Camera | Lens ready / data valid signal |
| 7 | VDD | Camera → Lens | 3.3 V (may be same rail as VBAT) |
| 8–10 | — | — | Function varies by camera generation |

> ⚠️ Exact pin numbering and function of pins 8–10 needs verification from logic
> analyzer capture. Numbers above are approximate from community documentation.

## Protocol Overview

The protocol is **SPI-like** with the camera acting as master:

- **Camera** drives LCLK continuously at ~1 MHz after lens power-on
- **Camera** initiates all transactions by driving DATA low (start condition)
- **Lens** responds within a tight window after each camera query byte
- **RDY** is asserted by the lens when it has data ready to clock out
- Communication is **half-duplex** on the DATA line

### Timing (⚠️ to be verified)

```
Camera:  LCLK _|‾|_|‾|_|‾|_|‾|_|‾|_|‾|_|‾|_|‾|_
Camera:  DATA  [CMD byte          ] [                ]
Lens:    DATA                       [RESP byte       ]
Lens:    RDY  ______________|‾‾‾‾‾‾|________________
```

- Clock frequency: **~1 MHz** (period ~1 µs)
- Lens must assert RDY within ~2–5 µs of receiving a command byte ⚠️
- Lens must clock out response bit within ~500 ns of each LCLK rising edge ⚠️

**Implication for MCU**: These timings are tight for interrupt-driven code on a
Cortex-M0+ but trivially achievable with RP2040 PIO state machines running
deterministically, or STM32 hardware SPI in slave mode.

## Transaction Types (⚠️ byte values to be confirmed)

### Power-On Sequence
1. Camera applies VBAT
2. Camera begins clocking LCLK
3. Camera sends lens initialization command
4. Lens responds with capability flags and lens descriptor
5. Camera requests full lens info (model, focal length, aperture range)
6. Camera enters idle polling mode

### Lens Info Response (key fields)
The lens descriptor block contains (approximate, ⚠️):

| Field | Size | Notes |
|---|---|---|
| Lens model ID | 2 bytes | Unique lens ID number |
| Lens name string | ~40 chars | Appears in EXIF `LensModel` tag |
| Focal length | 2 bytes | In mm, fixed or range |
| Max aperture | 1 byte | Encoded (see below) |
| Min aperture | 1 byte | Encoded |
| Capabilities flags | 2 bytes | AF, OIS, STF, etc. |

### Aperture Encoding (⚠️)
Aperture is typically encoded as:

$$f\text{-stop encoded} = \text{round}(f\text{-number} \times 10)$$

e.g., f/5.6 → 56, f/1.8 → 18

Some documentation suggests APEX encoding:
$$A_v = 2 \times \log_2(f\text{-number})$$

**Action item**: Capture aperture change sequence from a native lens to confirm encoding.

### Periodic Poll (every ~16 ms at 60 Hz)
Camera sends short status request; lens responds with:
- Current focus position (return 0 or fixed value for manual lens)
- Current aperture (update from ADC)
- OIS status (return: not supported)
- Error flags (return: none)

## Implementation Notes for RP2040 PIO

The PIO program should:
1. Wait for LCLK to go high (sync to camera clock)
2. Sample DATA on rising edge (receive camera command)
3. After last bit: assert RDY within N clock cycles
4. Drive DATA output with response byte
5. De-assert RDY

```pio
; Skeleton E-Mount SPI slave — TO BE IMPLEMENTED in Phase 1
; Clock polarity and phase: TBD from logic analyzer capture
```

## Reference Projects & Resources

- **Community reverse engineering**: Search for "Sony E-Mount protocol" on
  dpreview.com Adapted Lens Talk forum, sonyalpharumors.com
- **Techart Pro TZE-01**: Commercial Nikon G → E-Mount adapter with MCU;
  partial protocol documentation exists in community teardowns
- **Sigma MC-11**: Canon EF → E-Mount; similar emulation approach
- **3rdparty/**: See this folder for any checked-out reference implementations

## TODO

- [ ] Capture LCLK/DATA/RDY with logic analyzer on a7 III + Sony FE 28-70/3.5-5.6
- [ ] Capture power-on handshake sequence
- [ ] Capture aperture change response (stop down the lens manually)
- [ ] Capture shutter-press sequence
- [ ] Confirm pin numbering against physical mount measurements
- [ ] Determine exact command/response byte encoding
