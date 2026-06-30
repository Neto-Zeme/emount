#pragma once

#include <stdbool.h>
#include <stdint.h>

/*
 * pn532.h — PN532 NFC controller driver (I2C, focused on NTAG213 reading)
 *
 * Hardwired assumptions:
 *   - I2C instance : I2C_INSTANCE  (see pn532.c)
 *   - I2C address  : 0x24 (7-bit, PN532 default in I2C mode)
 *   - IRQ/RDY pin  : PN532_IRQ_PIN (active-low, signals response ready)
 *
 * ⚠️ Pin assignments defined in pn532.c — update to match hardware schematic.
 */

/* Maximum UID length for ISO14443A tags (NTAG213 = 7 bytes). */
#define PN532_UID_MAX_LEN 7u

/* Maximum raw NDEF payload we will read (one NTAG213 user page block = 144 bytes). */
#define PN532_NDEF_BUF_MAX 144u

/*
 * Initialise the PN532: configure I2C, wake the chip, set SAM to Normal mode.
 * Returns true on success (chip ACKs init command).
 */
bool pn532_init(void);

/*
 * Scan for one ISO14443A tag (NTAG213 / NTAG215 / any Mifare).
 * Blocks for up to @p timeout_ms milliseconds.
 *
 * @param uid_out    Buffer to receive UID bytes (at least PN532_UID_MAX_LEN).
 * @param uid_len    Receives the actual UID length.
 * @param timeout_ms Maximum scan duration in milliseconds.
 * @return           true if a tag was found.
 */
bool pn532_detect_tag(uint8_t *uid_out, uint8_t *uid_len, uint32_t timeout_ms);

/*
 * Read NDEF data from the currently listed NTAG213 tag.
 * Reads user pages 4–39 (max 144 bytes), copies raw NDEF TLV block into @p buf.
 *
 * @param buf        Output buffer (at least PN532_NDEF_BUF_MAX bytes).
 * @param len_out    Receives byte count written to @p buf.
 * @return           true on success.
 */
bool pn532_read_ndef(uint8_t *buf, uint16_t *len_out);
