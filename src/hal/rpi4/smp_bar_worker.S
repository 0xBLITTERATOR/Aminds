/*
 * smp_bar_worker.S -- R0536 (ADR-0075 D2, D4, D8). Only with AMINDS_SMP_BARRIER=ON. The barrier worker: what a released
 * secondary does instead of R0535's idle loop. Assembly only, no call, no stack, no print, no sev, no store outside its own
 * cells (invariants I6, J2-J4 of specs/barrier_instrument.md).
 *
 * Entered by `b smp_bar_worker` from smp_idle (smp_entry.S) with x20 = this core's record, x22 = core - 1, x26 = the late area.
 *   x9  control cell (core 0 writes, this core reads)      x10 acknowledgement cell (this core writes)
 *   x11 data cell (core 0 writes, this core reads)         x12 t_seen        x13 ring descriptor      x14 the closed record
 *   x17 check word  x19 lines read  x21 t_pub  x23 miss flag  x24 command  x25 argument (A0)  x27 last sequence handled
 *   x28 waiting discipline. x10 is written only by the prologue's three instructions and x26 never (B3); the payload is read
 *   only in bw_got, right after the acquire, from the buffer the sequence's parity names (ADR-0075 O8; rule B19).
 * Comments are C block comments only (tests/check_pmu_confinement.sh strips nothing else).
 */
#include "smp_layout.h"
#include "smp_bar.h"

    .section ".text.smp_bar", "ax"
    .balign 4

    .macro BW_WAKE                           /* the wake counter: this core's own late record line */
    ldr     x0, [x26, #SMP_L_WAKES]
    add     x0, x0, #1
    str     x0, [x26, #SMP_L_WAKES]
    .endm

/* read [s, e) 64 bytes at a time, read-only; fold into x17, count lines in x19 (x4 = s, x5 = e; clobbers x0-x3, x6-x8, x15) */
    .macro BW_STREAM
    bic     x4, x4, #63
1:  cmp     x4, x5
    b.hs    2f
    ldp     x0, x1, [x4]
    ldp     x2, x3, [x4, #16]
    ldp     x6, x7, [x4, #32]
    ldp     x8, x15, [x4, #48]
    eor     x17, x17, x0
    eor     x17, x17, x1
    eor     x17, x17, x2
    eor     x17, x17, x3
    eor     x17, x17, x6
    eor     x17, x17, x7
    eor     x17, x17, x8
    eor     x17, x17, x15
    add     x19, x19, #1
    add     x4, x4, #64
    b       1b
2:
    .endm

    .global smp_bar_worker
smp_bar_worker:
    adrp    x9, g_bar_ctl
    add     x9, x9, :lo12:g_bar_ctl
    add     x9, x9, x22, lsl #BAR_CELL_SHIFT
    adrp    x10, g_bar_ack
    add     x10, x10, :lo12:g_bar_ack
    add     x10, x10, x22, lsl #BAR_CELL_SHIFT
    adrp    x11, g_bar_dat
    add     x11, x11, :lo12:g_bar_dat
    add     x11, x11, x22, lsl #BAR_CELL_SHIFT
    mov     x27, #0
    mov     x28, #BAR_MODE_MON

bw_loop:
    cbz     x28, bw_wait_mon
    cmp     x28, #BAR_MODE_SPIN
    b.eq    bw_wait_spin
    cmp     x28, #BAR_MODE_DMB
    b.eq    bw_wait_dmb

bw_wait_sev:                                 /* LDAR + WFE: only core 0's SEV (or a spurious event) wakes it */
    ldar    x1, [x9]
    cmp     x1, x27
    b.ne    bw_got
    wfe
    BW_WAKE
    b       bw_wait_sev

bw_wait_mon:                                 /* LDAXR arms the monitor, WFE sleeps until core 0's store clears it */
    ldaxr   x1, [x9]
    cmp     x1, x27
    b.ne    bw_got
    wfe
    BW_WAKE
    b       bw_wait_mon

bw_wait_spin:
    ldar    x1, [x9]
    cmp     x1, x27
    b.eq    bw_wait_spin
    b       bw_got

bw_wait_dmb:
    ldr     x1, [x9]
    cmp     x1, x27
    b.eq    bw_wait_dmb
    dmb     ish
    b       bw_got

bw_got:                                      /* x1 = the new sequence, acquired (or DMB-ordered) before anything below */
    mov     x27, x1
    isb
    mrs     x12, cntpct_el0                  /* t_seen: after the acquire and an ISB (DDI 0487 D12.2.1) */
    and     x2, x1, #1                       /* O8: this round's payload buffer is the sequence's parity */
    add     x8, x9, #BAR_C_PAY
    add     x8, x8, x2, lsl #BAR_C_PAY_SH
    ldr     x24, [x8, #BAR_P_CMD]            /* every payload word is loaded HERE, and nowhere else (B19) */
    ldr     x21, [x8, #BAR_P_TPUB]
    ldr     x25, [x8, #BAR_P_A0]
    mov     x17, #0
    mov     x19, #0
    mov     x23, #0
    cmp     x24, #BAR_CMD_ECHO
    b.eq    bw_echo
    cmp     x24, #BAR_CMD_STREAM
    b.eq    bw_stream
    cmp     x24, #BAR_CMD_MODE
    b.ne    bw_ack                           /* PING, NOP, anything else: acknowledge only */
    mov     x28, x25                         /* MODE: the discipline for the NEXT wait */
    b       bw_ack

bw_echo:                                     /* the data cell's eight words: their sum is the check word */
    ldp     x4, x5, [x11]
    ldp     x6, x7, [x11, #16]
    ldp     x13, x14, [x11, #32]
    ldp     x15, x16, [x11, #48]
    add     x4, x4, x5
    add     x4, x4, x6
    add     x4, x4, x7
    add     x4, x4, x13
    add     x4, x4, x14
    add     x4, x4, x15
    add     x17, x4, x16
    b       bw_ack

bw_stream:                                   /* Part B: the closed record, read-only; the values are discarded */
    adrp    x13, g_bar_ring
    add     x13, x13, :lo12:g_bar_ring
    ldr     x14, [x13, #BAR_R_BASE0]
    ldr     x15, [x13, #BAR_R_BASE1]
    ldr     x16, [x13, #BAR_R_OFF_SER]
    ldr     x3, [x14, x16]
    cmp     x3, x25                          /* x25: the expected serial */
    csel    x14, x14, x15, eq                /* slot 0 if it holds the serial, else slot 1 */
    ldr     x3, [x14, x16]
    cmp     x3, x25
    b.ne    bw_miss
    /* segment 1: the header and the used entries, [rec, rec + off_e + esize * n) */
    ldr     x0, [x13, #BAR_R_OFF_N]
    ldrh    w0, [x14, x0]
    ldr     x1, [x13, #BAR_R_CAP_E]
    cmp     x0, x1
    csel    x0, x1, x0, hi
    ldr     x1, [x13, #BAR_R_ESIZE]
    ldr     x2, [x13, #BAR_R_OFF_E]
    madd    x5, x0, x1, x2
    add     x5, x14, x5
    mov     x4, x14
    BW_STREAM
    /* segment 2: the used words, [rec + off_words, + wsize * n_words) */
    ldr     x0, [x13, #BAR_R_OFF_NW]
    ldrh    w0, [x14, x0]
    ldr     x1, [x13, #BAR_R_CAP_W]
    cmp     x0, x1
    csel    x0, x1, x0, hi
    ldr     x1, [x13, #BAR_R_WSIZE]
    ldr     x2, [x13, #BAR_R_OFF_W]
    add     x4, x14, x2
    madd    x5, x0, x1, x4
    BW_STREAM
    /* segment 3: the tail - Paula's list at its capacity - [rec + off_tail, rec + rec_size) */
    ldr     x2, [x13, #BAR_R_OFF_TAIL]
    ldr     x3, [x13, #BAR_R_REC_SIZE]
    add     x4, x14, x2
    add     x5, x14, x3
    BW_STREAM
    b       bw_ack
bw_miss:
    mov     x23, #1
    b       bw_ack

bw_ack:                                      /* the acknowledgement: payload first, the one packed word LAST, by Store-Release */
    isb
    mrs     x18, cntpct_el0                  /* t_done */
    subs    x4, x12, x21                     /* x_d = t_seen - t_pub (t_pub loaded in bw_got), ticks; negative -> 0; saturate at 4095 */
    csel    x4, xzr, x4, lo
    mov     x5, #BAR_A_FIELD12
    cmp     x4, x5
    csel    x4, x5, x4, hi
    sub     x6, x18, x12                     /* w_t = t_done - t_seen, ticks, saturate at 4095 */
    cmp     x6, x5
    csel    x6, x5, x6, hi
    mov     x7, #BAR_A_NL_MAX                /* lines read, saturate at 127 */
    cmp     x19, x7
    csel    x7, x7, x19, hi
    str     x17, [x10, #BAR_A_CHK]           /* line 1 */
    mov     w0, w27                          /* the sequence, low 32 bits */
    orr     x0, x0, x4, lsl #BAR_A_XD_SH
    orr     x0, x0, x6, lsl #BAR_A_WT_SH
    orr     x0, x0, x7, lsl #BAR_A_NL_SH
    orr     x0, x0, x23, lsl #BAR_A_MISS_SH
    cmp     x28, #BAR_MODE_DMB
    b.eq    bw_ack_dmb
    stlr    x0, [x10]                        /* line 0, once */
    b       bw_loop
bw_ack_dmb:
    dmb     ish
    str     x0, [x10]
    b       bw_loop
