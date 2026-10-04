/*
 * board_hash.h - R0522 (ADR-0070 D2, D4, ratified 2026-10-04): the board's
 * hash image's RAM buffer and its line rules. Compiled ONLY into the image
 * configured with AMINDS_BOARD_HASH=ON (src/hal/rpi4/CMakeLists.txt); the
 * bench images carry none of it.
 *
 * WHY A BUFFER. The record sink runs inside the input port's boundary and must
 * never print (a full transmit ring would run the wait hook's input decode
 * inside the boundary, ADR-0070 D3), so it APPENDS its [BI] line here, and the
 * [BH] and [BK] lines go the same way. ks_drain - outside any boundary - moves
 * lines into the console's transmit ring ONE WHOLE LINE AT A TIME, ONLY WHEN
 * THE WHOLE LINE FITS, so a direct print (the status line, the LED, the rewind
 * and SD messages) can never split a buffered line.
 *
 * THE RULES (ADR-0070 D4):
 *   capacity 512 KiB; bh_append NEVER BLOCKS;
 *   a [BI] line is DROPPED when the free space is below the 64 KiB reserve -
 *     still counted in the span's bi_count and digest and in its <drops>, so
 *     the tool reports the capture damaged, never divergent; bh_drops counts
 *     it for the status line;
 *   [BH] and [BK] lines use the reserve and are never dropped by that rule
 *     (D4's bound: between two drains at most 32 boundaries add them, about
 *     16 KB); should one still not fit it is counted in bh_drops, and the
 *     tool sees it as damage (a [BH] by index continuity, a [BK] by bk_count,
 *     which counts every [BK] GENERATED);
 *   bh_wait, called by ks_drain alone, waits while the fill exceeds capacity
 *     minus W = 256 KiB: each iteration runs the wait hook (hal_wait_cb: the
 *     audio producer and the input decode, ADR-0056 D7), the ring's drain and
 *     this buffer's drain; a wait of at least one field ends with the
 *     governor's re-anchor (gov_prime, ADR-0059 A3.2(4)); bh_waits and bh_max
 *     (microseconds) count them.
 *
 * Also here, so the board loop and R0522's host harness run ONE code
 * (releases/R0522_Board_Hash/tests/host/test_board_method.c compiles this
 * file): the boundary key's [BK] rule and the field partition of the [BH]
 * lines. guest.c calls them from the Kickstart loop.
 *
 * Host-compilable: the board's own hooks (the wait hook, the re-anchor, the
 * clock) arrive through bh_set_hooks, and the transmit ring through uart0.h.
 */
#ifndef AMINDS_HAL_RPI4_BOARD_HASH_H
#define AMINDS_HAL_RPI4_BOARD_HASH_H

#include <stdint.h>
#include "aminds/am_input_record.h"

#define BH_CAPACITY (512u * 1024u)   /* ADR-0070 D4 */
#define BH_RESERVE  (64u * 1024u)    /* kept for [BH]/[BK] lines */
#define BH_WAIT_W   (256u * 1024u)   /* ks_drain waits while fill > capacity - W */

/* The board's hooks: the wait hook and its context (hal_wait_cb), the
 * re-anchor (gov_prime), a microsecond clock (ks_now_us) and the re-anchor
 * threshold (AM_KS_FIELD_US). Installed once, before the loop. */
void bh_set_hooks(void (*wait)(void *), void *wait_ctx, void (*reprime)(void),
                  uint64_t (*now_us)(void *), uint64_t reprime_after_us);

/* Append one line (no line end; the buffer adds it). Never blocks. */
void bh_append(const char *line);
/* Move whole lines into the transmit ring while each fits. Never blocks. */
void bh_drain(void);
/* ks_drain only: wait while the fill exceeds capacity - W (see above). */
void bh_wait(void);
/* The halt paths: every buffered line to the UART, then the ring's flush. */
void bh_flush(void);

/* At boundary entry: the boundary's key (the watch's field count,
 * timing.vpos). Emits "[BK] <field>:<line>" whenever the key does not follow
 * the previous one in the exporter's sense - less than or equal to it (a
 * rewind), or the field count advanced by more than 1 (a step across two
 * wraps). The first boundary's previous key is (0, 0). */
void bh_boundary_key(uint64_t field, uint16_t line);

/* on_barrier: one barrier into the current field partition (a maximal run of
 * barriers whose record stamp has the same frame). */
void bh_barrier(uint32_t frame, uint64_t line_index, uint64_t hash);
/* After am_machine_line_barriers returns: the [BH] line of every partition
 * that closed during the call, in order. */
void bh_barriers_done(void);

/* The status line's counters. */
void bh_counters(uint32_t *waits, uint64_t *max_us, uint32_t *drops);
/* Bytes buffered now (the host harness reads it). */
uint32_t bh_fill(void);

#endif /* AMINDS_HAL_RPI4_BOARD_HASH_H */
