/*
 * am_sd_rpi4.c - R0463 (ADR-0059 D2/D3/D9; specs/sd_storage_path.md §1.1,
 * §2-§4): the EMMC2 block device. The header carries the sources, the
 * hypotheses, the conventions and the register map; this file cites the
 * specification step each statement implements.
 *
 * Part 1 (the logic) reaches the controller only through sd->port. Part 2
 * (the MMIO port) is at the end of the file.
 *
 * NO PRINT, NO MAILBOX (spec §1.1, ADR-0059 D3): failures are recorded in
 * sd->last_error for the stage to print.
 */
#include "am_sd_rpi4.h"

/* ==================================================================== */
/* PART 1 - THE LOGIC                                                    */
/* ==================================================================== */

/* The poll results. */
#define SD_POLL_READY   0
#define SD_POLL_TIMEOUT 1
#define SD_POLL_ERROR   2

/* The three shapes of transaction (A2 §3.7). */
enum { SD_NO_DATA = 0, SD_DATA_READ, SD_DATA_WRITE };

/* The 32-bit word at 02Ch holds Clock Control [15:0], Timeout Control
 * [23:16] and Software Reset [31:24]. Software Reset is RWAC: a read-modify-
 * write of the word must never write a 1 there by accident. */
#define SD_WORD_2C_KEEP 0x00FFFFFFu

static void (*g_sd_wait_hook)(void *);
static void *g_sd_wait_hook_ctx;

void am_sd_rpi4_set_wait_hook(void (*hook)(void *), void *ctx)
{
    g_sd_wait_hook = hook;
    g_sd_wait_hook_ctx = ctx;
}

static void sd_hook(void)
{
    if (g_sd_wait_hook != NULL) {
        g_sd_wait_hook(g_sd_wait_hook_ctx);
    }
}

static uint64_t sd_now(const am_sd_rpi4_t *sd)
{
    return sd->port->now_us(sd->port->ctx);
}

static uint32_t sd_rd(const am_sd_rpi4_t *sd, uint32_t reg)
{
    return sd->port->read32(sd->port->ctx, AM_SD_WORD(reg));
}

static uint32_t sd_ceil_div(uint64_t num, uint64_t den)
{
    return (uint32_t)((num + den - 1u) / den);
}

/* A timed wait (spec §2 items 2 and 6): the hook on every iteration. */
static void sd_wait_us(am_sd_rpi4_t *sd, uint32_t us)
{
    uint64_t t0 = sd_now(sd);

    while (sd_now(sd) - t0 < (uint64_t)us) {
        sd_hook();
    }
}

/*
 * CONV-SD1's pause after a register write: four SD clock periods, rounded up
 * to the microsecond, while the SD clock is at or below 400 kHz. With no SD
 * clock supplied (sd->clock_hz == 0: before the first SD Clock Enable, or
 * while the clock is stopped for a change) the period is unknown, and the
 * longest period CONV-SD1 permits - its 200 kHz minimum - is used (spec §2
 * item 4, I-SD7).
 */
static uint32_t sd_conv_sd1_pause_us(uint32_t clock_hz)
{
    uint32_t f = (clock_hz == 0u) ? AM_SD_ID_CLOCK_MIN_HZ : clock_hz;

    if (f > AM_SD_CONV_SD1_SLOW_HZ) {
        return 0u;
    }
    return sd_ceil_div((uint64_t)AM_SD_CONV_SD1_PAUSE_CLOCKS * AM_SD_US_PER_S, f);
}

/* Every register write: 32 bits (CONV-SD1), then CONV-SD1's pause. */
static void sd_wr(am_sd_rpi4_t *sd, uint32_t reg, uint32_t word)
{
    uint32_t pause;

    sd->port->write32(sd->port->ctx, AM_SD_WORD(reg), word);
    pause = sd_conv_sd1_pause_us(sd->clock_hz);
    if (pause != 0u) {
        sd_wait_us(sd, pause);
    }
}

/* Record a failure with the raw values that decided it (spec §6). */
static int sd_fail(am_sd_rpi4_t *sd, int code, int step, uint32_t cmd,
                   uint32_t int_status)
{
    sd->last_error.code = code;
    sd->last_error.step = step;
    sd->last_error.cmd = cmd;
    sd->last_error.present_state = sd_rd(sd, AM_SD_REG_PRESENT_STATE);
    sd->last_error.int_status = int_status;
    sd->last_error.response = sd_rd(sd, AM_SD_REG_RESPONSE0);
    sd->last_error.reset_timeout = 0;
    return code;
}

/*
 * Poll a register until (value & mask) == want. The hook runs after every
 * read that is not ready (spec §2 item 2). When the timeout has run out the
 * register is read once more, so time spent in the hook cannot turn a ready
 * register into a timeout.
 */
static int sd_poll_reg(am_sd_rpi4_t *sd, uint32_t reg, uint32_t mask,
                       uint32_t want, uint32_t timeout_us, uint32_t *value)
{
    uint64_t t0 = sd_now(sd);
    int out_of_time = 0;

    for (;;) {
        uint32_t v = sd_rd(sd, reg);

        *value = v;
        if ((v & mask) == want) {
            return SD_POLL_READY;
        }
        if (out_of_time) {
            return SD_POLL_TIMEOUT;
        }
        sd_hook();
        if (sd_now(sd) - t0 >= (uint64_t)timeout_us) {
            out_of_time = 1;
        }
    }
}

/*
 * Poll the 030h word (Normal Interrupt Status [15:0], Error Interrupt Status
 * [31:16]) until one of `bits` is set, or an error is reported.
 *
 * Priorities, from A2 §2.2.18: Transfer Complete "has higher priority than
 * Data Timeout Error" (bit 01's table: 1 with either value of Data Timeout
 * Error means the command completed); Command Timeout Error has higher
 * priority than Command Complete (bit 00's table). Any other Error Interrupt
 * Status bit is an error.
 */
static int sd_poll_int(am_sd_rpi4_t *sd, uint32_t bits, uint32_t timeout_us,
                       uint32_t *status)
{
    uint64_t t0 = sd_now(sd);
    int out_of_time = 0;

    for (;;) {
        uint32_t v = sd_rd(sd, AM_SD_REG_NORMAL_INT_STATUS);
        uint32_t err = v >> 16;

        *status = v;
        if ((bits & AM_SD_INT_XFER_COMPLETE) != 0u
            && (v & AM_SD_INT_XFER_COMPLETE) != 0u
            && (err & ~AM_SD_EIS_DATA_TIMEOUT) == 0u) {
            return SD_POLL_READY;
        }
        if (err != 0u || (v & AM_SD_INT_ERROR) != 0u) {
            return SD_POLL_ERROR;
        }
        if ((v & bits) != 0u) {
            return SD_POLL_READY;
        }
        if (out_of_time) {
            return SD_POLL_TIMEOUT;
        }
        sd_hook();
        if (sd_now(sd) - t0 >= (uint64_t)timeout_us) {
            out_of_time = 1;
        }
    }
}

/*
 * Spec §4.1 step 7: Error Interrupt Status non-zero. Record the named error,
 * then reset the lines by the saved status (A2 §3.10.1): For CMD Line always
 * (I-SD9); For DAT Line on a DAT-line error D06-04 (step (5)), on any bit
 * A2 §3.10.1 does not name (I-SD9), or for a data command. Then clear the
 * error status by writing its bits back as 1 (steps (8)-(9): saved, then
 * cleared). No retry (spec §4.1 step 8). Step 6's card-status refusal takes
 * the same path with no bit set, so data_cmd alone decides its DAT line.
 */
static int sd_error_path(am_sd_rpi4_t *sd, int code, int step, uint32_t cmd,
                         uint32_t status, int data_cmd)
{
    const uint32_t shift = AM_SD_SHIFT(AM_SD_REG_SOFTWARE_RESET);
    const uint32_t err = status >> 16;
    const int dat_line = data_cmd || (err & AM_SD_EIS_DAT_LINE) != 0u
                       || (err & ~(AM_SD_EIS_CMD_LINE | AM_SD_EIS_DAT_LINE)) != 0u;
    const uint32_t lines = (AM_SD_RST_CMD | (dat_line ? AM_SD_RST_DAT : 0u)) << shift;
    uint32_t v;

    (void)sd_fail(sd, code, step, cmd, status);
    v = sd_rd(sd, AM_SD_REG_SOFTWARE_RESET) & SD_WORD_2C_KEEP;
    sd_wr(sd, AM_SD_REG_SOFTWARE_RESET, v | lines);
    if (sd_poll_reg(sd, AM_SD_REG_SOFTWARE_RESET, lines, 0u,
                    AM_SD_TIMEOUT_RESET_US, &v) != SD_POLL_READY) {
        sd->last_error.reset_timeout = 1;
    }
    sd_wr(sd, AM_SD_REG_NORMAL_INT_STATUS, status & 0xFFFF0000u);
    return code;
}

/*
 * One command (spec §4.1; A2 §3.7.1.1-3.7.1.2), and the command phase of a
 * data transaction (spec §4.2 [(1)-(8)]; A2 §3.7.2.1).
 */
static int sd_command(am_sd_rpi4_t *sd, int step, uint32_t index,
                      uint32_t argument, uint32_t resp_type, int data,
                      uint32_t *response)
{
    const int busy = (resp_type & AM_SD_CMD_RESP_MASK) == AM_SD_CMD_RESP_48_BUSY;
    const uint32_t command = (index << AM_SD_CMD_INDEX_SHIFT) | resp_type
                           | ((data != SD_NO_DATA) ? AM_SD_CMD_DATA_PRESENT : 0u);
    const uint32_t mode = (data == SD_DATA_READ) ? AM_SD_TM_DIR_READ : 0u;
    uint32_t v;
    int pr;

    /* Step 1 [A2 3.7.1.1 (1)]: Command Inhibit (CMD) to 0; with busy or data,
     * also Command Inhibit (DAT) [(2)-(4)]. */
    if (sd_poll_reg(sd, AM_SD_REG_PRESENT_STATE, AM_SD_PS_CMD_INHIBIT_CMD, 0u,
                    AM_SD_TIMEOUT_CMD_US, &v) != SD_POLL_READY) {
        return sd_fail(sd, AM_SD_ERR_CMD_INHIBIT_TIMEOUT, step, index,
                       sd_rd(sd, AM_SD_REG_NORMAL_INT_STATUS));
    }
    if ((busy || data != SD_NO_DATA)
        && sd_poll_reg(sd, AM_SD_REG_PRESENT_STATE, AM_SD_PS_CMD_INHIBIT_DAT, 0u,
                       AM_SD_TIMEOUT_XFER_US, &v) != SD_POLL_READY) {
        return sd_fail(sd, AM_SD_ERR_DAT_INHIBIT_TIMEOUT, step, index,
                       sd_rd(sd, AM_SD_REG_NORMAL_INT_STATUS));
    }

    /* Step 2. CONV-SD1: BLOCK_SIZE and BLOCK_COUNT are one 32-bit write, and
     * TRANSFER_MODE goes out with COMMAND in the next. The order is A2
     * Figure 3-13's [(1)(2)] block size and count, [(3)] argument, [(4)(5)]
     * transfer mode and command. Block Size 512, Block Count 1 (spec §4.2);
     * a command without data leaves both unwritten and Transfer Mode 0. */
    if (data != SD_NO_DATA) {
        sd_wr(sd, AM_SD_REG_BLOCK_SIZE,
              AM_SD_BLOCK_BYTES | (1u << AM_SD_SHIFT(AM_SD_REG_BLOCK_COUNT)));
    }
    sd_wr(sd, AM_SD_REG_ARGUMENT, argument);
    sd_wr(sd, AM_SD_REG_TRANSFER_MODE,
          mode | (command << AM_SD_SHIFT(AM_SD_REG_COMMAND)));

    /* Step 3: Command Complete, 100 ms (CONV-SD6). */
    pr = sd_poll_int(sd, AM_SD_INT_CMD_COMPLETE, AM_SD_TIMEOUT_CMD_US, &v);
    if (pr == SD_POLL_ERROR) {
        return sd_error_path(sd, AM_SD_ERR_CMD_ERROR, step, index, v,
                             data != SD_NO_DATA);
    }
    if (pr == SD_POLL_TIMEOUT) {
        return sd_fail(sd, AM_SD_ERR_CMD_TIMEOUT, step, index, v);
    }

    /* Step 4 [A2 3.7.1.2 (2)(3)]: clear by writing 1, then the Response. */
    sd_wr(sd, AM_SD_REG_NORMAL_INT_STATUS, AM_SD_INT_CMD_COMPLETE);
    *response = sd_rd(sd, AM_SD_REG_RESPONSE0);

    /* Step 5 [A2 3.7.1.2 (5)(6)]: R1b waits for Transfer Complete, 500 ms. */
    if (busy) {
        pr = sd_poll_int(sd, AM_SD_INT_XFER_COMPLETE, AM_SD_TIMEOUT_XFER_US, &v);
        if (pr == SD_POLL_ERROR) {
            return sd_error_path(sd, AM_SD_ERR_CMD_ERROR, step, index, v, 0);
        }
        if (pr == SD_POLL_TIMEOUT) {
            return sd_fail(sd, AM_SD_ERR_BUSY_TIMEOUT, step, index, v);
        }
        sd_wr(sd, AM_SD_REG_NORMAL_INT_STATUS,
              AM_SD_INT_XFER_COMPLETE | (v & ((uint32_t)AM_SD_EIS_DATA_TIMEOUT << 16)));
    }
    return AM_SD_OK;
}

/*
 * Spec §4.1 step 6 [A2 3.7.1.2 (7)-(9)]: an R1 or R1b Response is the card
 * status (PL §4.10.1). Any Error-type bit of Table 4-42 is a Response Contents
 * Error: card-status, through step 7's resets, the raw Response recorded by
 * sd_fail, no retry. Called at the R1/R1b call sites, not inside sd_command:
 * R6 and R7 share R1's Command-register response type (A2 Table 2-11) but not
 * its contents (PL §4.9.5, §4.9.6).
 */
static int sd_card_status(am_sd_rpi4_t *sd, int step, uint32_t index,
                          uint32_t response, int dat_line)
{
    if ((response & AM_SD_CARD_STATUS_ERRORS) == 0u) {
        return AM_SD_OK;
    }
    return sd_error_path(sd, AM_SD_ERR_CARD_STATUS, step, index,
                         sd_rd(sd, AM_SD_REG_NORMAL_INT_STATUS), dat_line);
}

int am_sd_rpi4_divider(uint32_t base_hz, uint32_t target_hz, int ten_bit,
                       uint32_t *field, uint32_t *freq_hz)
{
    uint64_t divisor;

    if (field == NULL || freq_hz == NULL) {
        return AM_SD_ERR_ARGUMENT;
    }
    if (base_hz == 0u) {
        return AM_SD_ERR_BASE_CLOCK_ZERO;
    }
    if (target_hz == 0u) {
        return AM_SD_ERR_DATA_CLOCK_RANGE;
    }
    if (ten_bit) {
        /* 10-bit Divided Clock Mode: N = 0 is the base clock, N >= 1 is
         * 1/2N. The smallest N with base <= target * 2N is
         * ceil(base / (2 * target)). */
        uint64_t n = 0u;

        divisor = 1u;
        if ((uint64_t)base_hz > (uint64_t)target_hz) {
            n = ((uint64_t)base_hz + 2u * (uint64_t)target_hz - 1u)
              / (2u * (uint64_t)target_hz);
            if (n > AM_SD_CLK_DIV10_MAX) {
                return AM_SD_ERR_DATA_CLOCK_RANGE;
            }
            divisor = 2u * n;
        }
        *field = ((uint32_t)(n & 0xFFu) << AM_SD_CLK_FREQ_SHIFT)
               | ((uint32_t)((n >> 8) & 0x3u) << AM_SD_CLK_UPPER_SHIFT);
    } else {
        /* 8-bit Divided Clock Mode: 00h is the base clock, 01h /2, 02h /4,
         * ... 80h /256 - the register holds divisor / 2. */
        divisor = 1u;
        while ((uint64_t)base_hz > (uint64_t)target_hz * divisor) {
            divisor *= 2u;
            if (divisor > AM_SD_CLK_DIV8_MAX) {
                return AM_SD_ERR_DATA_CLOCK_RANGE;
            }
        }
        *field = (uint32_t)(divisor / 2u) << AM_SD_CLK_FREQ_SHIFT;
    }
    *freq_hz = (uint32_t)((uint64_t)base_hz / divisor);
    return AM_SD_OK;
}

/* Poll Internal Clock Stable, 150 ms (A2 §3.2.1 (4), §3.2.3 (5)). */
static int sd_clock_stable(am_sd_rpi4_t *sd, int step)
{
    uint32_t v;

    if (sd_poll_reg(sd, AM_SD_REG_CLOCK_CONTROL, AM_SD_CLK_INTERNAL_STABLE,
                    AM_SD_CLK_INTERNAL_STABLE, AM_SD_TIMEOUT_CLOCK_US, &v)
        != SD_POLL_READY) {
        return sd_fail(sd, AM_SD_ERR_CLOCK_STABLE_TIMEOUT, step, 0u,
                       sd_rd(sd, AM_SD_REG_NORMAL_INT_STATUS));
    }
    return AM_SD_OK;
}

/* A2 §3.2.2 (1): SD Clock Enable; the SD clock is now supplied. */
static void sd_clock_supply(am_sd_rpi4_t *sd, uint32_t freq_hz)
{
    uint32_t v = sd_rd(sd, AM_SD_REG_CLOCK_CONTROL) & SD_WORD_2C_KEEP;

    sd_wr(sd, AM_SD_REG_CLOCK_CONTROL, v | AM_SD_CLK_SD_EN);
    sd->clock_hz = freq_hz;
}

/* Spec §3.7, A2 §3.6 memory path, PL §4.2.2-4.2.3. */
static int sd_identify(am_sd_rpi4_t *sd)
{
    uint32_t resp = 0u;
    uint64_t t_first = 0u;
    uint64_t t_prev = 0u;
    int attempt;
    int rc;

    /* Steps 1-2: CMD0, CMD8; a bad echo retries both once (A2 §3.6 (4)). */
    for (attempt = 0; ; attempt++) {
        sd->cmd8_attempts++;
        rc = sd_command(sd, AM_SD_STEP_CMD0, AM_SD_CMD0, 0u, AM_SD_RESP_TYPE_NONE,
                        SD_NO_DATA, &resp);
        if (rc != AM_SD_OK) {
            return rc;
        }
        rc = sd_command(sd, AM_SD_STEP_CMD8, AM_SD_CMD8, AM_SD_CMD8_ARG,
                        AM_SD_RESP_TYPE_R7, SD_NO_DATA, &resp);
        if (rc == AM_SD_OK && (resp & AM_SD_R7_ECHO_MASK) == AM_SD_CMD8_ARG) {
            break;
        }
        if (rc == AM_SD_ERR_CMD_ERROR) {
            uint32_t eis = sd->last_error.int_status >> 16;

            /* A2 Table 2-26: Command Timeout Error without Command CRC Error
             * is "Response Timeout Error" - no response. A Version 1.x card,
             * which is SDSC: refused (spec §3.7 step 2, CONV-SD4). */
            if ((eis & (AM_SD_EIS_CMD_TIMEOUT | AM_SD_EIS_CMD_CRC)) == AM_SD_EIS_CMD_TIMEOUT) {
                sd->last_error.code = AM_SD_ERR_NO_CMD8_RESPONSE;
                return AM_SD_ERR_NO_CMD8_RESPONSE;
            }
        } else if (rc != AM_SD_OK) {
            return rc;   /* the controller failed; the card did not answer */
        }
        /* A response that does not echo VHS and the pattern, or one the
         * controller reported with a CRC, end-bit or index error. */
        if (attempt >= 1) {
            if (rc == AM_SD_OK) {
                return sd_fail(sd, AM_SD_ERR_CMD8_ECHO, AM_SD_STEP_CMD8, AM_SD_CMD8,
                               sd_rd(sd, AM_SD_REG_NORMAL_INT_STATUS));
            }
            sd->last_error.code = AM_SD_ERR_CMD8_ECHO;
            return AM_SD_ERR_CMD8_ECHO;
        }
    }

    /* Step 3: ACMD41 = CMD55 (RCA 0, R1) then CMD41 (R3), repeated at
     * intervals shorter than 50 ms until Busy = 1, for at most 1 s from the
     * first ACMD41. The interval is measured between successive CMD41
     * issues, so a violation is a named error rather than a silent one
     * (I-SD3). */
    for (;;) {
        uint64_t t;

        rc = sd_command(sd, AM_SD_STEP_CMD55, AM_SD_CMD55, 0u << AM_SD_RCA_SHIFT,
                        AM_SD_RESP_TYPE_R1, SD_NO_DATA, &resp);
        if (rc != AM_SD_OK) {
            return rc;
        }
        rc = sd_card_status(sd, AM_SD_STEP_CMD55, AM_SD_CMD55, resp, 0);
        if (rc != AM_SD_OK) {
            return rc;
        }
        t = sd_now(sd);
        if (sd->acmd41_count == 0u) {
            t_first = t;
        } else if (t - t_prev >= (uint64_t)AM_SD_ACMD41_INTERVAL_US) {
            return sd_fail(sd, AM_SD_ERR_ACMD41_INTERVAL, AM_SD_STEP_ACMD41,
                           AM_SD_ACMD41, sd_rd(sd, AM_SD_REG_NORMAL_INT_STATUS));
        }
        t_prev = t;
        sd->acmd41_count++;
        rc = sd_command(sd, AM_SD_STEP_ACMD41, AM_SD_ACMD41, AM_SD_ACMD41_ARG,
                        AM_SD_RESP_TYPE_R3, SD_NO_DATA, &resp);
        if (rc != AM_SD_OK) {
            return rc;
        }
        sd->ocr = resp;
        if ((resp & AM_SD_OCR_BUSY) != 0u) {
            break;
        }
        if (sd_now(sd) - t_first >= (uint64_t)AM_SD_ACMD41_TIMEOUT_US) {
            return sd_fail(sd, AM_SD_ERR_ACMD41_TIMEOUT, AM_SD_STEP_ACMD41,
                           AM_SD_ACMD41, sd_rd(sd, AM_SD_REG_NORMAL_INT_STATUS));
        }
    }
    /* PL §5.1: CCS is valid once Busy is 1; CCS = 0 is SDSC (CONV-SD4). */
    if ((sd->ocr & AM_SD_OCR_HCS_CCS) == 0u) {
        return sd_fail(sd, AM_SD_ERR_SDSC, AM_SD_STEP_ACMD41, AM_SD_ACMD41,
                       sd_rd(sd, AM_SD_REG_NORMAL_INT_STATUS));
    }

    /* Step 4: CMD2 (R2), CMD3 (R6); RCA 0 makes CMD3 repeat (A2 §3.6 (33):
     * "the Host should issue CMD3 again"). Read as ONE further CMD3, so the
     * loop is bounded; a second RCA 0 is a named error. Interpretation
     * I-SD2 (spec §3.7 step 4): A2 gives no bound. */
    rc = sd_command(sd, AM_SD_STEP_CMD2, AM_SD_CMD2, 0u, AM_SD_RESP_TYPE_R2,
                    SD_NO_DATA, &resp);
    if (rc != AM_SD_OK) {
        return rc;
    }
    rc = sd_command(sd, AM_SD_STEP_CMD3, AM_SD_CMD3, 0u, AM_SD_RESP_TYPE_R6,
                    SD_NO_DATA, &resp);
    if (rc != AM_SD_OK) {
        return rc;
    }
    sd->rca = resp >> AM_SD_RCA_SHIFT;
    if (sd->rca == 0u) {
        rc = sd_command(sd, AM_SD_STEP_CMD3, AM_SD_CMD3, 0u, AM_SD_RESP_TYPE_R6,
                        SD_NO_DATA, &resp);
        if (rc != AM_SD_OK) {
            return rc;
        }
        sd->rca = resp >> AM_SD_RCA_SHIFT;
        if (sd->rca == 0u) {
            return sd_fail(sd, AM_SD_ERR_RCA_ZERO, AM_SD_STEP_CMD3, AM_SD_CMD3,
                           sd_rd(sd, AM_SD_REG_NORMAL_INT_STATUS));
        }
    }

    /* Step 5: CMD7 with the RCA (R1b): the card moves to transfer state. */
    rc = sd_command(sd, AM_SD_STEP_CMD7, AM_SD_CMD7, sd->rca << AM_SD_RCA_SHIFT,
                    AM_SD_RESP_TYPE_R1B, SD_NO_DATA, &resp);
    if (rc != AM_SD_OK) {
        return rc;
    }
    return sd_card_status(sd, AM_SD_STEP_CMD7, AM_SD_CMD7, resp, 0);
}

/* Spec §3.7 step 6: the data clock, by A2 §3.2.3. */
static int sd_data_clock(am_sd_rpi4_t *sd)
{
    const int ten_bit = sd->host_version >= AM_SD_VER_3_00;
    uint32_t field = 0u;
    uint32_t freq = 0u;
    uint32_t v;
    int rc;

    if (am_sd_rpi4_divider(sd->base_clock_hz, AM_SD_DATA_CLOCK_MAX_HZ, ten_bit,
                           &field, &freq) != AM_SD_OK) {
        return sd_fail(sd, AM_SD_ERR_DATA_CLOCK_RANGE, AM_SD_STEP_CLOCK_DATA, 0u,
                       sd_rd(sd, AM_SD_REG_NORMAL_INT_STATUS));
    }

    /* PL §4.4: eight clocks after the last transaction (CMD7's busy end),
     * before the clock stops. */
    sd_wait_us(sd, sd_ceil_div((uint64_t)AM_SD_TRAILING_CLOCKS * AM_SD_US_PER_S,
                               sd->clock_hz));
    /* A2 §3.2.2: SD Clock Enable is never cleared while either Command
     * Inhibit is set. */
    if (sd_poll_reg(sd, AM_SD_REG_PRESENT_STATE,
                    AM_SD_PS_CMD_INHIBIT_CMD | AM_SD_PS_CMD_INHIBIT_DAT, 0u,
                    AM_SD_TIMEOUT_XFER_US, &v) != SD_POLL_READY) {
        return sd_fail(sd, AM_SD_ERR_DAT_INHIBIT_TIMEOUT, AM_SD_STEP_CLOCK_DATA, 0u,
                       sd_rd(sd, AM_SD_REG_NORMAL_INT_STATUS));
    }
    /* A2 §3.2.3 (1), the SD Clock Stop Sequence (§3.2.2 (2)). */
    v = sd_rd(sd, AM_SD_REG_CLOCK_CONTROL) & SD_WORD_2C_KEEP & ~AM_SD_CLK_SD_EN;
    sd_wr(sd, AM_SD_REG_CLOCK_CONTROL, v);
    sd->clock_hz = 0u;
    /* (2) and (4), PLL Enable: not used. Host Version 4 Enable is never set,
     * so A2 §2.2.15 bit 03's case (1) applies: Internal Clock Enable (or SD
     * Clock Enable) activates any PLL. */
    /* (3): the new divisor. */
    v = (v & ~AM_SD_CLK_FIELD_MASK) | field;
    sd_wr(sd, AM_SD_REG_CLOCK_CONTROL, v);
    /* (5): Internal Clock Stable, 150 ms; then supply the new clock. */
    rc = sd_clock_stable(sd, AM_SD_STEP_CLOCK_DATA);
    if (rc != AM_SD_OK) {
        return rc;
    }
    sd_clock_supply(sd, freq);
    sd->data_clock_hz = freq;
    return AM_SD_OK;
}

/* Spec §3.2-§3.7, in the specification's order. */
static int sd_init_sequence(am_sd_rpi4_t *sd)
{
    uint32_t v;
    uint32_t caps_clock;
    uint32_t field = 0u;
    uint32_t freq = 0u;
    int ten_bit;
    int rc;

    /* ADR-0059 D7.2, spec §2 item 9: 1.8V Signaling Enable is read as found,
     * before the first write, and never written to 1. Software Reset For All
     * would clear it, so it is read first. */
    v = sd_rd(sd, AM_SD_REG_HOST_CONTROL2);
    sd->host_control2_as_found = (v >> AM_SD_SHIFT(AM_SD_REG_HOST_CONTROL2)) & 0xFFFFu;
    if ((sd->host_control2_as_found & AM_SD_HC2_1V8_SIGNALING) != 0u) {
        return sd_fail(sd, AM_SD_ERR_SIGNALING_1V8, AM_SD_STEP_AS_FOUND, 0u,
                       sd_rd(sd, AM_SD_REG_NORMAL_INT_STATUS));
    }

    /* §3.2: Software Reset For All, polled back to 0 within 150 ms (CONV-SD6). */
    v = sd_rd(sd, AM_SD_REG_SOFTWARE_RESET) & SD_WORD_2C_KEEP;
    sd_wr(sd, AM_SD_REG_SOFTWARE_RESET,
          v | (AM_SD_RST_ALL << AM_SD_SHIFT(AM_SD_REG_SOFTWARE_RESET)));
    if (sd_poll_reg(sd, AM_SD_REG_SOFTWARE_RESET,
                    AM_SD_RST_ALL << AM_SD_SHIFT(AM_SD_REG_SOFTWARE_RESET), 0u,
                    AM_SD_TIMEOUT_RESET_US, &v) != SD_POLL_READY) {
        return sd_fail(sd, AM_SD_ERR_RESET_TIMEOUT, AM_SD_STEP_RESET, 0u,
                       sd_rd(sd, AM_SD_REG_NORMAL_INT_STATUS));
    }
    sd->clock_hz = 0u;

    /* A2 §2.2.17: the bit returns to 0 "when Capabilities registers are
     * valid", so the version and the capabilities are read now. */
    sd->host_version = (sd_rd(sd, AM_SD_REG_HOST_VERSION)
                        >> AM_SD_SHIFT(AM_SD_REG_HOST_VERSION)) & AM_SD_VER_SPEC_MASK;
    sd->capabilities = sd_rd(sd, AM_SD_REG_CAPABILITIES);
    ten_bit = sd->host_version >= AM_SD_VER_3_00;

    /* §3.3: the base clock - Capabilities, else the mailbox (A2 §3.2.1 (1)). */
    caps_clock = (sd->capabilities >> AM_SD_CAP_BASE_CLOCK_SHIFT)
               & (ten_bit ? AM_SD_CAP_BASE_CLOCK_8BIT : AM_SD_CAP_BASE_CLOCK_6BIT);
    sd->base_clock_hz = caps_clock * AM_SD_CAP_BASE_CLOCK_UNIT_HZ;
    if (caps_clock == 0u) {
        sd->base_clock_hz = sd->mbox_base_clock_hz;
        sd->base_clock_from_mailbox = 1;
    }
    rc = am_sd_rpi4_divider(sd->base_clock_hz, AM_SD_ID_CLOCK_TARGET_HZ, ten_bit,
                            &field, &freq);
    if (rc == AM_SD_ERR_BASE_CLOCK_ZERO) {
        return sd_fail(sd, AM_SD_ERR_BASE_CLOCK_ZERO, AM_SD_STEP_CLOCK_ID, 0u,
                       sd_rd(sd, AM_SD_REG_NORMAL_INT_STATUS));
    }
    if (rc != AM_SD_OK || freq < AM_SD_ID_CLOCK_MIN_HZ) {
        return sd_fail(sd, AM_SD_ERR_ID_CLOCK_RANGE, AM_SD_STEP_CLOCK_ID, 0u,
                       sd_rd(sd, AM_SD_REG_NORMAL_INT_STATUS));
    }
    sd->id_clock_hz = freq;
    /* A2 §3.2.1 (2) the divisor; (3) Internal Clock Enable; (4) stable. */
    v = sd_rd(sd, AM_SD_REG_CLOCK_CONTROL) & SD_WORD_2C_KEEP
      & ~(AM_SD_CLK_FIELD_MASK | AM_SD_CLK_INTERNAL_EN | AM_SD_CLK_SD_EN);
    v |= field;
    sd_wr(sd, AM_SD_REG_CLOCK_CONTROL, v);
    v |= AM_SD_CLK_INTERNAL_EN;
    sd_wr(sd, AM_SD_REG_CLOCK_CONTROL, v);
    rc = sd_clock_stable(sd, AM_SD_STEP_CLOCK_ID);
    if (rc != AM_SD_OK) {
        return rc;
    }
    /* A2 §3.2.2 (1). */
    sd_clock_supply(sd, freq);

    /* §3.4, A2 §3.3 (1)-(3): 3.3 V supported, then Voltage Select 111b and
     * SD Bus Power in one write (A2 §3.3 Note: (2) and (3) "at same time"). */
    if ((sd->capabilities & AM_SD_CAP_VOLTAGE_3V3) == 0u) {
        return sd_fail(sd, AM_SD_ERR_NO_3V3, AM_SD_STEP_POWER, 0u,
                       sd_rd(sd, AM_SD_REG_NORMAL_INT_STATUS));
    }
    v = sd_rd(sd, AM_SD_REG_POWER_CONTROL)
      & ~(0xFFu << AM_SD_SHIFT(AM_SD_REG_POWER_CONTROL));
    sd_wr(sd, AM_SD_REG_POWER_CONTROL,
          v | ((AM_SD_PWR_VDD1_3V3 | AM_SD_PWR_VDD1_ON) << AM_SD_SHIFT(AM_SD_REG_POWER_CONTROL)));

    /* §3.5, PL §6.4.1.1: the longer of 1 ms and 74 SD clock periods. */
    {
        uint32_t clocks_us = sd_ceil_div((uint64_t)AM_SD_POWER_UP_CLOCKS * AM_SD_US_PER_S,
                                         sd->clock_hz);

        sd_wait_us(sd, (clocks_us > AM_SD_POWER_UP_MIN_US) ? clocks_us : AM_SD_POWER_UP_MIN_US);
    }

    /* §3.6: Data Timeout Counter Value 1110b (CONV-SD7). The Status Enables
     * are still 0 from the reset, which is what A2 §2.2.16 asks while this is
     * set. */
    v = sd_rd(sd, AM_SD_REG_TIMEOUT_CONTROL)
      & SD_WORD_2C_KEEP & ~(AM_SD_TIMEOUT_MASK << AM_SD_SHIFT(AM_SD_REG_TIMEOUT_CONTROL));
    sd_wr(sd, AM_SD_REG_TIMEOUT_CONTROL,
          v | (AM_SD_TIMEOUT_TMCLK_2_27 << AM_SD_SHIFT(AM_SD_REG_TIMEOUT_CONTROL)));

    /* §2 item 1: Status Enables set, Signal Enables 0. */
    sd_wr(sd, AM_SD_REG_NORMAL_INT_STATUS_EN,
          AM_SD_NORMAL_STATUS_EN | (AM_SD_ERROR_STATUS_EN << AM_SD_SHIFT(AM_SD_REG_ERROR_INT_STATUS_EN)));
    sd_wr(sd, AM_SD_REG_NORMAL_INT_SIGNAL_EN, 0u);

    /* §3.7. */
    rc = sd_identify(sd);
    if (rc != AM_SD_OK) {
        return rc;
    }
    return sd_data_clock(sd);
}

int am_sd_rpi4_init_port(am_sd_rpi4_t *sd, const am_sd_rpi4_port_t *port)
{
    static const am_sd_rpi4_t k_zero;
    uint32_t mbox;
    uint64_t t0;
    int rc;

    if (sd == NULL) {
        return AM_SD_ERR_ARGUMENT;
    }
    if (port == NULL || port->read32 == NULL || port->write32 == NULL
        || port->now_us == NULL || port->barrier == NULL) {
        sd->ready = 0;
        sd->last_error.code = AM_SD_ERR_ARGUMENT;
        return AM_SD_ERR_ARGUMENT;
    }
    mbox = sd->mbox_base_clock_hz;
    *sd = k_zero;
    sd->mbox_base_clock_hz = mbox;
    sd->port = port;

    port->barrier(port->ctx);                 /* spec §2 item 5 */
    t0 = sd_now(sd);
    rc = sd_init_sequence(sd);
    sd->init_us = sd_now(sd) - t0;
    port->barrier(port->ctx);
    sd->ready = (rc == AM_SD_OK);
    return rc;
}

void am_sd_rpi4_read_as_found_port(const am_sd_rpi4_port_t *port,
                                   uint32_t out[AM_SD_RPI4_AS_FOUND_WORDS])
{
    uint32_t i;

    for (i = 0u; i < AM_SD_RPI4_AS_FOUND_WORDS; i++) {
        out[i] = port->read32(port->ctx, 4u * i);
    }
}

/* One block (spec §4.2; A2 §3.7.2.1, Figure 3-13). */
static int sd_block(am_sd_rpi4_t *sd, int data, uint32_t lba, uint8_t *in,
                    const uint8_t *out)
{
    const int step = (data == SD_DATA_READ) ? AM_SD_STEP_READ : AM_SD_STEP_WRITE;
    const uint32_t index = (data == SD_DATA_READ) ? AM_SD_CMD17 : AM_SD_CMD24;
    const uint32_t ready = (data == SD_DATA_READ) ? AM_SD_INT_BUF_READ_READY
                                                  : AM_SD_INT_BUF_WRITE_READY;
    uint32_t resp = 0u;
    uint32_t v;
    uint32_t i;
    int pr;
    int rc;

    /* [(1)-(8)]: Block Size 512, Block Count 1, the LBA, single block, no
     * DMA, the direction; CMD17 or CMD24 (R1); Command Complete. PL §4.3.14:
     * SDHC and SDXC address blocks, so the argument is the LBA. */
    rc = sd_command(sd, step, index, lba, AM_SD_RESP_TYPE_R1, data, &resp);
    if (rc != AM_SD_OK) {
        return rc;
    }
    /* [(8)]: the Response is checked as spec §4.1 step 6; both lines reset. */
    rc = sd_card_status(sd, step, index, resp, 1);
    if (rc != AM_SD_OK) {
        return rc;
    }

    /* [(10)] or [(14)]: Buffer Write or Read Ready. It is part of the
     * transfer, so the transfer's 500 ms (CONV-SD6, spec §4.2) applies. */
    pr = sd_poll_int(sd, ready, AM_SD_TIMEOUT_XFER_US, &v);
    if (pr == SD_POLL_ERROR) {
        return sd_error_path(sd, AM_SD_ERR_DATA_ERROR, step, index, v, 1);
    }
    if (pr == SD_POLL_TIMEOUT) {
        return sd_fail(sd, AM_SD_ERR_BUFFER_TIMEOUT, step, index, v);
    }
    sd_wr(sd, AM_SD_REG_NORMAL_INT_STATUS, ready);   /* [(11)] or [(15)] */

    /* [(12)] or [(16)]: 512 bytes as 128 32-bit accesses (CONV-SD1), byte 0
     * in D[07:00] (A2 §1.7.1: byte enables in little-endian order). */
    for (i = 0u; i < AM_SD_BLOCK_WORDS; i++) {
        if (data == SD_DATA_READ) {
            v = sd_rd(sd, AM_SD_REG_BUFFER_DATA);
            in[4u * i]      = (uint8_t)v;
            in[4u * i + 1u] = (uint8_t)(v >> 8);
            in[4u * i + 2u] = (uint8_t)(v >> 16);
            in[4u * i + 3u] = (uint8_t)(v >> 24);
        } else {
            v = (uint32_t)out[4u * i] | ((uint32_t)out[4u * i + 1u] << 8)
              | ((uint32_t)out[4u * i + 2u] << 16) | ((uint32_t)out[4u * i + 3u] << 24);
            sd_wr(sd, AM_SD_REG_BUFFER_DATA, v);
        }
    }

    /* [(19)(20)]: Transfer Complete, 500 ms (CONV-SD6), cleared. */
    pr = sd_poll_int(sd, AM_SD_INT_XFER_COMPLETE, AM_SD_TIMEOUT_XFER_US, &v);
    if (pr == SD_POLL_ERROR) {
        return sd_error_path(sd, AM_SD_ERR_DATA_ERROR, step, index, v, 1);
    }
    if (pr == SD_POLL_TIMEOUT) {
        return sd_fail(sd, AM_SD_ERR_TRANSFER_TIMEOUT, step, index, v);
    }
    sd_wr(sd, AM_SD_REG_NORMAL_INT_STATUS,
          AM_SD_INT_XFER_COMPLETE | (v & ((uint32_t)AM_SD_EIS_DATA_TIMEOUT << 16)));
    return AM_SD_OK;
}

/*
 * Spec §4.3: CMD13 SEND_STATUS with the RCA in [31:16] and [15] = 0 (PL
 * §4.7.4 Table 4-23, §4.10.1) after a call's last block, so a type X error
 * raised while that block executed is seen (PL §4.10.1: "The host can get the
 * status by issuing a command with R1 response"). A command without data:
 * step 6's check, the CMD-line reset only.
 */
static int sd_send_status(am_sd_rpi4_t *sd)
{
    uint32_t resp = 0u;
    int rc;

    rc = sd_command(sd, AM_SD_STEP_CMD13, AM_SD_CMD13, sd->rca << AM_SD_RCA_SHIFT,
                    AM_SD_RESP_TYPE_R1, SD_NO_DATA, &resp);
    if (rc != AM_SD_OK) {
        return rc;
    }
    return sd_card_status(sd, AM_SD_STEP_CMD13, AM_SD_CMD13, resp, 0);
}

/* Spec §1.1: read and write loop over single blocks; the hook after every
 * block (N = 1, ADR-0059 D3); then one CMD13 (spec §4.3). No retry (spec §4.1
 * step 8). */
static int sd_blocks(am_sd_rpi4_t *sd, int data, uint32_t lba, uint8_t *in,
                     const uint8_t *out, uint32_t count)
{
    uint32_t i;
    int rc = AM_SD_OK;

    if (sd == NULL) {
        return AM_SD_ERR_ARGUMENT;
    }
    if (!sd->ready || sd->port == NULL) {
        sd->last_error.code = AM_SD_ERR_NOT_READY;
        sd->last_error.step = (data == SD_DATA_READ) ? AM_SD_STEP_READ : AM_SD_STEP_WRITE;
        return AM_SD_ERR_NOT_READY;
    }
    if ((data == SD_DATA_READ && in == NULL) || (data == SD_DATA_WRITE && out == NULL)
        || (count != 0u && lba > 0xFFFFFFFFu - (count - 1u))) {
        sd->last_error.code = AM_SD_ERR_ARGUMENT;
        return AM_SD_ERR_ARGUMENT;
    }

    sd->port->barrier(sd->port->ctx);        /* spec §2 item 5 */
    for (i = 0u; i < count; i++) {
        rc = sd_block(sd, data, lba + i,
                      (in != NULL) ? in + (size_t)AM_SD_BLOCK_BYTES * i : NULL,
                      (out != NULL) ? out + (size_t)AM_SD_BLOCK_BYTES * i : NULL);
        if (rc != AM_SD_OK) {
            break;
        }
        sd_hook();
    }
    if (rc == AM_SD_OK && count != 0u) {
        rc = sd_send_status(sd);
    }
    sd->port->barrier(sd->port->ctx);
    return rc;
}

int am_sd_rpi4_read(am_sd_rpi4_t *sd, uint32_t lba, uint8_t *buf, uint32_t count)
{
    return sd_blocks(sd, SD_DATA_READ, lba, buf, NULL, count);
}

int am_sd_rpi4_write(am_sd_rpi4_t *sd, uint32_t lba, const uint8_t *buf, uint32_t count)
{
    return sd_blocks(sd, SD_DATA_WRITE, lba, NULL, buf, count);
}

const char *am_sd_rpi4_error_name(int code)
{
    switch (code) {
    case AM_SD_OK:                       return "ok";
    case AM_SD_ERR_ARGUMENT:             return "argument";
    case AM_SD_ERR_NOT_READY:            return "not-ready";
    case AM_SD_ERR_SIGNALING_1V8:        return "signaling-1v8";
    case AM_SD_ERR_RESET_TIMEOUT:        return "reset-timeout";
    case AM_SD_ERR_BASE_CLOCK_ZERO:      return "base-clock-zero";
    case AM_SD_ERR_ID_CLOCK_RANGE:       return "id-clock-range";
    case AM_SD_ERR_DATA_CLOCK_RANGE:     return "data-clock-range";
    case AM_SD_ERR_CLOCK_STABLE_TIMEOUT: return "clock-stable-timeout";
    case AM_SD_ERR_NO_3V3:               return "no-3v3";
    case AM_SD_ERR_CMD_INHIBIT_TIMEOUT:  return "cmd-inhibit-timeout";
    case AM_SD_ERR_DAT_INHIBIT_TIMEOUT:  return "dat-inhibit-timeout";
    case AM_SD_ERR_CMD_TIMEOUT:          return "cmd-timeout";
    case AM_SD_ERR_CMD_ERROR:            return "cmd-error";
    case AM_SD_ERR_BUSY_TIMEOUT:         return "busy-timeout";
    case AM_SD_ERR_BUFFER_TIMEOUT:       return "buffer-timeout";
    case AM_SD_ERR_TRANSFER_TIMEOUT:     return "transfer-timeout";
    case AM_SD_ERR_DATA_ERROR:           return "data-error";
    case AM_SD_ERR_NO_CMD8_RESPONSE:     return "no-cmd8-response";
    case AM_SD_ERR_CMD8_ECHO:            return "cmd8-echo";
    case AM_SD_ERR_ACMD41_TIMEOUT:       return "acmd41-timeout";
    case AM_SD_ERR_ACMD41_INTERVAL:      return "acmd41-interval";
    case AM_SD_ERR_SDSC:                 return "sdsc";
    case AM_SD_ERR_RCA_ZERO:             return "rca-zero";
    case AM_SD_ERR_CARD_STATUS:          return "card-status";
    default:                             return "?";
    }
}

/* ==================================================================== */
/* PART 2 - THE MMIO PORT (target only)                                  */
/* ==================================================================== */

#define AM_SD_MMIO32(off) (*(volatile uint32_t *)(uintptr_t)(AM_SD_RPI4_EMMC2_BASE + (off)))

static uint32_t sd_mmio_read32(void *ctx, uint32_t offset)
{
    (void)ctx;
    return AM_SD_MMIO32(offset);
}

static void sd_mmio_write32(void *ctx, uint32_t offset, uint32_t value)
{
    (void)ctx;
    AM_SD_MMIO32(offset) = value;
}

/* The generic timer (spec §2 item 6), in microseconds. CNTFRQ_EL0 is
 * programmed by the firmware; main.c's governor relies on it the same way. */
static uint64_t sd_mmio_now_us(void *ctx)
{
    uint64_t cnt;
    uint64_t frq;

    (void)ctx;
    __asm__ volatile("mrs %0, cntpct_el0" : "=r"(cnt));
    __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(frq));
    return (cnt / frq) * AM_SD_US_PER_S + ((cnt % frq) * AM_SD_US_PER_S) / frq;
}

/* ADR-0059 D2: service code is bracketed with `dsb sy` (datasheet §1.3), as
 * am_fb_rpi4.c and am_audio_rpi4.c already do. */
static void sd_mmio_barrier(void *ctx)
{
    (void)ctx;
    __asm__ volatile("dsb sy" ::: "memory");
}

static const am_sd_rpi4_port_t g_sd_mmio_port = {
    sd_mmio_read32, sd_mmio_write32, sd_mmio_now_us, sd_mmio_barrier, NULL
};

int am_sd_rpi4_init(am_sd_rpi4_t *sd)
{
    return am_sd_rpi4_init_port(sd, &g_sd_mmio_port);
}

void am_sd_rpi4_read_as_found(uint32_t out[AM_SD_RPI4_AS_FOUND_WORDS])
{
    g_sd_mmio_port.barrier(NULL);
    am_sd_rpi4_read_as_found_port(&g_sd_mmio_port, out);
    g_sd_mmio_port.barrier(NULL);
}
