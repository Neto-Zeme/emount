#include "emount.h"

#include "hardware/pio.h"
#include "hardware/sync.h"
#include "pico/critical_section.h"
#include "emount_pio.pio.h"

#include <string.h>
#include <stdio.h>

/* ---------------------------------------------------------------------------
 * Pin assignments — update to match hardware schematic (Phase 5).
 * These are tentative bench-wiring assignments for Phase 1 prototype.
 * ------------------------------------------------------------------------- */
#define EMOUNT_LCLK_PIN  0u
#define EMOUNT_DATA_PIN  1u
#define EMOUNT_RDY_PIN   2u

/* ---------------------------------------------------------------------------
 * Shared state between Core 0 (E-Mount bus) and Core 1 (NFC/ADC).
 * Protected by a critical section (spinlock-based on RP2040).
 * ------------------------------------------------------------------------- */
static critical_section_t s_cs;

static struct {
    lens_descriptor_t lens;
    aperture_x10_t    aperture_x10;
    bool              active;
} s_state;

/* ---------------------------------------------------------------------------
 * Fallback descriptor
 * ------------------------------------------------------------------------- */
const lens_descriptor_t LENS_UNKNOWN = {
    .name             = "Unknown Lens",
    .focal_length_mm  = 50,
    .max_aperture_x10 = 18,
    .min_aperture_x10 = 160,
    .lens_id          = LENS_ID_UNKNOWN,
};

/* ---------------------------------------------------------------------------
 * Internal helpers
 * ------------------------------------------------------------------------- */

/*
 * Build the lens descriptor response block to send to the camera.
 *
 * ⚠️  Byte layout is ENTIRELY PLACEHOLDER — replace with real encoding after
 *     Phase 0 logic-analyser capture.  The camera will not recognise this
 *     until the correct format is implemented.
 *
 * @param buf      Output buffer (at least 64 bytes).
 * @param buf_len  Size of @p buf.
 * @return         Number of bytes written, or 0 on error.
 */
static uint8_t build_lens_descriptor_response(uint8_t *buf, uint8_t buf_len)
{
    if (buf_len < 8) {
        return 0;
    }

    critical_section_enter_blocking(&s_cs);
    uint16_t lens_id      = s_state.lens.lens_id;
    uint16_t focal_mm     = s_state.lens.focal_length_mm;
    aperture_x10_t ap     = s_state.aperture_x10;
    critical_section_exit(&s_cs);

    /*
     * TODO: replace with real E-Mount descriptor encoding.
     * The following is a placeholder byte sequence.
     */
    uint8_t pos = 0;
    buf[pos++] = (uint8_t)(lens_id >> 8);   /* Lens ID high byte — TODO */
    buf[pos++] = (uint8_t)(lens_id & 0xFF); /* Lens ID low byte  — TODO */
    buf[pos++] = (uint8_t)(focal_mm >> 8);  /* Focal length high — TODO */
    buf[pos++] = (uint8_t)(focal_mm & 0xFF);/* Focal length low  — TODO */
    buf[pos++] = (uint8_t)(ap >> 8);        /* Aperture high     — TODO */
    buf[pos++] = (uint8_t)(ap & 0xFF);      /* Aperture low      — TODO */
    buf[pos++] = 0x00;                       /* Capabilities      — TODO */
    buf[pos++] = 0x00;                       /* Reserved          — TODO */
    return pos;
}

/*
 * Core 0 main loop — runs PIO and responds to camera queries.
 *
 * ⚠️  This is a SKELETON.  The actual command dispatch table must be filled
 *     in once the E-Mount command bytes are known from Phase 0 capture.
 */
static void emount_bus_loop(PIO pio, uint sm_rx, uint sm_tx)
{
    uint8_t resp_buf[64];

    while (true) {
        /* Wait for an incoming command byte from the camera. */
        if (pio_sm_get_rx_fifo_level(pio, sm_rx) == 0) {
            continue;
        }

        uint8_t cmd = (uint8_t)(pio_sm_get_blocking(pio, sm_rx) >> 24);

        /*
         * TODO: decode @p cmd and respond with appropriate data.
         *
         * Skeleton command dispatch:
         *
         * switch (cmd) {
         *   case CMD_LENS_INFO_REQUEST:   // value TBD
         *       n = build_lens_descriptor_response(resp_buf, sizeof(resp_buf));
         *       for (int i = 0; i < n; i++)
         *           pio_sm_put_blocking(pio, sm_tx, (uint32_t)resp_buf[i] << 24);
         *       break;
         *   case CMD_STATUS_POLL:         // value TBD
         *       ...
         *       break;
         *   default:
         *       // Unknown command — send NAK or ignore
         *       break;
         * }
         */
        (void)cmd;
        (void)resp_buf;
        (void)&build_lens_descriptor_response; /* suppress unused-function until Phase 1 */

        critical_section_enter_blocking(&s_cs);
        s_state.active = true;
        critical_section_exit(&s_cs);
    }
}

/* ---------------------------------------------------------------------------
 * Public API
 * ------------------------------------------------------------------------- */

void emount_init(void)
{
    critical_section_init(&s_cs);

    /* Set fallback descriptor until NFC provides a real one. */
    critical_section_enter_blocking(&s_cs);
    s_state.lens        = LENS_UNKNOWN;
    s_state.aperture_x10 = LENS_UNKNOWN.max_aperture_x10;
    s_state.active      = false;
    critical_section_exit(&s_cs);

    /* Load PIO programs. */
    PIO pio = pio0;

    uint offset_rx = pio_add_program(pio, &emount_rx_program);
    uint offset_tx = pio_add_program(pio, &emount_tx_program);

    uint sm_rx = pio_claim_unused_sm(pio, true);
    uint sm_tx = pio_claim_unused_sm(pio, true);

    emount_rx_program_init(pio, sm_rx, offset_rx,
                           EMOUNT_LCLK_PIN, EMOUNT_DATA_PIN);
    emount_tx_program_init(pio, sm_tx, offset_tx,
                           EMOUNT_LCLK_PIN, EMOUNT_DATA_PIN, EMOUNT_RDY_PIN);

    printf("[emount] PIO initialised — sm_rx=%u sm_tx=%u\n", sm_rx, sm_tx);
    printf("[emount] ⚠️  Command dispatch is STUB — needs Phase 0 data\n");

    /* Enter bus loop — does not return. */
    emount_bus_loop(pio, sm_rx, sm_tx);
}

void emount_set_lens(const lens_descriptor_t *desc)
{
    critical_section_enter_blocking(&s_cs);
    s_state.lens = *desc;
    critical_section_exit(&s_cs);
}

void emount_set_aperture(aperture_x10_t f_number_x10)
{
    critical_section_enter_blocking(&s_cs);
    s_state.aperture_x10 = f_number_x10;
    critical_section_exit(&s_cs);
}

bool emount_is_active(void)
{
    critical_section_enter_blocking(&s_cs);
    bool active = s_state.active;
    critical_section_exit(&s_cs);
    return active;
}
