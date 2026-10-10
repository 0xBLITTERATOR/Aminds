/*
 * smp_bar.h -- R0536 (ADR-0075). The barrier primitive's numbers and core 0's API. Only with AMINDS_SMP_BARRIER.
 * Plain macros first (assembly includes this file); the C part is guarded by the assembler macro.
 * Includes <stdint.h>, <stddef.h> and smp_layout.h only: no machine header (R0533 section 3, ADR-0008).
 */
#ifndef AMINDS_HAL_RPI4_SMP_BAR_H
#define AMINDS_HAL_RPI4_SMP_BAR_H

#include "smp_layout.h"

/* every barrier cell is 128 bytes, 128-aligned, one cell per worker (index = core - 1): two 64-byte lines, both owned by the same
 * writer and read by the same reader, so that an adjacent-line prefetch can only bring in a line of the same pair (ADR-0075 D5) */
#define BAR_CELL_SHIFT  7
#define BAR_CELL_SIZE   128

/* control cell (core 0 the only writer; worker n the only reader). LINE 0 HOLDS THE SEQUENCE ONLY (word 0: STLR and LDAXR take
 * `[Xn]` with no offset): it is the line the worker arms its monitor on, and any store to it by core 0 wakes the worker, so core 0
 * stores to it exactly once per publish, by STLR. The payload is in LINE 1, written before the STLR (ADR-0075 D2, D5), in one of
 * TWO BUFFERS chosen by the sequence's parity (ADR-0075 O8): publish s writes buffer s mod 2, which the worker read for round s - 2
 * and has acknowledged (core 0 holds an acknowledgement >= s - 2 before it writes it), so no payload word is ever rewritten while the
 * worker may still read it. The worker loads every word of its buffer immediately after the acquire. */
#define BAR_C_SEQ       0x00
#define BAR_C_PAY       0x40     /* line 1: buffer 0 at 0x40, buffer 1 at 0x60 */
#define BAR_C_PAY_SH    5        /* a buffer is 32 bytes: buffer b at BAR_C_PAY + (b << BAR_C_PAY_SH) */
#define BAR_P_CMD       0x00     /* offsets inside a buffer */
#define BAR_P_TPUB      0x08     /* CNTPCT_EL0 stamp taken by core 0 just before the publish */
#define BAR_P_A0        0x10     /* ECHO/PING: unused; STREAM: the expected serial; MODE: the mode */

/* data cell (core 0 the only writer, before the publish; worker n reads): 8 words w_i = seq + i * BAR_DATA_K */
#define BAR_D_WORDS     8
#define BAR_DATA_K      0x0101010101010101ull

/* acknowledgement cell (worker n the only writer; core 0 the only reader). LINE 0 HOLDS ONE WORD, stored LAST by STLR (core 0 polls
 * it): the sequence and the round's statistics together, so that core 0 reads a consistent round in one single-copy-atomic load:
 *   [31:0] sequence (modulo 2^32)  [43:32] x_d: t_seen - t_pub, ticks, saturating at 4095, 0 if negative
 *   [55:44] w_t: t_done - t_seen, ticks, saturating  [62:56] 64-byte lines read, saturating at 127  [63] STREAM miss
 * LINE 1 holds the ECHO round's check word (core 0 reads it after the acquire; Part A only). */
#define BAR_A_WORD      0x00
#define BAR_A_CHK       0x40
#define BAR_A_XD_SH     32
#define BAR_A_WT_SH     44
#define BAR_A_NL_SH     56
#define BAR_A_MISS_SH   63
#define BAR_A_FIELD12   4095
#define BAR_A_NL_MAX    127

/* commands */
#define BAR_CMD_NOP     0
#define BAR_CMD_ECHO    1        /* read the data cell, acknowledge its sum */
#define BAR_CMD_STREAM  2        /* Part B: read the closed record read-only, acknowledge */
#define BAR_CMD_MODE    3        /* A0 = the waiting discipline for the following publishes */
#define BAR_CMD_PING    4        /* acknowledge only */

/* waiting disciplines (the worker's x28) */
#define BAR_MODE_MON    0        /* LDAXR + WFE: the monitor wake-up (Part B's, the base loop) */
#define BAR_MODE_SPIN   1        /* LDAR spin */
#define BAR_MODE_DMB    2        /* plain LDR spin + DMB ISH; acknowledges with DMB ISH + STR */
#define BAR_MODE_SEV    3        /* LDAR + WFE, woken by core 0's SEV only (Part A) */

/* the ring descriptor g_bar_ring: one 128-byte cell, 16 words, core 0 the only writer, before the first STREAM. Paula's list is NOT
 * named here: its used length is Paula's word (ADR-0067 R-IC-OBS-X, tests/check_component_observation.sh R15 (f)), so the worker reads
 * the record's tail - everything after the words array - at its capacity. */
#define BAR_R_BASE0     0x00     /* the two slots of the record ring */
#define BAR_R_BASE1     0x08
#define BAR_R_OFF_SER   0x10     /* offsetof(serial) */
#define BAR_R_OFF_N     0x18     /* offsetof(n): entries used */
#define BAR_R_OFF_NW    0x20     /* offsetof(n_words) */
#define BAR_R_OFF_E     0x28     /* offsetof(e), sizeof e[0], capacity */
#define BAR_R_ESIZE     0x30
#define BAR_R_OFF_W     0x38     /* offsetof(words), sizeof words[0], capacity */
#define BAR_R_WSIZE     0x40
#define BAR_R_CAP_E     0x48
#define BAR_R_CAP_W     0x50
#define BAR_R_OFF_TAIL  0x58     /* offsetof(words) + sizeof words: where the tail begins */
#define BAR_R_REC_SIZE  0x60     /* sizeof the record */

#ifndef __ASSEMBLER__
#include <stdint.h>
#include <stddef.h>

typedef struct { uint64_t w[16]; } smp_bar_cell_t;     /* 128 bytes */
typedef struct {                                       /* filled by main.c from the machine's own headers */
    uint64_t base0, base1, off_serial, off_n, off_nwords, off_e, esize, off_words, wsize, cap_e, cap_w, off_tail, rec_size,
             spare0, spare1, spare2;
} smp_bar_ring_t;

_Static_assert((1 << BAR_CELL_SHIFT) == BAR_CELL_SIZE, "cell shift");
_Static_assert(BAR_A_WT_SH - BAR_A_XD_SH == 12 && BAR_A_NL_SH - BAR_A_WT_SH == 12 && BAR_A_MISS_SH - BAR_A_NL_SH == 7, "ack word fields");
_Static_assert(BAR_A_FIELD12 == (1 << 12) - 1 && BAR_A_NL_MAX == (1 << 7) - 1, "ack word field widths");
_Static_assert(BAR_C_PAY >= 64 && BAR_C_PAY + (2 << BAR_C_PAY_SH) <= 128 && BAR_A_CHK >= 64 && BAR_A_CHK + 8 <= 128, "payload in line 1");
_Static_assert(BAR_P_CMD < BAR_P_TPUB && BAR_P_TPUB < BAR_P_A0 && BAR_P_A0 + 8 <= (1 << BAR_C_PAY_SH), "a payload buffer's words");
_Static_assert(sizeof(smp_bar_cell_t) == BAR_CELL_SIZE, "cell");
_Static_assert(sizeof(smp_bar_ring_t) == BAR_CELL_SIZE, "ring cell");
#define BAR_CHK_R(f, o) _Static_assert(offsetof(smp_bar_ring_t, f) == (o), #f)
BAR_CHK_R(base0, BAR_R_BASE0); BAR_CHK_R(base1, BAR_R_BASE1); BAR_CHK_R(off_serial, BAR_R_OFF_SER); BAR_CHK_R(off_n, BAR_R_OFF_N);
BAR_CHK_R(off_nwords, BAR_R_OFF_NW); BAR_CHK_R(off_e, BAR_R_OFF_E); BAR_CHK_R(esize, BAR_R_ESIZE); BAR_CHK_R(off_words, BAR_R_OFF_W);
BAR_CHK_R(wsize, BAR_R_WSIZE); BAR_CHK_R(cap_e, BAR_R_CAP_E); BAR_CHK_R(cap_w, BAR_R_CAP_W); BAR_CHK_R(off_tail, BAR_R_OFF_TAIL);
BAR_CHK_R(rec_size, BAR_R_REC_SIZE);

extern smp_bar_cell_t g_bar_ctl[SMP_NSEC], g_bar_dat[SMP_NSEC], g_bar_ack[SMP_NSEC];   /* smp_bar.c, aligned(128) */
extern smp_bar_cell_t g_bar_ring;                                                    /* smp_bar.c, aligned(128) */

/* am_pmu_rpi4_cycles_sync() and smp_rpi4_usable_mask() are declared, gated, in am_pmu_rpi4.h and smp_rpi4.h - the headers their
 * defining units include - so that each declaration and its definition are seen by one compiler run (ADR-0075 D9, m2). */

void smp_bar_register_ring(const smp_bar_ring_t *r);   /* main.c, once, before the Kickstart stage: compiler-derived geometry */
void smp_bar_part_a(int pmu_ok);                       /* guest.c, right after am_pmu_rpi4_begin(): Part A, then Part B's begin line */
void smp_bar_boundary(uint64_t serial, unsigned is_field);   /* guest.c, beside am_pmu_rpi4_poll(): Part B's hook */
void smp_bar_status_field(void);                       /* main.c, ks_on_status, after smp_rpi4_status_field(): " bar: ..." */
#endif

#endif
