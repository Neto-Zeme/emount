#include "pn532.h"

#include "hardware/i2c.h"
#include "hardware/gpio.h"
#include "pico/stdlib.h"

#include <stdio.h>
#include <string.h>

/* ---------------------------------------------------------------------------
 * Hardware configuration — update to match schematic (Phase 5).
 * ------------------------------------------------------------------------- */
#define PN532_I2C_INST      i2c0
#define PN532_I2C_ADDR      0x24u   /* 7-bit I2C address (PN532 default) */
#define PN532_SDA_PIN       4u
#define PN532_SCL_PIN       5u
#define PN532_IRQ_PIN       6u      /* Active-low, PN532 asserts when ready */
#define PN532_RST_PIN       7u      /* Active-low reset, optional */
#define PN532_I2C_BAUD      100000u /* 100 kHz — safe for long wires */

/* ---------------------------------------------------------------------------
 * PN532 frame constants
 * ------------------------------------------------------------------------- */
#define PN532_PREAMBLE      0x00u
#define PN532_STARTCODE1    0x00u
#define PN532_STARTCODE2    0xFFu
#define PN532_POSTAMBLE     0x00u
#define PN532_HOSTTOPN532   0xD4u
#define PN532_PN532TOHOST   0xD5u

/* Command codes */
#define PN532_CMD_SAMCONFIGURATION      0x14u
#define PN532_CMD_INLISTPASSIVETARGET   0x4Au
#define PN532_CMD_INDATAEXCHANGE        0x40u
#define PN532_CMD_GETFIRMWAREVERSION    0x02u

/* ISO14443A baud rate */
#define PN532_BAUD_ISO14443A_106K       0x00u

/* NTAG2xx READ command */
#define NTAG_CMD_READ   0x30u
#define NTAG_PAGE_USER  4u       /* First user-memory page */
#define NTAG_PAGES_USER 36u      /* NTAG213: pages 4..39 */

/* ---------------------------------------------------------------------------
 * Internal helpers
 * ------------------------------------------------------------------------- */

static uint8_t checksum(const uint8_t *data, uint8_t len)
{
    uint8_t sum = 0;
    for (uint8_t i = 0; i < len; i++) {
        sum += data[i];
    }
    return (~sum + 1u) & 0xFFu;
}

/*
 * Write a PN532 command frame over I2C.
 * @param cmd   Command byte array (TFI excluded — added internally).
 * @param len   Length of @p cmd.
 */
static bool pn532_write_cmd(const uint8_t *cmd, uint8_t len)
{
    /* Frame: PREAMBLE, 0x00, 0xFF, LEN, LCS, TFI, CMD..., DCS, POSTAMBLE */
    uint8_t frame[64];
    uint8_t pos = 0;

    uint8_t data_len = len + 1u; /* TFI + cmd bytes */
    uint8_t lcs      = (~data_len + 1u) & 0xFFu;

    frame[pos++] = PN532_PREAMBLE;
    frame[pos++] = PN532_STARTCODE1;
    frame[pos++] = PN532_STARTCODE2;
    frame[pos++] = data_len;
    frame[pos++] = lcs;
    frame[pos++] = PN532_HOSTTOPN532;
    memcpy(&frame[pos], cmd, len);
    pos += len;
    frame[pos++] = checksum(&frame[5], data_len); /* DCS over TFI+DATA */
    frame[pos++] = PN532_POSTAMBLE;

    int ret = i2c_write_blocking(PN532_I2C_INST, PN532_I2C_ADDR,
                                 frame, pos, false);
    return ret == pos;
}

/*
 * Wait for PN532 IRQ pin to go low (response ready), then read response frame.
 * @param resp_out  Buffer for response DATA (after TFI).
 * @param max_len   Maximum bytes to read into @p resp_out.
 * @param timeout_ms
 */
static bool pn532_read_response(uint8_t *resp_out, uint8_t max_len,
                                uint32_t timeout_ms)
{
    /* Wait for IRQ */
    uint32_t deadline = to_ms_since_boot(get_absolute_time()) + timeout_ms;
    while (gpio_get(PN532_IRQ_PIN)) {
        if (to_ms_since_boot(get_absolute_time()) > deadline) {
            return false;
        }
        sleep_ms(1);
    }

    /* Read: 1 status byte + frame */
    uint8_t raw[64];
    int n = i2c_read_blocking(PN532_I2C_INST, PN532_I2C_ADDR,
                              raw, sizeof(raw), false);
    if (n < 7) {
        return false;
    }

    /* raw[0] = status byte (0x01 = ready); raw[1..] = frame */
    if (raw[0] != 0x01u) {
        return false;
    }

    /* Validate preamble and start code */
    if (raw[1] != PN532_PREAMBLE   ||
        raw[2] != PN532_STARTCODE1 ||
        raw[3] != PN532_STARTCODE2) {
        return false;
    }

    uint8_t data_len = raw[4];
    /* raw[6] = TFI (should be PN532TOHOST = 0xD5) */
    if (raw[6] != PN532_PN532TOHOST) {
        return false;
    }

    uint8_t copy_len = data_len > 1u ? (uint8_t)(data_len - 1u) : 0u;
    if (copy_len > max_len) {
        copy_len = max_len;
    }
    /* Response data starts at raw[7] (after TFI and CMD echo) */
    if (copy_len > 0) {
        memcpy(resp_out, &raw[7], copy_len);
    }
    return true;
}

/* ---------------------------------------------------------------------------
 * Public API
 * ------------------------------------------------------------------------- */

bool pn532_init(void)
{
    /* I2C init */
    i2c_init(PN532_I2C_INST, PN532_I2C_BAUD);
    gpio_set_function(PN532_SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(PN532_SCL_PIN, GPIO_FUNC_I2C);
    gpio_pull_up(PN532_SDA_PIN);
    gpio_pull_up(PN532_SCL_PIN);

    /* IRQ pin */
    gpio_init(PN532_IRQ_PIN);
    gpio_set_dir(PN532_IRQ_PIN, GPIO_IN);
    gpio_pull_up(PN532_IRQ_PIN);

    /* Optional reset pulse */
#ifdef PN532_RST_PIN
    gpio_init(PN532_RST_PIN);
    gpio_set_dir(PN532_RST_PIN, GPIO_OUT);
    gpio_put(PN532_RST_PIN, 0);
    sleep_ms(10);
    gpio_put(PN532_RST_PIN, 1);
    sleep_ms(10);
#endif

    /* SAMConfiguration: Normal mode, no timeout, no IRQ to SAM */
    static const uint8_t sam_cfg[] = {
        PN532_CMD_SAMCONFIGURATION,
        0x01u, /* Normal mode */
        0x14u, /* Timeout 20 × 50 ms = 1000 ms (unused in Normal mode) */
        0x00u, /* IRQ not used by SAM */
    };
    if (!pn532_write_cmd(sam_cfg, sizeof(sam_cfg))) {
        printf("[pn532] SAMConfiguration write failed\n");
        return false;
    }

    uint8_t resp[8];
    if (!pn532_read_response(resp, sizeof(resp), 500)) {
        printf("[pn532] SAMConfiguration response timeout\n");
        return false;
    }

    /* resp[0] should be CMD+1 = 0x15 */
    if (resp[0] != (PN532_CMD_SAMCONFIGURATION + 1u)) {
        printf("[pn532] Unexpected SAMConfiguration response: 0x%02X\n", resp[0]);
        return false;
    }

    printf("[pn532] Initialised OK\n");
    return true;
}

bool pn532_detect_tag(uint8_t *uid_out, uint8_t *uid_len, uint32_t timeout_ms)
{
    static const uint8_t cmd[] = {
        PN532_CMD_INLISTPASSIVETARGET,
        0x01u,                    /* MaxTg: find 1 target */
        PN532_BAUD_ISO14443A_106K,
    };

    uint32_t deadline = to_ms_since_boot(get_absolute_time()) + timeout_ms;

    while (to_ms_since_boot(get_absolute_time()) < deadline) {
        if (!pn532_write_cmd(cmd, sizeof(cmd))) {
            sleep_ms(50);
            continue;
        }

        uint8_t resp[32];
        if (!pn532_read_response(resp, sizeof(resp), 500)) {
            sleep_ms(50);
            continue;
        }

        /* resp[0] = CMD+1 = 0x4B, resp[1] = NbTg (number of targets found) */
        if (resp[0] != (PN532_CMD_INLISTPASSIVETARGET + 1u) || resp[1] == 0) {
            sleep_ms(100);
            continue;
        }

        /*
         * Target data layout (ISO14443A):
         *   resp[2]  = Tg (target number, 1-based)
         *   resp[3]  = ATQA high
         *   resp[4]  = ATQA low
         *   resp[5]  = SAK
         *   resp[6]  = NFCIDLength
         *   resp[7+] = NFCID (UID bytes)
         */
        uint8_t uid_len_local = resp[6];
        if (uid_len_local > PN532_UID_MAX_LEN) {
            uid_len_local = PN532_UID_MAX_LEN;
        }
        memcpy(uid_out, &resp[7], uid_len_local);
        *uid_len = uid_len_local;

        printf("[pn532] Tag found, UID length=%u\n", uid_len_local);
        return true;
    }

    return false;
}

bool pn532_read_ndef(uint8_t *buf, uint16_t *len_out)
{
    uint16_t written = 0;

    /* Read 4 pages at a time (NTAG READ command returns 4 pages = 16 bytes). */
    for (uint8_t page = NTAG_PAGE_USER;
         page < NTAG_PAGE_USER + NTAG_PAGES_USER && written < PN532_NDEF_BUF_MAX;
         page += 4u) {

        uint8_t cmd[] = {
            PN532_CMD_INDATAEXCHANGE,
            0x01u,      /* Tg = target 1 */
            NTAG_CMD_READ,
            page,
        };

        if (!pn532_write_cmd(cmd, sizeof(cmd))) {
            return false;
        }

        uint8_t resp[32];
        if (!pn532_read_response(resp, sizeof(resp), 200)) {
            return false;
        }

        /* resp[0] = CMD+1 = 0x41, resp[1] = status (0x00 = OK) */
        if (resp[0] != (PN532_CMD_INDATAEXCHANGE + 1u) || resp[1] != 0x00u) {
            return false;
        }

        /* resp[2..17] = 16 bytes of tag memory */
        uint16_t copy = 16u;
        if (written + copy > PN532_NDEF_BUF_MAX) {
            copy = PN532_NDEF_BUF_MAX - written;
        }
        memcpy(&buf[written], &resp[2], copy);
        written += copy;
    }

    *len_out = written;
    return written > 0;
}
