#include "pico/stdlib.h"
#include "pico/multicore.h"

#include "emount/emount.h"
#include "nfc/pn532.h"
#include "nfc/ndef_parser.h"
#include "aperture/aperture.h"
#include "profile/profile.h"

#include <stdio.h>
#include <string.h>

/* ---------------------------------------------------------------------------
 * Aperture polling interval on Core 1.
 * 20 Hz is faster than any mechanical aperture change.
 * ------------------------------------------------------------------------- */
#define APERTURE_POLL_MS 50u

/* ---------------------------------------------------------------------------
 * Core 1 entry — NFC, ADC, profile management.
 * Time-insensitive work goes here.
 * ------------------------------------------------------------------------- */
static void core1_entry(void)
{
    profile_init();
    aperture_init();

    bool nfc_ok = pn532_init();

    if (nfc_ok) {
        uint8_t uid[PN532_UID_MAX_LEN];
        uint8_t uid_len = 0;

        printf("[core1] Scanning for NFC tag (2 s timeout)...\n");

        if (pn532_detect_tag(uid, &uid_len, 2000)) {
            /* Try to find a stored profile for this UID first. */
            const lens_profile_t *profile = profile_find_by_uid(uid, uid_len);

            if (profile) {
                printf("[core1] Profile match: %s\n", profile->lens.name);
                emount_set_lens(&profile->lens);
                aperture_set_lut(profile->aperture_lut,
                                 profile->aperture_lut_count);
            } else {
                /* No stored profile — try reading NDEF from the tag. */
                printf("[core1] No stored profile — reading NDEF from tag\n");

                uint8_t ndef_buf[PN532_NDEF_BUF_MAX];
                uint16_t ndef_len = 0;

                if (pn532_read_ndef(ndef_buf, &ndef_len)) {
                    char json[PN532_NDEF_BUF_MAX];
                    if (ndef_get_text_payload(ndef_buf, ndef_len,
                                             json, sizeof(json))) {
                        /*
                         * TODO Phase 4: parse JSON and build lens_descriptor_t.
                         * For now, log the raw text so we can verify NFC reads.
                         */
                        printf("[core1] NDEF text: %s\n", json);
                    }
                }
            }
        } else {
            printf("[core1] No NFC tag found — using fallback descriptor\n");
        }
    } else {
        printf("[core1] PN532 init failed — NFC unavailable\n");
    }

    /* -----------------------------------------------------------------------
     * Main loop: sample aperture continuously and push updates to E-Mount.
     * --------------------------------------------------------------------- */
    while (true) {
        aperture_x10_t ap = aperture_read();
        if (ap > 0) {
            emount_set_aperture(ap);
        }
        sleep_ms(APERTURE_POLL_MS);
    }
}

/* ---------------------------------------------------------------------------
 * Core 0 entry — E-Mount bus.  Must not block on anything time-variable.
 * ------------------------------------------------------------------------- */
int main(void)
{
    stdio_init_all();

    /*
     * Brief delay to allow USB CDC to enumerate on the host if connected.
     * Not required for normal operation without a debug host.
     */
    sleep_ms(500);

    printf("\n[emount-adapter] Starting\n");
    printf("[emount-adapter] Build: %s %s\n", __DATE__, __TIME__);

    /* Launch Core 1 first so NFC scan runs in parallel with E-Mount init. */
    multicore_launch_core1(core1_entry);

    /*
     * emount_init() sets up the PIO state machines and enters the bus loop.
     * It does not return.
     */
    emount_init();

    /* Unreachable */
    return 0;
}
