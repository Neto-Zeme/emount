#pragma once

#include <stdint.h>

/* Maximum length of the EXIF LensModel string (Sony limit ~40 chars). */
#define LENS_NAME_MAX_LEN 40

/* Aperture encoded as f-number × 10 (e.g. f/1.8 → 18, f/16 → 160). */
typedef uint16_t aperture_x10_t;

typedef struct {
    /* EXIF LensModel tag — null-terminated. */
    char name[LENS_NAME_MAX_LEN + 1];

    /* Nominal focal length in mm (fixed for prime, or effective for zoom). */
    uint16_t focal_length_mm;

    /* Aperture range supported by this lens. */
    aperture_x10_t max_aperture_x10;
    aperture_x10_t min_aperture_x10;

    /*
     * Sony lens ID transmitted in E-Mount protocol.
     * ⚠️ Exact encoding TBD from logic-analyser capture (Phase 0).
     * Use LENS_ID_UNKNOWN until confirmed.
     */
    uint16_t lens_id;
} lens_descriptor_t;

/* Sentinel: reported when no NFC tag is found at mount time. */
#define LENS_ID_UNKNOWN  0x0000u

extern const lens_descriptor_t LENS_UNKNOWN;
