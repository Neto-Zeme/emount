#pragma once

#include <stdint.h>
#include "emount/lens_descriptor.h"

/*
 * aperture.h — ADC-based aperture reading and f-stop lookup
 *
 * Praktica B pin 2 carries an analog voltage proportional to the aperture
 * ring position.  An internal ADC on the RP2040 converts this to a 12-bit
 * value (0–4095 = 0 V–3.3 V), which is then mapped to an f-number via a
 * per-lens lookup table (LUT).
 *
 * Pin assignment: GP26 = ADC0 (preliminary — update with schematic).
 */

/* Maximum number of entries in one aperture LUT. */
#define APERTURE_LUT_MAX_ENTRIES 16u

/*
 * One entry in the aperture look-up table.
 * Entries must be sorted by adc_threshold ascending.
 * The f_number_x10 of the last entry applies for all higher ADC values.
 */
typedef struct {
    uint16_t adc_threshold; /* ADC raw value (0–4095) at which this f-stop begins */
    aperture_x10_t f_number_x10;
} aperture_lut_entry_t;

/*
 * Initialise the ADC peripheral and GPIO for the aperture pin.
 * Call once from Core 1 before any aperture_read_* call.
 */
void aperture_init(void);

/*
 * Load a per-lens lookup table.  Replaces any previously loaded table.
 * @p entries must remain valid for the lifetime of the LUT (typically stored
 * in the lens_profile_t in flash / RAM).
 *
 * @param entries  Pointer to LUT entry array.
 * @param count    Number of entries (≤ APERTURE_LUT_MAX_ENTRIES).
 */
void aperture_set_lut(const aperture_lut_entry_t *entries, uint8_t count);

/*
 * Read the current aperture from the ADC and map it through the active LUT.
 *
 * @return  f-number × 10, or 0 if no LUT is loaded.
 */
aperture_x10_t aperture_read(void);

/*
 * Return the most recently computed f-number × 10 without re-sampling the ADC.
 * Useful when the caller polls aperture_read() on a timer and needs the cached
 * result from another context.
 */
aperture_x10_t aperture_get_last(void);
