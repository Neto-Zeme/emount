# Praktica B-Mount — Electrical Interface

## Mount Overview

The **Praktica B-Mount** (introduced 1979, East Germany) is a bayonet mount with
**3 electrical contacts** on the lens side, used for coupling to the camera body.

## Contact Pinout

```
Lens rear view (contacts facing camera):

        ┌─────────────────────┐
        │   Praktica B Lens   │
        │                     │
        │   ●  ●  ●           │  ← 3 contacts
        │   1  2  3           │
        └─────────────────────┘
```

| Pin | Function | Notes |
|---|---|---|
| 1 | Ground | Signal and return path |
| 2 | Aperture (analog) | Voltage proportional to set f-stop |
| 3 | Lens present / signal | Logic level, camera detects lens attachment |

> ⚠️ Pin numbering may vary — measure and verify with specific camera body or
> service manual. The above is the commonly referenced assignment.

## Aperture Pin (Pin 2) — Voltage Mapping

The aperture ring mechanically drives a **potentiometer** inside the lens.
As the aperture ring rotates from maximum aperture (wide open) to minimum (stopped down),
pin 2 voltage increases from near 0 V to near Vcc.

### Measured Values (⚠️ TO BE MEASURED per lens)

| f-stop | Expected Voltage | Measured (CZJ 50/1.8) | Measured (CZJ 35/2.4) |
|---|---|---|---|
| f/1.4 | ~0.0 V | — | — |
| f/1.8 | ~0.2 V | — | — |
| f/2.8 | ~0.5 V | — | — |
| f/4 | ~1.0 V | — | — |
| f/5.6 | ~1.5 V | — | — |
| f/8 | ~2.0 V | — | — |
| f/11 | ~2.5 V | — | — |
| f/16 | ~3.0 V | — | — |
| f/22 | ~3.3 V | — | — |

### Important Notes
- The reference voltage (Vcc for the pot) comes from the **camera body** in the
  original Praktica B system. In our adapter, we supply Vcc from the MCU (3.3 V).
- The pot internal resistance is typically **~1–5 kΩ** total — verify to ensure
  the MCU ADC input impedance doesn't load it down (use a unity-gain buffer if needed)
- Some lenses may use a **non-linear** (logarithmic) pot — verify with measurements
  across multiple aperture steps

## Lens Present (Pin 3)

In original Praktica B cameras: pin 3 signals that the lens is mounted.
In our adapter: can be used as a **lens-attached** signal or tied to 3.3 V with
a pull-up if unused.

## ADC Implementation Notes

```c
// RP2040 — 12-bit ADC (0–4095 for 0–3.3 V)
// Map ADC value to f-number via lookup table
// 
// Example: linear mapping (verify with actual measurements)
// adc_val  f_number
//    0      1.4  (or 1.8 for CZJ 50/1.8)
//  4095     22.0

static const uint16_t aperture_lut[] = {
    // { adc_threshold, f_number_x10 }
    // Populate from measurements
};
```

## Voltage Protection

The RP2040 ADC pin is rated for **0–3.3 V**. If the original Praktica B body
supplies a higher voltage (e.g., 5 V) to the pot:
- Use a **resistor divider** (e.g., 10kΩ / 10kΩ) to halve the voltage
- Or use a **3.3 V clamp** (BAT54 Schottky + 3.3 V rail)

## Action Items

- [ ] Obtain Praktica B service manual or electrical schematic
- [ ] Measure pin 2 voltage at each full f-stop for each target lens (multimeter)
- [ ] Measure pot resistance (pins 1–2 at max and min aperture)
- [ ] Confirm pin 3 behavior (passive or active signal)
- [ ] Verify voltage level from original body or standalone measurement
