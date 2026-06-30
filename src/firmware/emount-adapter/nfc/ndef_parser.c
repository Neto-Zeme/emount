#include "ndef_parser.h"

#include <string.h>
#include <stddef.h>

/*
 * NDEF TLV types (as used by NFC Forum Type 2 tags like NTAG213).
 */
#define TLV_NULL        0x00u
#define TLV_NDEF        0x03u
#define TLV_TERMINATOR  0xFEu

/*
 * NDEF record header flags (first byte of each NDEF record).
 */
#define NDEF_TNF_MASK       0x07u
#define NDEF_TNF_WELL_KNOWN 0x01u
#define NDEF_FLAG_MB        0x80u  /* Message Begin */
#define NDEF_FLAG_ME        0x40u  /* Message End */
#define NDEF_FLAG_SR        0x10u  /* Short Record (1-byte payload length) */
#define NDEF_FLAG_IL        0x08u  /* ID Length present */

bool ndef_get_text_payload(const uint8_t *raw, uint16_t raw_len,
                           char *out_text, uint16_t out_size)
{
    if (!raw || !out_text || out_size == 0 || raw_len < 3) {
        return false;
    }

    /* ------------------------------------------------------------------ *
     * Step 1: Locate the NDEF TLV block (type 0x03).
     * Format: [type=0x03] [length] [NDEF message...] [0xFE terminator]
     * ------------------------------------------------------------------ */
    uint16_t pos = 0;
    while (pos < raw_len) {
        uint8_t tlv_type = raw[pos++];

        if (tlv_type == TLV_TERMINATOR || pos >= raw_len) {
            return false;
        }
        if (tlv_type == TLV_NULL) {
            continue;
        }

        /* Read TLV length (1-byte; 3-byte form 0xFF not expected on NTAG213). */
        uint16_t tlv_len = raw[pos++];
        if (pos + tlv_len > raw_len) {
            return false;
        }

        if (tlv_type != TLV_NDEF) {
            pos += tlv_len; /* skip non-NDEF TLV */
            continue;
        }

        /* Found NDEF message at raw[pos], length tlv_len. */
        const uint8_t *ndef = &raw[pos];
        uint16_t ndef_len   = tlv_len;

        /* ---------------------------------------------------------------- *
         * Step 2: Parse the first NDEF record.
         * ---------------------------------------------------------------- */
        if (ndef_len < 3) {
            return false;
        }

        uint8_t  header    = ndef[0];
        uint8_t  type_len  = ndef[1];
        uint32_t pay_len;
        uint16_t rec_pos   = 2;

        bool is_short = (header & NDEF_FLAG_SR) != 0;
        if (is_short) {
            pay_len = ndef[rec_pos++];
        } else {
            if (rec_pos + 4 > ndef_len) {
                return false;
            }
            pay_len  = (uint32_t)ndef[rec_pos++] << 24;
            pay_len |= (uint32_t)ndef[rec_pos++] << 16;
            pay_len |= (uint32_t)ndef[rec_pos++] << 8;
            pay_len |= (uint32_t)ndef[rec_pos++];
        }

        /* Optional ID length */
        uint8_t id_len = 0;
        if (header & NDEF_FLAG_IL) {
            id_len = ndef[rec_pos++];
        }

        /* Type field */
        if (rec_pos + type_len > ndef_len) {
            return false;
        }
        const uint8_t *type_field = &ndef[rec_pos];
        rec_pos += type_len;

        /* Skip ID */
        rec_pos += id_len;

        /* Payload */
        if (rec_pos + pay_len > ndef_len || pay_len == 0) {
            return false;
        }
        const uint8_t *payload = &ndef[rec_pos];

        /* ---------------------------------------------------------------- *
         * Step 3: Handle Well-Known Text record (TNF=0x01, Type="T").
         *
         * Text record payload layout:
         *   [lang_ctrl (1 byte)] [lang code (lang_ctrl & 0x3F bytes)] [text]
         *
         * lang_ctrl bit 7: 0=UTF-8, 1=UTF-16
         * lang_ctrl bits 0-5: language code length
         * ---------------------------------------------------------------- */
        uint8_t tnf = header & NDEF_TNF_MASK;

        if (tnf == NDEF_TNF_WELL_KNOWN &&
            type_len == 1 && type_field[0] == 'T') {
            uint8_t lang_ctrl   = payload[0];
            uint8_t lang_len    = lang_ctrl & 0x3Fu;
            uint32_t text_start = 1u + lang_len;

            if (text_start >= pay_len) {
                return false;
            }

            uint32_t text_len = pay_len - text_start;
            if (text_len >= (uint32_t)out_size) {
                text_len = (uint32_t)(out_size - 1u);
            }

            memcpy(out_text, &payload[text_start], text_len);
            out_text[text_len] = '\0';
            return true;
        }

        return false; /* record found but not a Text record */
    }

    return false;
}
