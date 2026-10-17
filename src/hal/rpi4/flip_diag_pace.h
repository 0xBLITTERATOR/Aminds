/*
 * flip_diag_pace.h - R0546 GATE 4 FINDING B1-HANG, OPTION A, the last diagnostic round: KERNEL D6 (Francesco, 2026-10-17: "a", the option put to him
 * as "un'ultima seduta di diagnosi, D6 e D7, insieme alla sonda e alla ricalibrazione"). A DIAGNOSTIC kernel only, never a product: compiled only by
 * -DAMINDS_FLIP_DIAG=D6 (CMakeLists.txt, refusals (21)), which no shipped or other recipe sets; nothing is judged on it
 * (releases/R0546_Flip_Core/docs/gate4_diag3_kernels.md, which derives every number below from D4's capture logs/r0546_d4_sota.log).
 *
 * D6 IS D2 PLUS D4's PRINT COST WITHOUT D4's PRINTS: from machine field FDP_FROM (D4's AM_FC_TR_FROM) core 0 waits where D4's flushed prints made
 * it wait, for as long, and prints nothing. It answers "timing or layout": D4 changed both and ran; D6 changes the timing only (its .data/.bss
 * layout is D2's, compared by nm in the build).
 *   site 0, the marker (ks_cut, after its guard), every field:  at field FDP_FROM first FDP_S_US (D4's one S line and its marker line), then
 *                     uart0_tx_flush() - D4's first flush after each status line waited there for the status line to leave the ring (the UART's
 *                     own wait, which runs its TX-wait hook, as D4's did); on every other field the ring is empty and it returns at once
 *   site 1, the governor's cut branch before the publication:  FDP_F_US on every field whose number ends in 0 (D4's F line, "[R0546 TR] g", 'p')
 *   site 2, after the publication:                              FDP_P_US on those fields ('P')
 *   site 3, after fc_field:                                     FDP_G_US on those fields, FDP_G2_US on the others ("G\r\n")
 * The waits of sites 0 (the S line) and 1-3 are busy-waits on the counter. They do not run the UART's TX-wait hook (hal_wait_cb, a static of
 * main.c), which D4's waits ran: the time core 0 spends is D4's, the audio producer's work inside those windows is not (the gate4 record says so).
 *
 * The byte time is 86.806 us (115,200 baud, 10 bits a byte); the PL011's transmit FIFO holds 32 bytes; D4's lines on the wire: the marker line
 * "[R0546 TR] mkKM\r\n" 17 bytes, the governor line 17, the F line 115.9 on average (1,169 clean lines), the S line 115.
 *
 * Each site is ONE instruction, `bl am_fdp_<n>`, with the field in x16; the entry saves every general register and calls am_fdp_pace (without
 * LTO). No data object is added.
 */
#ifndef AMINDS_HAL_RPI4_FLIP_DIAG_PACE_H
#define AMINDS_HAL_RPI4_FLIP_DIAG_PACE_H

#define FDP_FROM   3700u   /* D4's first traced field */
#define FDP_S_US   8681u   /* (115 - 32) + 12 + 1 + 1 + 3 = 100 byte times: the S line into an empty FIFO, then "[R0546 TR] m", 'k', 'K', "M\r\n";
                              D4's capture measures 8,590 us from the S line's counter to the F line's at field 3,700 */
#define FDP_F_US   9896u   /* (17 + 116 - 32) + 12 + 1 = 114 byte times: the F line behind the marker line's 17 bytes, then "[R0546 TR] g" and 'p' */
#define FDP_P_US   87u     /* 1 byte time ('P') */
#define FDP_G_US   260u    /* 3 byte times ("G\r\n" into a full FIFO) */
#define FDP_G2_US  174u    /* 2 byte times: 17 + 17 = 34 bytes of a non-tenth field against the FIFO's 32 */

#ifndef __ASSEMBLER__
#include <stdint.h>

/* one site: the field in x16, one `bl`; the entry keeps every register (x17 and x30 excepted) */
#define FDP_SITE(n, field) do {                                                                       \
        register uint64_t fdp_x16_ __asm__("x16") = (uint64_t)(field);                                \
        __asm__ volatile("bl am_fdp_" #n :: "r"(fdp_x16_) : "x17", "x30", "cc", "memory");          \
    } while (0)

void am_fdp_pace(uint64_t site, uint64_t field);
#endif

#endif /* AMINDS_HAL_RPI4_FLIP_DIAG_PACE_H */
