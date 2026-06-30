#include "aperture.h"

#include "hardware/adc.h"
#include "hardware/gpio.h"
#include "pico/critical_section.h"

#include <stddef.h>

/* ---------------------------------------------------------------------------
 * Pin assignment — update to match schematic.
 * GP26 = ADC0 on RP2040.
 * ------------------------------------------------------------------------- */
#define APERTURE_ADC_GPIO   26u
#define APERTURE_ADC_INPUT  0u   /* adc_select_input(0) for GP26 */

/* Oversampling: average N reads to reduce noise. */
#define APERTURE_OVERSAMPLE 16u

/* ---------------------------------------------------------------------------
 * State
 * ------------------------------------------------------------------------- */
static const aperture_lut_entry_t *s_lut       = NULL;
static uint8_t                     s_lut_count = 0;
static aperture_x10_t              s_last      = 0;
static critical_section_t          s_cs;

/* ---------------------------------------------------------------------------
 * Internal helpers
 * ------------------------------------------------------------------------- */

static uint16_t adc_read_averaged(void)
{
    uint32_t acc = 0;
    for (uint8_t i = 0; i < APERTURE_OVERSAMPLE; i++) {
        acc += adc_read();
    }
    return (uint16_t)(acc / APERTURE_OVERSAMPLE);
}

static aperture_x10_t lut_lookup(uint16_t adc_val)
{
    if (s_lut == NULL || s_lut_count == 0) {
        return 0;
    }

    /*
     * Table is sorted ascending by adc_threshold.
     * Return the f-number of the last entry whose threshold is ≤ adc_val.
     * If adc_val is below the first entry, return first entry's f-number.
     */
    aperture_x10_t result = s_lut[0].f_number_x10;

    for (uint8_t i = 0; i < s_lut_count; i++) {
        if (adc_val >= s_lut[i].adc_threshold) {
            result = s_lut[i].f_number_x10;
        } else {
            break;
        }
    }

    return result;
}

/* ---------------------------------------------------------------------------
 * Public API
 * ------------------------------------------------------------------------- */

void aperture_init(void)
{
    critical_section_init(&s_cs);

    adc_init();
    adc_gpio_init(APERTURE_ADC_GPIO);
    adc_select_input(APERTURE_ADC_INPUT);
}

void aperture_set_lut(const aperture_lut_entry_t *entries, uint8_t count)
{
    if (count > APERTURE_LUT_MAX_ENTRIES) {
        count = APERTURE_LUT_MAX_ENTRIES;
    }

    critical_section_enter_blocking(&s_cs);
    s_lut       = entries;
    s_lut_count = count;
    critical_section_exit(&s_cs);
}

aperture_x10_t aperture_read(void)
{
    uint16_t raw = adc_read_averaged();

    critical_section_enter_blocking(&s_cs);
    aperture_x10_t result = lut_lookup(raw);
    s_last = result;
    critical_section_exit(&s_cs);

    return result;
}

aperture_x10_t aperture_get_last(void)
{
    critical_section_enter_blocking(&s_cs);
    aperture_x10_t val = s_last;
    critical_section_exit(&s_cs);
    return val;
}
