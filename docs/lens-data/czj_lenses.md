# Carl Zeiss Jena Lenses — Praktica B Mount

## Target Lenses

These are the primary lenses this adapter is designed for.

| Lens | Focal Length | Max Aperture | Min Aperture | Filter | Optics | Notes |
|---|---|---|---|---|---|---|
| Pancolar 50/1.8 MC | 50 mm | f/1.8 | f/16 | 49 mm | 6/5 | Standard, common |
| Flektogon 35/2.4 MC | 35 mm | f/2.4 | f/22 | 58 mm | 7/6 | Wide, prone to flare |
| Tessar 50/2.8 | 50 mm | f/2.8 | f/16 | 49 mm | 4/3 | Budget, sharp at f/5.6 |
| Sonnar 135/3.5 MC | 135 mm | f/3.5 | f/22 | 49 mm | 5/4 | Portrait tele |

## Lens Profile Data (EXIF fields)

These values will be stored in NFC tags and/or MCU flash.

```
Lens Name (EXIF LensModel): "Carl Zeiss Jena Pancolar 50mm f/1.8 MC"
Focal Length: 50
Max Aperture (f-number x10): 18
Min Aperture (f-number x10): 160
```

## Aperture Voltage Measurements (⚠️ TO BE FILLED IN)

### CZJ Pancolar 50/1.8

| f-stop | ADC Raw (0–4095) | Voltage (V) |
|---|---|---|
| f/1.8 | — | — |
| f/2.8 | — | — |
| f/4 | — | — |
| f/5.6 | — | — |
| f/8 | — | — |
| f/11 | — | — |
| f/16 | — | — |

### CZJ Flektogon 35/2.4

| f-stop | ADC Raw (0–4095) | Voltage (V) |
|---|---|---|
| f/2.4 | — | — |
| f/4 | — | — |
| f/5.6 | — | — |
| f/8 | — | — |
| f/11 | — | — |
| f/16 | — | — |
| f/22 | — | — |

## NFC Tag NDEF Format

Each lens has an NTAG213 tag embedded in the lens mount ring.
The tag stores a single NDEF Text record with the following JSON:

```json
{
  "v": 1,
  "name": "CZJ Pancolar 50/1.8 MC",
  "fl": 50,
  "max_ap": 18,
  "min_ap": 160,
  "adc_map": [
    [0,   18],
    [512, 28],
    [900, 40],
    [1300, 56],
    [1700, 80],
    [2100, 110],
    [2500, 160]
  ]
}
```

Fields:
- `v` — schema version
- `name` — EXIF LensModel string (max 40 chars)
- `fl` — focal length in mm
- `max_ap`, `min_ap` — f-number × 10
- `adc_map` — `[adc_raw_threshold, f_number_x10]` pairs for aperture lookup
