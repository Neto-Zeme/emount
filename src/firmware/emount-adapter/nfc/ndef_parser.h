#pragma once

#include <stdbool.h>
#include <stdint.h>

/*
 * ndef_parser.h — Minimal NDEF record parser
 *
 * Supports:
 *   - Short Record (SR flag set, 1-byte payload length)
 *   - Well-Known Text record (TNF=0x01, Type="T", RFC 3986 UTF-8 payload)
 *   - MIME record (TNF=0x02) as fallback raw payload extractor
 *
 * Usage:
 *   uint8_t buf[144];
 *   uint16_t len;
 *   pn532_read_ndef(buf, &len);
 *   char json[128];
 *   if (ndef_get_text_payload(buf, len, json, sizeof(json))) { ... }
 */

/*
 * Locate the first NDEF Text record in a raw NFC TLV/NDEF buffer and copy its
 * text payload (language code stripped) into @p out_text as a null-terminated
 * string.
 *
 * @param raw      Raw bytes from pn532_read_ndef (starts at NTAG page 4).
 * @param raw_len  Number of valid bytes in @p raw.
 * @param out_text Destination buffer for the text payload.
 * @param out_size Size of @p out_text in bytes (including null terminator).
 * @return         true if a text record was found and fits in @p out_text.
 */
bool ndef_get_text_payload(const uint8_t *raw, uint16_t raw_len,
                           char *out_text, uint16_t out_size);
