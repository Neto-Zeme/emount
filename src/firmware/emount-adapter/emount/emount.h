#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "lens_descriptor.h"

/*
 * emount.h — E-Mount SPI-like bus: lens emulation layer
 *
 * Core 0 owns this module entirely.  All public functions are safe to call
 * from Core 1 via the shared state protected by a critical section.
 */

/*
 * Initialise the PIO state machine and begin responding to the camera.
 * Must be called from Core 0.  Blocks until the camera has completed the
 * initial power-on handshake.
 *
 * ⚠️ PIO program and pin assignments filled in after Phase 0 protocol capture.
 */
void emount_init(void);

/*
 * Update the lens descriptor reported to the camera.
 * Thread-safe — may be called from Core 1.
 */
void emount_set_lens(const lens_descriptor_t *desc);

/*
 * Update the current aperture value reported in E-Mount periodic polls.
 * Thread-safe — may be called from Core 1.
 *
 * @param f_number_x10  Aperture as f-number × 10 (e.g. f/5.6 → 56).
 */
void emount_set_aperture(aperture_x10_t f_number_x10);

/*
 * Returns true once the camera has completed at least one successful query
 * cycle (lens is "recognised").
 */
bool emount_is_active(void);
