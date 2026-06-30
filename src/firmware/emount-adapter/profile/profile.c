#include "profile.h"

#include "hardware/flash.h"
#include "hardware/sync.h"
#include "pico/stdlib.h"

#include <string.h>
#include <stdio.h>

/* ---------------------------------------------------------------------------
 * Flash storage layout
 *
 * Use the last flash sector (4 KB) for persistent profiles.
 * On a standard Raspberry Pi Pico, PICO_FLASH_SIZE_BYTES = 2 MiB.
 * ------------------------------------------------------------------------- */
#define PROFILE_FLASH_OFFSET  (PICO_FLASH_SIZE_BYTES - FLASH_SECTOR_SIZE)
#define PROFILE_FLASH_ADDR    (XIP_BASE + PROFILE_FLASH_OFFSET)

/* Magic number to detect a formatted profile sector. */
#define PROFILE_MAGIC  0x454D5450u  /* "EMTP" */

typedef struct {
    uint32_t       magic;
    uint8_t        count;
    uint8_t        _pad[3];
    lens_profile_t profiles[PROFILE_MAX_COUNT];
} profile_store_t;

/* ---------------------------------------------------------------------------
 * RAM mirror — loaded at startup, modified in RAM, persisted on demand.
 * ------------------------------------------------------------------------- */
static profile_store_t s_store;

/* ---------------------------------------------------------------------------
 * Public API
 * ------------------------------------------------------------------------- */

void profile_init(void)
{
    const profile_store_t *flash = (const profile_store_t *)PROFILE_FLASH_ADDR;

    if (flash->magic == PROFILE_MAGIC &&
        flash->count <= PROFILE_MAX_COUNT) {
        memcpy(&s_store, flash, sizeof(s_store));
        printf("[profile] Loaded %u profile(s) from flash\n", s_store.count);
    } else {
        /* No valid store — start empty. */
        memset(&s_store, 0, sizeof(s_store));
        s_store.magic = PROFILE_MAGIC;
        s_store.count = 0;
        printf("[profile] Flash not formatted — starting with empty store\n");
    }
}

const lens_profile_t *profile_find_by_uid(const uint8_t *uid, uint8_t uid_len)
{
    for (uint8_t i = 0; i < s_store.count; i++) {
        const lens_profile_t *p = &s_store.profiles[i];
        if (p->nfc_uid_len == uid_len &&
            memcmp(p->nfc_uid, uid, uid_len) == 0) {
            return p;
        }
    }
    return NULL;
}

const lens_profile_t *profile_find_by_name(const char *name)
{
    for (uint8_t i = 0; i < s_store.count; i++) {
        if (strcmp(s_store.profiles[i].lens.name, name) == 0) {
            return &s_store.profiles[i];
        }
    }
    return NULL;
}

uint8_t profile_count(void)
{
    return s_store.count;
}

bool profile_save_all(const lens_profile_t *profiles, uint8_t count)
{
    if (count > PROFILE_MAX_COUNT) {
        return false;
    }

    /* Build new store in RAM. */
    profile_store_t new_store;
    memset(&new_store, 0xFF, sizeof(new_store)); /* 0xFF = flash erased state */
    new_store.magic = PROFILE_MAGIC;
    new_store.count = count;
    memcpy(new_store.profiles, profiles, count * sizeof(lens_profile_t));

    /* Flash operations must be performed with interrupts disabled
     * and while XIP is suspended (pico-sdk handles this internally). */
    uint32_t irq = save_and_disable_interrupts();

    flash_range_erase(PROFILE_FLASH_OFFSET, FLASH_SECTOR_SIZE);

    /* flash_range_program requires count to be a multiple of FLASH_PAGE_SIZE. */
    static const size_t aligned_size =
        (sizeof(profile_store_t) + FLASH_PAGE_SIZE - 1u)
        & ~(size_t)(FLASH_PAGE_SIZE - 1u);

    flash_range_program(PROFILE_FLASH_OFFSET,
                        (const uint8_t *)&new_store,
                        aligned_size);

    restore_interrupts(irq);

    /* Update RAM mirror. */
    memcpy(&s_store, &new_store, sizeof(s_store));
    printf("[profile] Saved %u profile(s) to flash\n", count);
    return true;
}
