#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "emount/lens_descriptor.h"
#include "aperture/aperture.h"
#include "nfc/pn532.h"

/*
 * profile.h — Lens profile storage and retrieval
 *
 * Profiles are stored in the last flash sector of the RP2040 (4 KB).
 * At runtime a RAM mirror is kept for fast lookup.
 *
 * Each profile bundles:
 *   - Lens descriptor (name, focal length, aperture range, lens ID)
 *   - Aperture LUT for this specific lens
 *   - The NFC UID of the tag mounted on this lens (primary match key)
 */

#define PROFILE_MAX_COUNT 16u

typedef struct {
    lens_descriptor_t   lens;
    aperture_lut_entry_t aperture_lut[APERTURE_LUT_MAX_ENTRIES];
    uint8_t             aperture_lut_count;
    uint8_t             nfc_uid[PN532_UID_MAX_LEN];
    uint8_t             nfc_uid_len;
    uint8_t             _pad[2]; /* alignment */
} lens_profile_t;

/*
 * Load profiles from flash into the RAM mirror.
 * Call once from Core 1 at startup.
 */
void profile_init(void);

/*
 * Find a profile by NFC UID (primary key — fast, O(n) compare).
 * Returns NULL if not found.
 */
const lens_profile_t *profile_find_by_uid(const uint8_t *uid, uint8_t uid_len);

/*
 * Find a profile by lens name (case-sensitive substring match not used —
 * must be exact match on lens.name).
 * Returns NULL if not found.
 */
const lens_profile_t *profile_find_by_name(const char *name);

/*
 * Return the number of valid profiles currently in the store.
 */
uint8_t profile_count(void);

/*
 * Overwrite all profiles in flash with the supplied array.
 * ⚠️ Erases the flash sector — do not call while Core 0 is running PIO.
 *    Caller must coordinate with emount module (e.g. suspend polling first).
 *
 * @param profiles  Array of profiles to persist.
 * @param count     Number of entries (≤ PROFILE_MAX_COUNT).
 * @return          true on success.
 */
bool profile_save_all(const lens_profile_t *profiles, uint8_t count);
