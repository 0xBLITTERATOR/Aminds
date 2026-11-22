/*
 * am_pad_report.h - a gamepad's HID input report -> the six SW_STATE
 * bits the ratified contract defines.
 *
 * R0472. The second half of the joystick's firmware: am_hid_descriptor
 * says WHERE the hat and the two buttons sit, and this says what the
 * bytes at those positions mean.
 *
 * C-PAD1 WAS EXTENDED BY FRANCESCO ON 2026-10-03 to read the X/Y axes
 * as well (a stick whose axes drive the four switches, through the
 * quarter-travel threshold of convention C-PAD2); see am_pad_report.c.
 *
 * THE MAPPING IS DECLARED, not derived (C-PAD1): the hat switch becomes
 * the four Amiga direction switches, and the first two buttons in
 * descriptor order become fire 1 and fire 2. The hat's four cardinals
 * ARE four switches, so this is an identity rather than an
 * interpretation - Historical Fidelity first (Sec 7.3) - and its
 * diagonals close two switches at once, exactly as a real Amiga
 * joystick does. Owner: Francesco, reversible with one word.
 *
 * Pure and total: a map and a byte array in, six bits out. No SDK, no
 * libc, no allocation.
 */
#ifndef AM_PAD_REPORT_H
#define AM_PAD_REPORT_H

#include "am_hid_descriptor.h"
#include <stdint.h>
#include <stdbool.h>

/* The SW_STATE bits, from ADR-0034 Amendment A1 A1.2(2). 1 = closed. */
#define AM_SW_FORWARD  0x01u
#define AM_SW_BACK     0x02u
#define AM_SW_LEFT     0x04u
#define AM_SW_RIGHT    0x08u
#define AM_SW_BUTTON1  0x10u
#define AM_SW_BUTTON2  0x20u

/*
 * Extract the switch word from one input report.
 *
 * THE REPORT ID BYTE. When the descriptor declared a report id, the
 * report carries it as its FIRST byte and the walk's offsets are
 * relative to the DATA that follows. This function skips it. Getting
 * that wrong shifts every field by eight bits and produces a joystick
 * that moves confidently in the wrong direction.
 *
 * BIT ORDER. HID packs fields LSB-first within each byte, which is why
 * the extraction below shifts rather than masking whole bytes.
 *
 * A SHORT REPORT IS HONOURED rather than rejected - the discipline the
 * keyboard and mouse sides already use. But honoured does not mean
 * read as zero, and the difference cost a failed criterion before it
 * was written down here:
 *
 *   - A BUTTON not carried by the report is not pressed. Absent and
 *     zero happen to coincide.
 *   - A HAT not carried is the NULL position - NOT the value zero,
 *     which on a zero-based hat means UP. Reading it as zero would hold
 *     forward down for as long as the device sent short reports.
 *
 * So an absent field is treated as ABSENT, never as a value.
 *
 * A hat value outside its logical range is likewise the NULL position
 * and closes nothing. That is the centred stick, and it is a real value
 * a pad sends constantly.
 */
uint8_t am_pad_report_to_sw(const am_pad_map_t *map,
                            const uint8_t *report, uint16_t len);

#endif /* AM_PAD_REPORT_H */
