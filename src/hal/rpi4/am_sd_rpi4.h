/*
 * am_sd_rpi4.h - R0463 (ADR-0059 D2/D3/D9; specs/sd_storage_path.md §1.1,
 * §2-§4): the EMMC2 block device. The SD card in the Raspberry Pi 4's slot,
 * read and written one 512-byte block at a time, polled, by PIO.
 *
 * SOURCES (No Magic §7.2, No Fabricated Knowledge §6.4). ADR-0060 S1 admits
 * the SD Association's two simplified specifications; both are git-ignored
 * in docs/references/ and identified in
 * releases/R0463_SD_Storage_Path/docs/sources/sda_specifications_receipt.txt.
 * Only section numbers and short identifying phrases are cited here.
 *   A2 - SD Host Controller Simplified Specification, Part A2, Version 4.20:
 *        the register map (§2.2, §2.3.16) and the sequences (§3.2-§3.8).
 *   PL - Physical Layer Simplified Specification, Version 9.10: commands
 *        and response types (§4.7.4), response formats (§4.9), CMD8
 *        (§4.3.13), ACMD41 (§4.2.3, §4.2.3.1), clock rules (§4.4), OCR
 *        (§5.1), power-up (§6.4.1.1).
 * Every constant below names the section it is transcribed from.
 *
 * HYPOTHESES (ADR-0059): HYP-SD1, that EMMC2's register layout and meaning
 * are A2's; HYP-SD3, that EMMC2 at legacy 0x7E340000 is the card slot's
 * controller; HYP-SD4, that the card's supplies are on when the ARM starts.
 * None is confirmed until D8 boot 1. CONVENTIONS: CONV-SD1 (the access
 * workaround), CONV-SD2 (no card-detect), CONV-SD3 (no power or voltage
 * switching), CONV-SD4 (SDHC/SDXC only), CONV-SD7 (data timeout 1110b).
 *
 * R0466 (ADR-0059 Amendment A1, RATIFIED 2026-09-17; specs/sd_write_speed.md)
 * SPLIT CONV-SD5 AND NARROWED CONV-SD6:
 *   CONV-SD5' - 1-bit bus and Default Speed, unchanged. ACMD6 and CMD6 are
 *     never sent and the data clock stays <= 25 MHz.
 *   CONV-SD9  - a write call of MORE THAN ONE BLOCK is one counted CMD25
 *     transfer (Block Count Enable set, Auto CMD disabled), terminated by an
 *     explicit CMD12 (R1b, Command Type Abort), the DAT-line reset and the
 *     existing CMD13, whose CURRENT_STATE must read `tran`. A write of
 *     exactly one block stays CMD24. READS STAY CMD17, one block per
 *     command; CMD18 remains unsent.
 *   CONV-SD6' - 1 s (not 500 ms) for Buffer Write Ready, the write's Transfer
 *     Complete and CMD12's R1b busy. Everything else keeps CONV-SD6's 500 ms.
 * H-1 (the card programs a run as a stream, so the write-back stop falls to
 * ~0.4-1.3 s) is a HYPOTHESIS only the board discharges; H-2 (Transfer
 * Complete at the end of a counted transfer with Auto CMD disabled) and H-3
 * (prg -> tran within 1 s of CMD12) likewise.
 *
 * STRUCTURE, the pattern of am_pwm_dma_rpi4.c:
 *   part 1, THE LOGIC - initialisation, identification, the divider, the
 *     transactions and the error path. It reaches the controller and the
 *     generic timer ONLY through an am_sd_rpi4_port_t, so the host unit
 *     (releases/R0463_SD_Storage_Path/tests/host/test_sd_rpi4.c) compiles
 *     this very translation unit and drives it against a scripted fake
 *     controller;
 *   part 2, THE MMIO PORT - 32-bit register access at the address below,
 *     the generic timer, the memory barrier. Target only; it compiles on an
 *     AArch64 host but is never called there.
 *
 * THIS UNIT NEVER PRINTS AND NEVER CALLS THE MAILBOX. It runs inside a wait
 * hook's caller chain, as the audio path does (ADR-0059 D3). Every failure is
 * recorded in am_sd_rpi4_t.last_error, with the raw register values that
 * decided it (spec §6), for the stage to print. The mailbox base clock that
 * A2 §3.2.1 step (1) may need is read by the stage and handed in
 * (am_sd_rpi4_t.mbox_base_clock_hz). tools/check_rpi4_boot_image.sh enforces
 * both.
 *
 * NOT HARDWARE-VALIDATED (Manifest §34.5). Boot 1 of ADR-0059 D8 is
 * Francesco's.
 *
 * Per ADR-0008 and ADR-0059 D9 this is a concrete Pi 4 driver, confined to
 * src/hal/rpi4/; src/machine/ never includes it
 * (tests/check_storage_confinement.sh).
 */
#ifndef AMINDS_HAL_RPI4_AM_SD_RPI4_H
#define AMINDS_HAL_RPI4_AM_SD_RPI4_H

#include <stddef.h>
#include <stdint.h>

/* ==================================================================== */
/* Address (ADR-0059 D2, HYP-SD3)                                        */
/* ==================================================================== */

/*
 * ARM physical 0xFE340000, spelled once, here. Derivation: the vendor
 * describes EMMC2 at legacy 0x7E340000 (ADR-0059 Context item 4); the
 * BCM2711 datasheet §1.2.4 makes legacy 0x7Enn_nnnn "visible to the ARM at
 * 0x0_FEnn_nnnn if Low Peripheral mode is enabled"
 * (releases/R0440_Display_DMA_Line_Copy/docs/sources/
 * bcm2711_1.2.4_legacy_master_addresses.txt), and Low Peripheral mode is in
 * force by validated observation (every shipped driver addresses 0xFE000000).
 * 0xFE340000 >= MMU_DEVICE_BASE 0xFE000000 (mmu.h), so it is already mapped
 * as a device.
 */
#define AM_SD_RPI4_EMMC2_BASE 0xFE340000u

/* ==================================================================== */
/* Register offsets: A2 §2.2 (the 000h-0FFh block of A2 §2.1.1)          */
/* ==================================================================== */

#define AM_SD_REG_BLOCK_SIZE           0x004u /* A2 §2.2.2,  16 bits                 */
#define AM_SD_REG_BLOCK_COUNT          0x006u /* A2 §2.2.3,  16-bit Block Count      */
#define AM_SD_REG_ARGUMENT             0x008u /* A2 §2.2.4,  32 bits                 */
#define AM_SD_REG_TRANSFER_MODE        0x00Cu /* A2 §2.2.5,  16 bits                 */
#define AM_SD_REG_COMMAND              0x00Eu /* A2 §2.2.6,  16 bits                 */
#define AM_SD_REG_RESPONSE0            0x010u /* A2 §2.2.7,  REP[31:0]               */
#define AM_SD_REG_BUFFER_DATA          0x020u /* A2 §2.2.8,  32 bits                 */
#define AM_SD_REG_PRESENT_STATE        0x024u /* A2 §2.2.9,  32 bits                 */
#define AM_SD_REG_HOST_CONTROL1        0x028u /* A2 §2.2.11, 8 bits                  */
#define AM_SD_REG_POWER_CONTROL        0x029u /* A2 §2.2.12, 8 bits                  */
#define AM_SD_REG_CLOCK_CONTROL        0x02Cu /* A2 §2.2.15, 16 bits                 */
#define AM_SD_REG_TIMEOUT_CONTROL      0x02Eu /* A2 §2.2.16, 8 bits                  */
#define AM_SD_REG_SOFTWARE_RESET       0x02Fu /* A2 §2.2.17, 8 bits                  */
#define AM_SD_REG_NORMAL_INT_STATUS    0x030u /* A2 §2.2.18, 16 bits                 */
#define AM_SD_REG_ERROR_INT_STATUS     0x032u /* A2 §2.2.19, 16 bits                 */
#define AM_SD_REG_NORMAL_INT_STATUS_EN 0x034u /* A2 §2.2.20, 16 bits                 */
#define AM_SD_REG_ERROR_INT_STATUS_EN  0x036u /* A2 §2.2.21, 16 bits                 */
#define AM_SD_REG_NORMAL_INT_SIGNAL_EN 0x038u /* A2 §2.2.22, 16 bits                 */
#define AM_SD_REG_ERROR_INT_SIGNAL_EN  0x03Au /* A2 §2.2.23, 16 bits                 */
#define AM_SD_REG_AUTO_CMD_ERROR       0x03Cu /* A2 §2.2.24, 16 bits                 */
#define AM_SD_REG_HOST_CONTROL2        0x03Eu /* A2 §2.2.25, 16 bits                 */
#define AM_SD_REG_CAPABILITIES         0x040u /* A2 §2.2.26, lower 32 bits           */
#define AM_SD_REG_HOST_VERSION         0x0FEu /* A2 §2.3.16, 16 bits                 */

/*
 * CONV-SD1: every access is a 32-bit access. A register narrower than 32
 * bits is reached through the 32-bit word that contains it: the word at
 * (offset & ~3), the field at bit (offset & 3) * 8. The lower offset holds
 * the lower bits, as A2's own multi-word registers are laid out (§2.2.7:
 * REP[31:0] at 010h, REP[63:32] at 014h) and as §1.7.1's byte-enable order
 * states for the data port ("according to little endian format").
 */
#define AM_SD_WORD(off)  ((off) & ~3u)
#define AM_SD_SHIFT(off) (((off) & 3u) * 8u)

/* A2 §2.1.1's register block, 000h-0FFh, as 32-bit words (spec §3.1). */
#define AM_SD_RPI4_AS_FOUND_WORDS 64u

/* ==================================================================== */
/* Bit fields                                                            */
/* ==================================================================== */

/* A2 §2.2.5 Transfer Mode (Table 2-8).
 *
 * A SINGLE-BLOCK transfer sets only the direction: DMA Enable (00), Block
 * Count Enable (01), Auto CMD Enable (03-02) and Multi / Single Block Select
 * (05) stay 0 - Table 2-9's "Single Transfer" (spec §4.2). Unchanged by
 * R0466.
 *
 * A COUNTED MULTI-BLOCK transfer (R0466, CONV-SD9; spec §3.1) sets Multi /
 * Single Block Select AND Block Count Enable with a non-zero Block Count -
 * Table 2-9's "Multiple Transfer" - and leaves Auto CMD Enable 00b. A2
 * §2.2.5 transcribed at Gate 3, bit by bit:
 *   05 Multi / Single Block Select: "This bit is set when issuing
 *      multiple-block transfer commands using DAT line. For any other
 *      commands, this bit shall be set to 0. If this bit is 0, it is not
 *      necessary to set the Block Count register. (Refer to Table 2-9)";
 *      1 = Multiple Block, 0 = Single Block.
 *   01 Block Count Enable: "This bit is used to enable the Block Count
 *      register, which is only relevant for multiple block transfers. When
 *      this bit is 0, the Block Count register is disabled, which is useful
 *      in executing an infinite transfer."; 1 = Enable, 0 = Disable.
 *   03-02 Auto CMD Enable stays 00b: CONV-SD9 ends the run with an EXPLICIT
 *      CMD12, because Auto CMD12 would need the Auto CMD Error interrupt
 *      (masked out of AM_SD_ERROR_STATUS_EN) and a new recovery flow. */
#define AM_SD_TM_DIR_READ          (1u << 4)   /* 04: 1 = Read (Card to Host) */
#define AM_SD_TM_BLOCK_COUNT_EN    (1u << 1)   /* 01: 1 = Enable (R0466)      */
#define AM_SD_TM_MULTI_BLOCK       (1u << 5)   /* 05: 1 = Multiple Block      */

/* A2 §2.2.6 Command (Table 2-10) and Table 2-11. */
#define AM_SD_CMD_INDEX_SHIFT      8u          /* 13-08 Command Index         */
/*
 * 07-06 Command Type, transcribed at Gate 3 from A2 §2.2.6 (R0466's owed
 * item; spec §3.2, I-abort). "There are three types of special commands:
 * Suspend, Resume and Abort. These bits shall be set to 00b for all other
 * commands." The encoding is 11b Abort ("CMD12, CMD52 for writing 'I/O
 * Abort' in CCCR"), 10b Resume, 01b Suspend, 00b Normal ("Other commands").
 *
 * "(3) Abort Command: ... If this command is set when executing a write
 * transfer, the Host Controller shall stop driving the DAT line. After
 * issuing the Abort command, the Host Driver should issue a software reset
 * to discard data in the Host Controller buffer. (Refer to 3.8 Abort
 * Transaction)".
 *
 * TWO READINGS RECORDED RATHER THAN SMOOTHED OVER (spec §3.2 says "the
 * DAT-line reset A2 §2.2.6(3) REQUIRES"):
 *   (a) the source says "should", not "shall";
 *   (b) it says "a software reset", not "the DAT-line reset". WHICH reset is
 *       named in A2 §3.8.2: "To discard data in the host controller buffer,
 *       set Software Reset For DAT Line to 1 in the Software Reset register
 *       in SD mode", and A2 §2.2.17's own list of what For DAT Line resets
 *       includes the Buffer Data Port register ("Buffer is cleared and
 *       initialized"), Buffer Write Enable, DAT Line Active and Command
 *       Inhibit (DAT). So the DAT-line reset is the right one, on §3.8.2's
 *       text rather than on §2.2.6's.
 * This driver issues it, keeping the specified behaviour; the wording is
 * corrected in the specification instead of being repeated here.
 */
#define AM_SD_CMD_TYPE_SHIFT       6u          /* 07-06 Command Type          */
#define AM_SD_CMD_TYPE_MASK        (0x3u << AM_SD_CMD_TYPE_SHIFT)
#define AM_SD_CMD_TYPE_NORMAL      (0x0u << AM_SD_CMD_TYPE_SHIFT) /* 00b      */
#define AM_SD_CMD_TYPE_ABORT       (0x3u << AM_SD_CMD_TYPE_SHIFT) /* 11b CMD12 */
#define AM_SD_CMD_DATA_PRESENT     (1u << 5)   /* 05 Data Present Select      */
#define AM_SD_CMD_INDEX_CHECK      (1u << 4)   /* 04 Command Index Check En.  */
#define AM_SD_CMD_CRC_CHECK        (1u << 3)   /* 03 Command CRC Check Enable */
#define AM_SD_CMD_RESP_MASK        0x3u        /* 01-00 Response Type Select  */
#define AM_SD_CMD_RESP_NONE        0x0u        /* 00 No Response              */
#define AM_SD_CMD_RESP_136         0x1u        /* 01 Response Length 136      */
#define AM_SD_CMD_RESP_48          0x2u        /* 10 Response Length 48       */
#define AM_SD_CMD_RESP_48_BUSY     0x3u        /* 11 48, check Busy after     */
/* Table 2-11, one row each. */
#define AM_SD_RESP_TYPE_NONE (AM_SD_CMD_RESP_NONE)
#define AM_SD_RESP_TYPE_R2   (AM_SD_CMD_RESP_136 | AM_SD_CMD_CRC_CHECK)
#define AM_SD_RESP_TYPE_R3   (AM_SD_CMD_RESP_48)
#define AM_SD_RESP_TYPE_R1   (AM_SD_CMD_RESP_48 | AM_SD_CMD_INDEX_CHECK | AM_SD_CMD_CRC_CHECK) /* R1, R6, R7 */
#define AM_SD_RESP_TYPE_R6   AM_SD_RESP_TYPE_R1
#define AM_SD_RESP_TYPE_R7   AM_SD_RESP_TYPE_R1
#define AM_SD_RESP_TYPE_R1B  (AM_SD_CMD_RESP_48_BUSY | AM_SD_CMD_INDEX_CHECK | AM_SD_CMD_CRC_CHECK)

/* A2 §2.2.9 Present State (Table 2-16). */
#define AM_SD_PS_CMD_INHIBIT_CMD   (1u << 0)   /* 00 Command Inhibit (CMD)    */
#define AM_SD_PS_CMD_INHIBIT_DAT   (1u << 1)   /* 01 Command Inhibit (DAT)    */
/*
 * 23-20 DAT[3:0] Line Signal Level, transcribed at Gate 3 for A2 §3.10.1
 * step (15) (R0466, spec §3.5): "This status is used to check the DAT line
 * level to recover from errors, and for debugging. This is especially useful
 * in detecting the busy signal level from DAT[0]." D23 = DAT[3] ... D20 =
 * DAT[0].
 */
#define AM_SD_PS_DAT_LEVEL_SHIFT   20u
#define AM_SD_PS_DAT_LEVEL_MASK    (0xFu << AM_SD_PS_DAT_LEVEL_SHIFT)

/* A2 §2.2.12 Power Control (Table 2-18). */
#define AM_SD_PWR_VDD1_3V3         (0x7u << 1) /* 03-01 = 111b, 3.3V (Typ.)   */
#define AM_SD_PWR_VDD1_ON          (1u << 0)   /* 00 SD Bus Power for VDD1    */

/* A2 §2.2.15 Clock Control (Table 2-21). */
#define AM_SD_CLK_INTERNAL_EN      (1u << 0)   /* 00 Internal Clock Enable    */
#define AM_SD_CLK_INTERNAL_STABLE  (1u << 1)   /* 01 Internal Clock Stable    */
#define AM_SD_CLK_SD_EN            (1u << 2)   /* 02 SD Clock Enable          */
#define AM_SD_CLK_FREQ_SHIFT       8u          /* 15-08 SDCLK Frequency Select */
#define AM_SD_CLK_UPPER_SHIFT      6u          /* 07-06 = divider bits 09-08  */
#define AM_SD_CLK_FIELD_MASK       0xFFC0u     /* 15-06                       */
#define AM_SD_CLK_DIV10_MAX        0x3FFu      /* 10-bit mode: 3FFh = 1/2046  */
#define AM_SD_CLK_DIV8_MAX         256u        /* 8-bit mode: 80h = /256      */

/* A2 §2.2.16 Timeout Control (Table 2-22). */
#define AM_SD_TIMEOUT_MASK         0xFu        /* 03-00 Data Timeout Counter  */
#define AM_SD_TIMEOUT_TMCLK_2_27   0xEu        /* 1110b, largest defined: CONV-SD7 */

/* A2 §2.2.17 Software Reset (Table 2-23). */
#define AM_SD_RST_ALL              (1u << 0)
#define AM_SD_RST_CMD              (1u << 1)
#define AM_SD_RST_DAT              (1u << 2)

/* A2 §2.2.18 Normal Interrupt Status (Table 2-24). */
#define AM_SD_INT_CMD_COMPLETE     (1u << 0)
#define AM_SD_INT_XFER_COMPLETE    (1u << 1)
#define AM_SD_INT_BUF_WRITE_READY  (1u << 4)
#define AM_SD_INT_BUF_READ_READY   (1u << 5)
#define AM_SD_INT_ERROR            (1u << 15)  /* ROC: any Error Int. Status bit */

/* A2 §2.2.19 Error Interrupt Status (Table 2-25). Bits 07-00 are the SD-mode
 * command and data errors and Current Limit Error; 08-11 belong to features
 * this driver never enables (Auto CMD, ADMA, tuning, response check) and
 * 15-12 are vendor-specific, of undefined meaning. */
#define AM_SD_EIS_CMD_TIMEOUT      (1u << 0)
#define AM_SD_EIS_CMD_CRC          (1u << 1)
#define AM_SD_EIS_CMD_END_BIT      (1u << 2)
#define AM_SD_EIS_CMD_INDEX        (1u << 3)
#define AM_SD_EIS_DATA_TIMEOUT     (1u << 4)
#define AM_SD_EIS_DATA_CRC         (1u << 5)
#define AM_SD_EIS_DATA_END_BIT     (1u << 6)
#define AM_SD_EIS_CURRENT_LIMIT    (1u << 7)
/* A2 §3.10.1 steps (2) and (5): the CMD-line errors D03-00 and the DAT-line
 * errors D06-04. Spec §4.1 step 7 resets the DAT line on the latter, or on
 * any bit outside both (I-SD9). */
#define AM_SD_EIS_CMD_LINE         0x000Fu
#define AM_SD_EIS_DAT_LINE         0x0070u

/* Spec §2 item 1: the Status Enables are set so the bits this driver polls
 * latch (A2 §2.2.20-2.2.21); the Signal Enables stay 0 (A2 §2.2.22-2.2.23). */
#define AM_SD_NORMAL_STATUS_EN (AM_SD_INT_CMD_COMPLETE | AM_SD_INT_XFER_COMPLETE | \
                                AM_SD_INT_BUF_WRITE_READY | AM_SD_INT_BUF_READ_READY)
#define AM_SD_ERROR_STATUS_EN  0x00FFu         /* 07-00, as above */

/* A2 §2.2.25 Host Control 2 (Figure 2-28; bit 03 on PDF p. 112). */
#define AM_SD_HC2_1V8_SIGNALING    (1u << 3)   /* 03 1.8V Signaling Enable    */

/* A2 §2.2.26 Capabilities (Table 2-34 and its Part 2). */
#define AM_SD_CAP_VOLTAGE_3V3      (1u << 24)  /* 24 Voltage Support 3.3V     */
#define AM_SD_CAP_BASE_CLOCK_SHIFT 8u          /* 15-08 Base Clock Frequency  */
#define AM_SD_CAP_BASE_CLOCK_8BIT  0xFFu       /* (2) Version 3.00: 8 bits    */
#define AM_SD_CAP_BASE_CLOCK_6BIT  0x3Fu       /* (1) 1.00/2.00: upper 2 bits not effective */
#define AM_SD_CAP_BASE_CLOCK_UNIT_HZ 1000000u  /* "Unit values are 1MHz"      */

/* A2 §2.3.16 Host Controller Version (Table 2-63). */
#define AM_SD_VER_SPEC_MASK        0xFFu       /* 07-00 Specification Version */
#define AM_SD_VER_3_00             0x02u       /* 02h = Version 3.00          */

/* ==================================================================== */
/* The card: PL                                                          */
/* ==================================================================== */

/* PL §4.3.14: SDHC and SDXC block length "fixed to 512 bytes". */
#define AM_SD_BLOCK_BYTES          512u
#define AM_SD_BLOCK_WORDS          (AM_SD_BLOCK_BYTES / 4u) /* 32-bit data port reads, CONV-SD1 */

/*
 * A2 §2.2.3's Block Count is 16 bits, so a count larger than this cannot be
 * programmed and must not be silently truncated (R0466, spec §3.6 item 5).
 * "The Host Driver shall set this register to a value between 1 and the
 * maximum block count"; Table 2-6 gives FFFFh = 65535 blocks.
 */
#define AM_SD_MAX_BLOCK_COUNT      65535u

/* PL §4.7.4, the command table: index, and the response type in brackets. */
#define AM_SD_CMD0                 0u   /* GO_IDLE_STATE       (-)   */
#define AM_SD_CMD2                 2u   /* ALL_SEND_CID        (R2)  */
#define AM_SD_CMD3                 3u   /* SEND_RELATIVE_ADDR  (R6)  */
#define AM_SD_CMD7                 7u   /* SELECT/DESELECT_CARD (R1b) */
#define AM_SD_CMD8                 8u   /* SEND_IF_COND        (R7)  */
#define AM_SD_CMD12                12u  /* STOP_TRANSMISSION   (R1b) */
#define AM_SD_CMD13                13u  /* SEND_STATUS         (R1)  */
#define AM_SD_CMD17                17u  /* READ_SINGLE_BLOCK   (R1)  */
#define AM_SD_CMD24                24u  /* WRITE_BLOCK         (R1)  */
/* PL Table 4-25 (class 4, Mandatory): "Continuously writes blocks of data
 * until a STOP_TRANSMISSION follows." R0466, CONV-SD9. */
#define AM_SD_CMD25                25u  /* WRITE_MULTIPLE_BLOCK (R1) */
#define AM_SD_CMD55                55u  /* APP_CMD             (R1)  */
#define AM_SD_ACMD41               41u  /* SD_SEND_OP_COND     (R3)  */

/* PL §4.3.13 Table 4-18 and §4.7.4: CMD8's argument, [11:8] voltage supplied
 * (VHS) and [7:0] check pattern. VHS 0001b = 2.7-3.6V; the pattern is "any
 * 8-bit pattern", and the specification chose 0xAA (spec §3.7 step 2). */
#define AM_SD_CMD8_VHS_2V7_3V6     0x1u
#define AM_SD_CMD8_CHECK_PATTERN   0xAAu
#define AM_SD_CMD8_ARG             ((AM_SD_CMD8_VHS_2V7_3V6 << 8) | AM_SD_CMD8_CHECK_PATTERN)
/* PL §4.9.6: R7 echoes both. The response's bits 19-16 (voltage) and 15-8
 * (pattern) are R[19:8], which A2 §2.2.7 Table 2-13 stores at REP[11:0]. */
#define AM_SD_R7_ECHO_MASK         0xFFFu

/* PL §5.1 Table 5-1 (OCR) and §4.2.3.1 / §4.7.4 (ACMD41's argument). */
#define AM_SD_OCR_3V2_3V3          (1u << 20)
#define AM_SD_OCR_3V3_3V4          (1u << 21)
#define AM_SD_OCR_S18R_S18A        (1u << 24)  /* never set here: 3.3 V only  */
#define AM_SD_OCR_XPC              (1u << 28)  /* never set here              */
#define AM_SD_OCR_HCS_CCS          (1u << 30)  /* HCS in, CCS out             */
#define AM_SD_OCR_BUSY             (1u << 31)  /* card power up status bit    */
/* Spec §3.7 step 3: HCS = 1, S18R = 0, XPC = 0, window = the 3.2-3.4 V bits. */
#define AM_SD_ACMD41_ARG           (AM_SD_OCR_HCS_CCS | AM_SD_OCR_3V2_3V3 | AM_SD_OCR_3V3_3V4)

/* PL §4.10.1 Table 4-42 (Card Status, PDF pp. 147-148): the Error-type (E)
 * bits 31-26, 24-19, 16, 15 and 3. The S-type bits (25, 14, 13, 12-9
 * CURRENT_STATE, 8, 6, 5) and the reserved bits are not errors. Checked only
 * where the Response is a full card status - R1 and R1b (spec §4.1 step 6);
 * R6 carries a subset in other positions (PL §4.9.5). */
#define AM_SD_CARD_STATUS_ERRORS   0xFDF98008u

/*
 * PL Table 4-42, bits 12:9 CURRENT_STATE, an S-TYPE field: "The state of the
 * card when receiving the command. ... The four bits are interpreted as a
 * binary coded number between 0 and 15." 0 = idle, 1 = ready, 2 = ident,
 * 3 = stby, 4 = tran, 5 = data, 6 = rcv, 7 = prg, 8 = dis.
 *
 * R0466 (CONV-SD9, spec §3.3): after a run's CMD12 the card goes
 * rcv -> prg -> tran (PL Table 4-35), and the CMD13 that closes the call
 * must read `tran`. It is checked SEPARATELY from the E-bit mask above,
 * which deliberately does not cover S-type bits - folding it into
 * `card-status` would make a capture report a card-reported error where the
 * card reported none.
 */
#define AM_SD_CARD_STATE_SHIFT     9u
#define AM_SD_CARD_STATE_MASK      0xFu
#define AM_SD_CARD_STATE_TRAN      4u

/* PL §4.9.5: R6's argument field [31:16] is the new RCA; A2 Table 2-13
 * stores R[39:8] at REP[31:0]. CMD7 and CMD55 carry the RCA in [31:16]
 * (PL §4.7.4). */
#define AM_SD_RCA_SHIFT            16u

/* ==================================================================== */
/* Clocks and timeouts                                                   */
/* ==================================================================== */

#define AM_SD_ID_CLOCK_TARGET_HZ   400000u   /* spec §3.3; PL §4.2.1, §4.4    */
#define AM_SD_ID_CLOCK_MIN_HZ      200000u   /* CONV-SD1: no SD clock below   */
#define AM_SD_DATA_CLOCK_MAX_HZ    25000000u /* A2 §2.2.15 "25 MHz in normal speed mode"; CONV-SD5 */
#define AM_SD_CONV_SD1_SLOW_HZ     400000u   /* CONV-SD1: pause at or below   */
#define AM_SD_CONV_SD1_PAUSE_CLOCKS 4u       /* CONV-SD1: four clock periods  */
#define AM_SD_POWER_UP_MIN_US      1000u     /* PL §6.4.1.1 "within 1ms"      */
#define AM_SD_POWER_UP_CLOCKS      74u       /* PL §6.4.1.1 "up to 74 clocks" */
#define AM_SD_TRAILING_CLOCKS      8u        /* PL §4.4 "8 (eight) clock cycles" */
#define AM_SD_TIMEOUT_RESET_US     150000u   /* CONV-SD6: A2 §3.2.1's 150 ms reused */
#define AM_SD_TIMEOUT_CLOCK_US     150000u   /* A2 §3.2.1 step (4), §3.2.3 (5) */
#define AM_SD_TIMEOUT_CMD_US       100000u   /* CONV-SD6                      */
#define AM_SD_TIMEOUT_XFER_US      500000u   /* CONV-SD6; A2 §2.2.16 note     */
/*
 * CONV-SD6' (R0466, spec §2.3, §3.4): 1 s for EXACTLY THREE waits, all on
 * the write path - Buffer Write Ready per block inside a run, the write's
 * Transfer Complete, and CMD12's R1b busy. Everything else keeps the 500 ms
 * above: Buffer Read Ready, the read path's Transfer Complete, CMD7's R1b
 * busy, Command Inhibit (DAT) and the inhibit wait before a clock stop.
 *
 * WHY, from PL §4.6.2.2, transcribed at Gate 3: "There are two types of
 * busies in a multiple block write operation. (1) Write busy at block gap
 * (without CMD12) is maximum 250ms (2) Write busy after CMD12 is maximum
 * 250ms (500ms for SDXC and SDUC)", with a card allowed "up to 500ms" for
 * "a) The last busy in any write operation ... including single and multiple
 * block write" and for a block-gap busy that "spans across the physical
 * block boundary". Its Application Notes then say: "It is strongly
 * recommended for hosts to implement more than 500ms timeout value even if
 * the card indicates the 250ms maximum busy length." CONV-SD6's 500 ms sits
 * exactly on the boundary the PL tells hosts to exceed.
 */
#define AM_SD_TIMEOUT_WRITE_US     1000000u  /* CONV-SD6'; PL §4.6.2.2        */
#define AM_SD_ACMD41_TIMEOUT_US    1000000u  /* PL §4.2.3 "within 1 second"   */
#define AM_SD_ACMD41_INTERVAL_US   50000u    /* A2 §3.6 (23), PL §4.4: "less than 50ms" */
#define AM_SD_US_PER_S             1000000u

/* ==================================================================== */
/* Return codes: a closed, named set (spec §1.1, §6)                      */
/* ==================================================================== */

enum {
    AM_SD_OK = 0,
    AM_SD_ERR_ARGUMENT,             /* NULL pointer, or lba + count overflows       */
    AM_SD_ERR_NOT_READY,            /* read/write before a successful init          */
    AM_SD_ERR_SIGNALING_1V8,        /* refusal: 1.8V Signaling Enable found set     */
    AM_SD_ERR_RESET_TIMEOUT,        /* a Software Reset bit not back to 0 in 150 ms */
    AM_SD_ERR_BASE_CLOCK_ZERO,      /* refusal: Capabilities and mailbox both 0     */
    AM_SD_ERR_ID_CLOCK_RANGE,       /* refusal: identification clock not 200-400 kHz */
    AM_SD_ERR_DATA_CLOCK_RANGE,     /* no divisor gives <= 25 MHz                   */
    AM_SD_ERR_CLOCK_STABLE_TIMEOUT, /* Internal Clock Stable not set in 150 ms      */
    AM_SD_ERR_NO_3V3,               /* refusal: Voltage Support 3.3V is 0           */
    AM_SD_ERR_CMD_INHIBIT_TIMEOUT,  /* Command Inhibit (CMD) not 0 in 100 ms        */
    AM_SD_ERR_DAT_INHIBIT_TIMEOUT,  /* Command Inhibit (DAT) not 0 in 500 ms        */
    AM_SD_ERR_CMD_TIMEOUT,          /* no Command Complete in 100 ms                */
    AM_SD_ERR_CMD_ERROR,            /* Error Interrupt Status non-zero, command phase */
    AM_SD_ERR_BUSY_TIMEOUT,         /* R1b: no Transfer Complete in 500 ms          */
    AM_SD_ERR_BUFFER_TIMEOUT,       /* no Buffer Read/Write Ready in 500 ms         */
    AM_SD_ERR_TRANSFER_TIMEOUT,     /* no Transfer Complete in 500 ms               */
    AM_SD_ERR_DATA_ERROR,           /* Error Interrupt Status non-zero, data phase  */
    AM_SD_ERR_NO_CMD8_RESPONSE,     /* refusal: a Version 1.x card, so SDSC (CONV-SD4) */
    AM_SD_ERR_CMD8_ECHO,            /* refusal: CMD8 echo or CRC bad twice          */
    AM_SD_ERR_ACMD41_TIMEOUT,       /* refusal: busy for 1 s from the first ACMD41  */
    AM_SD_ERR_ACMD41_INTERVAL,      /* two ACMD41s 50 ms or more apart              */
    AM_SD_ERR_SDSC,                 /* refusal: CCS = 0 (CONV-SD4)                  */
    AM_SD_ERR_RCA_ZERO,             /* CMD3 published RCA 0 twice                   */
    AM_SD_ERR_CARD_STATUS,          /* an R1/R1b card status with an E bit set      */
    AM_SD_ERR_STATE_NOT_TRAN,       /* R0466: CMD13's CURRENT_STATE is not `tran`   */
    AM_SD_ERR_COUNT
};

/* Where a failure happened (spec §6: "the step"). */
enum {
    AM_SD_STEP_NONE = 0,
    AM_SD_STEP_AS_FOUND,
    AM_SD_STEP_RESET,
    AM_SD_STEP_CLOCK_ID,
    AM_SD_STEP_POWER,
    AM_SD_STEP_CMD0,
    AM_SD_STEP_CMD8,
    AM_SD_STEP_CMD55,
    AM_SD_STEP_ACMD41,
    AM_SD_STEP_CMD2,
    AM_SD_STEP_CMD3,
    AM_SD_STEP_CMD7,
    AM_SD_STEP_CLOCK_DATA,
    AM_SD_STEP_READ,
    AM_SD_STEP_WRITE,
    AM_SD_STEP_CMD12,               /* R0466: the explicit abort ending a run   */
    AM_SD_STEP_CMD13,               /* spec §4.3: the status check after a call */
    AM_SD_STEP_COUNT
};

/* ==================================================================== */
/* Types                                                                 */
/* ==================================================================== */

/*
 * The controller as the logic sees it. Offsets are A2 offsets, always
 * word-aligned (AM_SD_WORD); every access is 32 bits (CONV-SD1). now_us is
 * the generic timer in microseconds (spec §2 item 6). barrier brackets every
 * service call (spec §2 item 5).
 */
typedef struct am_sd_rpi4_port {
    uint32_t (*read32)(void *ctx, uint32_t offset);
    void     (*write32)(void *ctx, uint32_t offset, uint32_t value);
    uint64_t (*now_us)(void *ctx);
    void     (*barrier)(void *ctx);
    void     *ctx;
} am_sd_rpi4_port_t;

/* The raw values that decided a failure (spec §6). */
typedef struct am_sd_rpi4_error {
    int      code;           /* AM_SD_ERR_*                                   */
    int      step;           /* AM_SD_STEP_*                                  */
    uint32_t cmd;            /* the command index in flight, or 0             */
    uint32_t present_state;  /* A2 §2.2.9, read at the failure                */
    uint32_t int_status;     /* 030h word: Normal [15:0], Error [31:16]       */
    uint32_t response;       /* A2 §2.2.7 REP[31:0], read at the failure      */
    int      reset_timeout;  /* the error path's line reset itself timed out  */
    /*
     * R0466 (spec §3.6 item 3, I-lba): the LBA of the block the failure
     * happened at, 0 when no block was in flight. Over a run of up to 1,760
     * blocks the difference between "the run failed" and "block 1,412
     * failed" is the difference between a readable capture and an unreadable
     * one (R0463 §6: the output is an instrument).
     */
    uint32_t lba;
} am_sd_rpi4_error_t;

typedef struct am_sd_rpi4 {
    /* IN: the mailbox EMMC2 clock 0x0000000c rate in Hz, set by the stage
     * before init. Used only when Capabilities' base clock reads 0 (A2
     * §3.2.1 step (1), spec §3.3). Init preserves it. */
    uint32_t mbox_base_clock_hz;

    /* Everything below is (re)written by init. */
    const am_sd_rpi4_port_t *port;
    int      ready;              /* init succeeded; read/write allowed        */
    uint32_t host_control2_as_found; /* A2 §2.2.25, before the first write    */
    uint32_t host_version;       /* A2 §2.3.16 Specification Version Number   */
    uint32_t capabilities;       /* A2 §2.2.26, lower 32 bits, after reset    */
    uint32_t base_clock_hz;
    int      base_clock_from_mailbox;
    uint32_t id_clock_hz;        /* identification SD clock, as programmed    */
    uint32_t data_clock_hz;      /* data SD clock, as programmed              */
    uint32_t clock_hz;           /* SD clock supplied now; 0 = none (CONV-SD1) */
    uint32_t ocr;                /* ACMD41's last R3                          */
    uint32_t rca;
    uint32_t cmd8_attempts;
    uint32_t acmd41_count;
    uint64_t init_us;            /* init's duration, identification included  */
    am_sd_rpi4_error_t last_error;
} am_sd_rpi4_t;

/* ==================================================================== */
/* Interface (spec §1.1)                                                 */
/* ==================================================================== */

/* Part 2, the MMIO port. 0 = card ready, otherwise an AM_SD_ERR_* code with
 * sd->last_error filled. */
int  am_sd_rpi4_init(am_sd_rpi4_t *sd);
/* One block at a time (spec §4.2), the wait hook after every block. */
int  am_sd_rpi4_read(am_sd_rpi4_t *sd, uint32_t lba, uint8_t *buf, uint32_t count);
int  am_sd_rpi4_write(am_sd_rpi4_t *sd, uint32_t lba, const uint8_t *buf, uint32_t count);
/* The storage driver's own hook (ADR-0059 D3): called on every poll of a
 * status bit, inside every timed wait, and after every block. NULL
 * uninstalls. */
void am_sd_rpi4_set_wait_hook(void (*hook)(void *), void *ctx);

/* Part 2: boot 1's pre-touch dump (spec §3.1): the 64 words of 000h-0FFh,
 * READ ONLY, as found, bracketed by barriers. Call before am_sd_rpi4_init. */
void am_sd_rpi4_read_as_found(uint32_t out[AM_SD_RPI4_AS_FOUND_WORDS]);
/* 1.8V Signaling Enable in such a dump (A2 §2.2.25 at 03Eh, bit 3). */
#define AM_SD_AS_FOUND_1V8(words) \
    (((words)[AM_SD_WORD(AM_SD_REG_HOST_CONTROL2) / 4u] >> \
      (AM_SD_SHIFT(AM_SD_REG_HOST_CONTROL2) + 3u)) & 1u)

/*
 * Part 1, what the host unit drives. These exist because the logic is
 * host-tested against a fake controller (Gate 3); the stage uses the part-2
 * entry points above.
 */
int  am_sd_rpi4_init_port(am_sd_rpi4_t *sd, const am_sd_rpi4_port_t *port);
void am_sd_rpi4_read_as_found_port(const am_sd_rpi4_port_t *port,
                                   uint32_t out[AM_SD_RPI4_AS_FOUND_WORDS]);

/*
 * A2 §2.2.15: "choose the smallest possible divisor which results in a clock
 * frequency that is less than or equal to the target frequency". ten_bit
 * selects the 10-bit Divided Clock Mode (Host Controller Version >= 3.00,
 * divisor 2N, N = 0 meaning the base clock) or else the 8-bit mode (divisors
 * 1, 2, 4, ... 256). On success writes the Clock Control field (bits 15-06)
 * and the resulting frequency, floor(base / divisor), and returns 0. Returns
 * AM_SD_ERR_BASE_CLOCK_ZERO for a zero base, or AM_SD_ERR_DATA_CLOCK_RANGE
 * when no allowed divisor reaches the target.
 */
int  am_sd_rpi4_divider(uint32_t base_hz, uint32_t target_hz, int ten_bit,
                        uint32_t *field, uint32_t *freq_hz);

/* The spelling of a code, for the stage's line; "?" outside the set. */
const char *am_sd_rpi4_error_name(int code);

#endif /* AMINDS_HAL_RPI4_AM_SD_RPI4_H */
