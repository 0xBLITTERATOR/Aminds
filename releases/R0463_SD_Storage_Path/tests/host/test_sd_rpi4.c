/*
 * test_sd_rpi4.c - R0463 Gate 3, specs/sd_storage_path.md §8.1 items 1-4.
 *
 * OBJECTIVE. The EMMC2 driver's logic - identification (§3.7), the divider
 * (§3.3), the transactions and the error path (§4), the wait hook (§2 item 2,
 * ADR-0059 D3) - checked on the host, before any board, against a scripted
 * FAKE CONTROLLER that answers as Part A2 and the Physical Layer say.
 *
 * CONFIGURATION: host, `verify`. It compiles the SHIPPED translation unit
 * src/hal/rpi4/am_sd_rpi4.c (#include, the pattern of test_pwm_dma_chain.c)
 * and drives its part 1 through an am_sd_rpi4_port_t that is the fake. Part 2
 * (the MMIO port) compiles and is never called; like test_pwm_dma_chain, this
 * needs an AArch64 host.
 *
 * THE FAKE (independent of the driver's arithmetic):
 *   - time advances per register access and per timer read; the hook does
 *     not advance it unless a test says so;
 *   - every status event (Command Complete, Transfer Complete, Buffer
 *     Read/Write Ready, a reset bit returning to 0, Internal Clock Stable)
 *     becomes visible only on the K-th read of its register after it is armed;
 *   - it decodes the SD clock it is supplying from Clock Control and
 *     Capabilities (A2 §2.2.15, §2.2.26) with its own code, and checks
 *     CONV-SD1's pause against that, the identification clock against
 *     200-400 kHz and the data clock against 25 MHz;
 *   - a card: CMD8 echo / no response / bad echo, ACMD41 busy for a set time,
 *     CCS, an RCA sequence, a block store, injected Error Interrupt
 *     Status bits in a chosen phase of a chosen command, and card status bits
 *     ORed into a chosen command's Response;
 *   - the hook rule: a status read that was not ready must be followed by a
 *     hook call before the same register is read again. Every violation is
 *     counted.
 *
 * PASS: every check holds (the summary line prints the count).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "am_sd_rpi4.c"

static int g_checks;
static int g_failures;

static void check(int cond, const char *what)
{
    g_checks++;
    if (!cond) {
        g_failures++;
        printf("  [FAIL] %s\n", what);
    }
}

static void check_u(uint64_t got, uint64_t want, const char *what)
{
    g_checks++;
    if (got != want) {
        g_failures++;
        printf("  [FAIL] %s: got %llu (0x%llx), want %llu (0x%llx)\n", what,
               (unsigned long long)got, (unsigned long long)got,
               (unsigned long long)want, (unsigned long long)want);
    }
}

/* ====================================================================== */
/* The fake controller and card                                           */
/* ====================================================================== */

#define NBLK 64u

enum { CMD8_ECHO = 0, CMD8_NO_RESPONSE, CMD8_BAD_ONCE, CMD8_BAD_ALWAYS, CMD8_CRC_ONCE };
enum { PH_IDLE = 0, PH_CMD, PH_BUSY, PH_BUF, PH_DATA, PH_XFER, PH_STUCK };
enum { INJ_CMD = 0, INJ_BUF, INJ_XFER, INJ_BUSY };

typedef struct fake {
    uint64_t now;
    uint32_t us_per_access;
    uint32_t us_per_now;
    unsigned K;              /* an event shows on the K-th read of its register */
    unsigned linger;         /* Command Inhibit (CMD) stays set this many 024h reads */

    /* controller */
    uint32_t version;        /* A2 §2.3.16 Specification Version Number */
    uint32_t caps;           /* A2 §2.2.26, lower 32 bits */
    uint32_t hc2;            /* A2 §2.2.25 as found */
    uint32_t mbox_hz;        /* what the stage would hand in */
    uint32_t dump[64];       /* other registers' as-found words */

    /* card */
    int      cmd8_mode;
    unsigned cmd8_seen;
    int      ccs;
    uint64_t busy_us;        /* ACMD41 busy while (issue time - first issue) < this */
    uint32_t rca_seq[4];
    unsigned rca_n;
    unsigned rca_i;
    uint8_t  card[NBLK][512];

    /* injection */
    int      inj_cmd;        /* command index, or -1 */
    int      inj_phase;
    uint32_t inj_bits;       /* Error Interrupt Status bits */
    int      inj_nth;        /* only the nth issue of that command (0-based), or -1 */
    /* R0466: inside a counted run, fire an INJ_BUF injection at this block
     * boundary (0-based) instead of at the first. -1 = the first, which is
     * R0463's behaviour and what every pre-R0466 case expects. */
    int      inj_block;
    unsigned inj_left;
    int      never_cmd;      /* command index that never completes, or -1 */
    int      status_cmd;     /* command index whose Response gets status_bits, or -1 */
    uint32_t status_bits;    /* PL Table 4-42 card status bits ORed in */
    int      status_nth;     /* only the nth issue of that command (0-based), or -1 */
    int      xfer_with_timeout; /* Transfer Complete arrives with Data Timeout Error */
    uint64_t hook_skip_us;   /* a hook call advances time by this, once, when armed */
    int      hook_skip_armed;

    /* registers */
    uint32_t w04, w08, w0c, w10, w28, w2c, w30, w34, w38, w3c;
    uint32_t rst_pending;
    unsigned rst_reads;
    int      clk_stable;
    unsigned clk_reads;

    /* the transaction in flight */
    int      phase;
    uint32_t armed;          /* 030h bits to raise */
    unsigned armed_reads;
    uint32_t cur_idx, cur_arg, cur_resp;
    int      cur_busy, cur_data, cur_read, cur_inj_phase;
    uint32_t cur_inj_bits;
    unsigned data_i;
    uint8_t  blk[512];
    int      inhibit_cmd, inhibit_dat;
    unsigned linger_left;
    /*
     * R0466 (spec §6.1 A): THE FAKE HONOURS THE BLOCK COUNT. blk_total is
     * what the driver programmed in the Block Count register (A2 §2.2.3);
     * blk_done counts the blocks actually moved. Buffer Write Ready is armed
     * AGAIN after each block until the last, and Transfer Complete is raised
     * only after the last - with NO Auto CMD12, which is what makes H-2
     * testable on the host as a register meaning rather than as card
     * behaviour. A transfer whose count does not match the data moved is
     * counted as a violation.
     */
    uint32_t blk_total;
    uint32_t blk_done;
    unsigned count_mismatch;
    /* CMD13's CURRENT_STATE (PL Table 4-42 bits 12:9); 4 = tran. */
    uint32_t state13;

    /* observations */
    unsigned writes;
    int      read_hc2_before_write;
    uint32_t first_write_word, first_write_value;
    uint32_t seq[64];        /* the FIRST 64 commands issued */
    uint32_t seq_arg[64];
    unsigned nseq;
    uint32_t tail[8];        /* the LAST 8 commands issued, a ring */
    uint32_t tail_arg[8];
    unsigned ntail;          /* total issued */
    unsigned count[64];
    uint32_t issue_count_by_idx[64];
    unsigned unexpected, acmd41_bad_arg, acmd41_without_55, cmd_while_inhibit;
    uint32_t prev_idx;
    int      seen41;
    uint64_t t_first41, t_last41, max_gap41;
    unsigned n41_after_1s, card_ready_seen;
    unsigned rst_all, rst_cmd, rst_dat;
    unsigned hook_calls, barrier_calls;
    int      last_reg, last_unready, hook_since;
    unsigned unready_reads, violations;
    int      pause_pending;
    uint64_t t_write;
    uint32_t pause_need;
    unsigned pause_checked, pause_violations;
    unsigned wrote_1v8, signal_nonzero;
    unsigned id_clock_bad, data_clock_bad, cmd_without_clock;
    uint64_t t_power_on, t_first_cmd0, t_busy_end, t_sd_en_clear;
    unsigned dp_reads, dp_writes, dp_bad;
    uint32_t w04_at_17, w0c_at_17, w04_at_24, w0c_at_24;
    /* R0466: the same two words for the counted write, and CMD12's command
     * word, so the Command Type field can be read back. */
    uint32_t w04_at_25, w0c_at_25, w0c_at_12;
    uint32_t err_left_after;
} fake_t;

static fake_t g_f;

static uint32_t f_base(const fake_t *f)
{
    /* A2 §2.2.26 bits 15-08: 8-bit at Version 3.00, 6-bit before; 0 means
     * "another method" - the mailbox value. */
    uint32_t field = (f->caps >> 8) & (f->version >= 2u ? 0xFFu : 0x3Fu);

    return field != 0u ? field * 1000000u : f->mbox_hz;
}

/* The SD clock the fake is supplying now (A2 §2.2.15), 0 if none. */
static uint32_t f_clock(const fake_t *f)
{
    uint64_t div;

    if ((f->w2c & 0x5u) != 0x5u || !f->clk_stable) {
        return 0u;
    }
    if (f->version >= 2u) {
        uint32_t n = ((f->w2c >> 8) & 0xFFu) | (((f->w2c >> 6) & 0x3u) << 8);

        div = (n == 0u) ? 1u : 2u * (uint64_t)n;      /* "N  1/2N Divided Clock" */
    } else {
        uint32_t sel = (f->w2c >> 8) & 0xFFu;

        div = (sel == 0u) ? 1u : 2u * (uint64_t)sel;  /* "01h ... divided by 2" */
    }
    return (uint32_t)(f_base(f) / div);
}

static void f_default(fake_t *f)
{
    unsigned i;

    memset(f, 0, sizeof(*f));
    f->us_per_access = 2u;
    f->us_per_now = 1u;
    f->K = 2u;
    f->version = 0x02u;                         /* 3.00: 10-bit divider */
    f->caps = (1u << 24) | (100u << 8);         /* 3.3 V, base 100 MHz  */
    f->hc2 = 0u;
    f->cmd8_mode = CMD8_ECHO;
    f->ccs = 1;
    f->busy_us = 5000u;
    f->rca_seq[0] = 0x1234u;
    f->rca_n = 1u;
    f->inj_cmd = -1;
    f->inj_nth = -1;
    f->inj_block = -1;
    f->never_cmd = -1;
    f->status_cmd = -1;
    f->status_nth = -1;
    f->last_reg = -1;
    f->state13 = 4u;                            /* PL Table 4-42: 4 = tran */
    f->w3c = f->hc2 << 16;
    for (i = 0u; i < NBLK * 512u; i++) {
        f->card[i / 512u][i % 512u] = (uint8_t)(i * 7u + 3u);
    }
}

static void f_access(fake_t *f)
{
    if (f->pause_pending) {
        f->pause_checked++;
        if (f->now - f->t_write < f->pause_need) {
            f->pause_violations++;
        }
        f->pause_pending = 0;
    }
    f->now += f->us_per_access;
}

static void f_status_read(fake_t *f, int reg, int unready)
{
    if (f->last_reg == reg && f->last_unready && !f->hook_since) {
        f->violations++;
    }
    f->last_reg = reg;
    f->last_unready = unready;
    f->hook_since = 0;
    if (unready) {
        f->unready_reads++;
    }
}

static void f_apply_reset(fake_t *f, uint32_t bits)
{
    if (bits & 1u) {        /* A2 §2.2.17: RW, ROC, RW1C, RWAC cleared */
        f->w04 = f->w08 = f->w0c = f->w10 = 0u;
        f->w28 = 0u;
        f->w2c = 0u;
        f->clk_stable = 0;
        f->w30 = f->w34 = f->w38 = 0u;
        f->w3c &= ~(1u << 19);
        f->phase = PH_IDLE;
        f->armed = 0u;
        f->inhibit_cmd = f->inhibit_dat = 0;
        f->linger_left = 0u;
    }
    if (bits & 2u) {        /* For CMD Line */
        f->inhibit_cmd = 0;
        f->linger_left = 0u;
        f->w30 &= ~1u;
        if (f->phase == PH_CMD || f->phase == PH_STUCK) {
            f->phase = PH_IDLE;
            f->armed = 0u;
        }
    }
    if (bits & 4u) {        /* For DAT Line */
        f->inhibit_dat = 0;
        f->w30 &= ~(0x2u | 0x10u | 0x20u);
        if (f->phase >= PH_BUSY) {
            f->phase = PH_IDLE;
            f->armed = 0u;
        }
    }
}

/* An armed event reaches the 030h word. */
static void f_raise(fake_t *f)
{
    uint32_t bits = f->armed;

    f->armed = 0u;
    f->w30 |= bits;
    if (bits & 1u) {                       /* Command Complete */
        f->inhibit_cmd = 0;
        f->linger_left = f->linger;
        f->w10 = f->cur_resp;
    }
    if (bits & 2u) {                       /* Transfer Complete */
        f->inhibit_dat = 0;
        f->t_busy_end = f->now;
        f->phase = PH_IDLE;
    }
}

static void f_arm(fake_t *f, uint32_t bits, int phase)
{
    f->armed = bits;
    f->armed_reads = 0u;
    f->phase = phase;
}

static uint32_t f_read32(void *ctx, uint32_t off)
{
    fake_t *f = (fake_t *)ctx;
    uint32_t v = 0u;

    f_access(f);
    switch (off) {
    case 0x00Cu: v = f->w0c; break;
    case 0x010u: v = f->w10; break;
    case 0x020u:
        if (f->phase == PH_DATA && f->cur_read && f->data_i < 128u) {
            unsigned b = 4u * f->data_i;

            v = (uint32_t)f->blk[b] | ((uint32_t)f->blk[b + 1u] << 8)
              | ((uint32_t)f->blk[b + 2u] << 16) | ((uint32_t)f->blk[b + 3u] << 24);
            f->data_i++;
            f->dp_reads++;
            if (f->data_i == 128u) {
                f->blk_done++;
                if (f->blk_done < f->blk_total) {
                    f_arm(f, 0x20u, PH_BUF);     /* R0466: never taken by CMD17 */
                } else if (f->cur_inj_phase == INJ_XFER) {
                    f_arm(f, f->cur_inj_bits << 16, PH_STUCK);
                } else {
                    f_arm(f, 0x2u | (f->xfer_with_timeout ? (0x10u << 16) : 0u), PH_XFER);
                }
            }
        } else {
            f->dp_bad++;
        }
        break;
    case 0x024u:
        v = ((f->inhibit_cmd || f->linger_left) ? 1u : 0u) | (f->inhibit_dat ? 2u : 0u);
        if (f->linger_left && !f->inhibit_cmd) {
            f->linger_left--;
        }
        f_status_read(f, 0x24, (v & 1u) != 0u);
        break;
    case 0x028u: v = f->w28; break;
    case 0x02Cu:
        if (f->rst_pending) {
            f->rst_reads++;
            if (f->rst_reads >= f->K) {
                f_apply_reset(f, f->rst_pending);
                f->rst_pending = 0u;
            }
        }
        if ((f->w2c & 1u) && !f->clk_stable) {
            f->clk_reads++;
            if (f->clk_reads >= f->K) {
                f->clk_stable = 1;
            }
        }
        v = (f->w2c & ~0x2u) | (f->clk_stable ? 0x2u : 0u) | (f->rst_pending << 24);
        f_status_read(f, 0x2C, f->rst_pending != 0u || ((f->w2c & 1u) && !f->clk_stable));
        break;
    case 0x030u:
        if (f->armed) {
            f->armed_reads++;
            if (f->armed_reads >= f->K) {
                f_raise(f);
            }
        }
        v = f->w30 | ((f->w30 >> 16) ? 0x8000u : 0u);
        f_status_read(f, 0x30, (v & 0x33u) == 0u && (v >> 16) == 0u);
        break;
    case 0x034u: v = f->w34; break;
    case 0x038u: v = f->w38; break;
    case 0x03Cu:
        v = f->w3c;
        if (f->writes == 0u) {
            f->read_hc2_before_write = 1;
        }
        break;
    case 0x040u: v = f->caps; break;
    case 0x0FCu: v = f->version << 16; break;
    default:     v = f->dump[off / 4u]; break;
    }
    return v;
}

static void f_issue(fake_t *f, uint32_t word)
{
    const uint32_t cmd = word >> 16;
    const uint32_t idx = (cmd >> 8) & 0x3Fu;
    const uint32_t clk = f_clock(f);
    const int is_data = (cmd & 0x20u) != 0u;
    uint32_t nth;

    if (f->nseq < 64u) {
        f->seq[f->nseq] = idx;
        f->seq_arg[f->nseq] = f->w08;
        f->nseq++;
    }
    f->tail[f->ntail % 8u] = idx;
    f->tail_arg[f->ntail % 8u] = f->w08;
    f->ntail++;
    nth = f->issue_count_by_idx[idx]++;
    f->count[idx]++;
    if (f->inhibit_cmd || f->linger_left) {
        f->cmd_while_inhibit++;
    }
    if (clk == 0u) {
        f->cmd_without_clock++;
    }
    if (idx == 17u || idx == 24u || idx == 25u || idx == 12u) {
        if (clk < 200000u || clk > 25000000u) {
            f->data_clock_bad++;
        }
    } else if (clk < 200000u || clk > 400000u) {
        f->id_clock_bad++;              /* PL §4.2.1/§4.4; CONV-SD1 */
    }
    if (idx == 0u && f->t_first_cmd0 == 0u) {
        f->t_first_cmd0 = f->now;
    }

    f->w0c = word;
    f->cur_idx = idx;
    f->cur_arg = f->w08;
    f->cur_busy = (cmd & 0x3u) == 0x3u;
    f->cur_data = is_data;
    f->cur_read = (word & 0x10u) != 0u;
    f->cur_inj_phase = -1;
    f->inhibit_cmd = 1;
    if (f->cur_busy || is_data) {
        f->inhibit_dat = 1;
    }
    if (idx == 17u) { f->w04_at_17 = f->w04; f->w0c_at_17 = word; }
    if (idx == 24u) { f->w04_at_24 = f->w04; f->w0c_at_24 = word; }
    if (idx == 25u) { f->w04_at_25 = f->w04; f->w0c_at_25 = word; }
    if (idx == 12u) { f->w0c_at_12 = word; }
    if (is_data) {
        /* A2 §2.2.3: the Block Count the driver programmed, for this
         * transfer. Table 2-9: with Block Count Enable 0 the register is
         * disabled and one block moves - R0463's single transfer. */
        f->blk_total = ((word & 0x2u) != 0u) ? ((f->w04 >> 16) & 0xFFFFu) : 1u;
        f->blk_done = 0u;
        if (f->blk_total == 0u) {
            f->count_mismatch++;
        }
    }

    if (f->inj_left && (int)idx == f->inj_cmd && (f->inj_nth < 0 || (uint32_t)f->inj_nth == nth)) {
        f->inj_left--;
        if (f->inj_phase == INJ_CMD) {
            f_arm(f, f->inj_bits << 16, PH_STUCK);
            f->prev_idx = idx;
            return;
        }
        f->cur_inj_phase = f->inj_phase;
        f->cur_inj_bits = f->inj_bits;
    }
    if ((int)idx == f->never_cmd) {
        f_arm(f, 0u, PH_STUCK);
        f->prev_idx = idx;
        return;
    }

    switch (idx) {
    case 0u:
        f->cur_resp = 0u;
        break;
    case 8u:
        f->cmd8_seen++;
        if (f->cmd8_mode == CMD8_NO_RESPONSE) {
            f_arm(f, 0x1u << 16, PH_STUCK);       /* Command Timeout Error */
            f->prev_idx = idx;
            return;
        }
        if (f->cmd8_mode == CMD8_CRC_ONCE && f->cmd8_seen == 1u) {
            f_arm(f, 0x2u << 16, PH_STUCK);       /* Command CRC Error */
            f->prev_idx = idx;
            return;
        }
        f->cur_resp = f->cur_arg & 0xFFFu;
        if (f->cmd8_mode == CMD8_BAD_ALWAYS || (f->cmd8_mode == CMD8_BAD_ONCE && f->cmd8_seen == 1u)) {
            f->cur_resp = 0x155u;
        }
        break;
    case 55u:
        f->cur_resp = 0x120u;
        break;
    case 41u: {
        uint64_t since;
        int busy;

        if (f->prev_idx != 55u) {
            f->acmd41_without_55++;
        }
        if (f->cur_arg != 0x40300000u) {
            f->acmd41_bad_arg++;
        }
        if (!f->seen41) {
            f->seen41 = 1;
            f->t_first41 = f->now;
        } else if (f->now - f->t_last41 > f->max_gap41) {
            f->max_gap41 = f->now - f->t_last41;
        }
        f->t_last41 = f->now;
        since = f->now - f->t_first41;
        if (since >= 1000000u) {
            f->n41_after_1s++;
        }
        busy = since < f->busy_us;
        f->cur_resp = 0x00FF8000u;
        if (!busy) {
            f->cur_resp |= 0x80000000u | (f->ccs ? 0x40000000u : 0u);
            f->card_ready_seen++;
        }
        break;
    }
    case 2u:
        f->cur_resp = 0x0353444Cu;
        break;
    case 3u: {
        unsigned i = (f->rca_i < f->rca_n) ? f->rca_i : f->rca_n - 1u;

        f->rca_i++;
        f->cur_resp = (f->rca_seq[i] << 16) | 0x0500u;
        break;
    }
    case 7u:
        f->cur_resp = 0x00000700u;
        break;
    case 13u:
        /* R0466: PL Table 4-42's card status with a settable CURRENT_STATE
         * (bits 12:9) beside READY_FOR_DATA (bit 8). state13 = 4 is `tran`,
         * which is what CONV-SD9's check requires. */
        f->cur_resp = 0x00000100u | ((f->state13 & 0xFu) << 9);
        break;
    case 12u:                                   /* R0466: STOP_TRANSMISSION */
    case 17u:
    case 24u:
    case 25u:
        f->cur_resp = 0x00000900u;
        break;
    default:
        f->unexpected++;
        f->cur_resp = 0u;
        break;
    }
    if ((int)idx == f->status_cmd && (f->status_nth < 0 || (uint32_t)f->status_nth == nth)) {
        f->cur_resp |= f->status_bits;
    }
    f->prev_idx = idx;
    f_arm(f, 0x1u, PH_CMD);
}

static void f_write32(void *ctx, uint32_t off, uint32_t value)
{
    fake_t *f = (fake_t *)ctx;
    const uint32_t clk_before = f_clock(f);

    f_access(f);
    if (f->writes == 0u) {
        f->first_write_word = off;
        f->first_write_value = value;
    }
    f->writes++;
    f->last_reg = -1;

    switch (off) {
    case 0x004u: f->w04 = value; break;
    case 0x008u: f->w08 = value; break;
    case 0x00Cu: f_issue(f, value); break;
    case 0x020u:
        if (f->phase == PH_DATA && !f->cur_read && f->data_i < 128u) {
            unsigned b = 4u * f->data_i;

            f->blk[b] = (uint8_t)value;
            f->blk[b + 1u] = (uint8_t)(value >> 8);
            f->blk[b + 2u] = (uint8_t)(value >> 16);
            f->blk[b + 3u] = (uint8_t)(value >> 24);
            f->data_i++;
            f->dp_writes++;
            if (f->data_i == 128u) {
                const uint32_t lba = f->cur_arg + f->blk_done;

                if (lba < NBLK) {
                    memcpy(f->card[lba], f->blk, 512u);
                }
                f->blk_done++;
                if (f->blk_done < f->blk_total) {
                    /* R0466: another block of the counted run. Buffer Write
                     * Ready is armed again - "Repeat until all blocks are
                     * sent" (A2 §3.7.2.1 (13)) - unless an error is injected
                     * at this block boundary. */
                    if (f->cur_inj_phase == INJ_BUF
                        && (f->inj_block < 0 || (uint32_t)f->inj_block == f->blk_done)) {
                        f_arm(f, f->cur_inj_bits << 16, PH_STUCK);
                    } else {
                        f_arm(f, 0x10u, PH_BUF);
                    }
                } else if (f->cur_inj_phase == INJ_XFER) {
                    f_arm(f, f->cur_inj_bits << 16, PH_STUCK);
                } else {
                    /* The LAST block: Transfer Complete, and NO Auto CMD12
                     * (H-2 as a register meaning). */
                    if (f->blk_done != f->blk_total) {
                        f->count_mismatch++;
                    }
                    f_arm(f, 0x2u | (f->xfer_with_timeout ? (0x10u << 16) : 0u), PH_XFER);
                }
            }
        } else {
            f->dp_bad++;
        }
        break;
    case 0x028u:
        f->w28 = value;
        if (((value >> 8) & 0xFu) == 0xFu && f->t_power_on == 0u) {
            f->t_power_on = f->now;
        }
        break;
    case 0x02Cu: {
        const uint32_t rst = (value >> 24) & 0x7u;
        const uint32_t old = f->w2c;

        if (rst) {
            f->rst_pending |= rst;
            f->rst_reads = 0u;
            if (rst & 1u) f->rst_all++;
            if (rst & 2u) f->rst_cmd++;
            if (rst & 4u) f->rst_dat++;
        }
        f->w2c = value & 0x00FFFFFDu;
        if (!(f->w2c & 1u)) {
            f->clk_stable = 0;
        } else if (!(old & 1u) || ((old ^ f->w2c) & 0xFFC0u)) {
            f->clk_stable = 0;           /* (re)started or new divisor */
            f->clk_reads = 0u;
        }
        if ((old & 0x4u) && !(f->w2c & 0x4u)) {
            f->t_sd_en_clear = f->now;
        }
        break;
    }
    case 0x030u: {
        const uint32_t cleared = value & f->w30;

        f->w30 &= ~value;
        if ((cleared & 0x1u) && f->phase == PH_CMD) {
            if (f->cur_busy) {
                if (f->cur_inj_phase == INJ_BUSY) {
                    f_arm(f, f->cur_inj_bits << 16, PH_STUCK);   /* no Transfer Complete */
                } else {
                    f_arm(f, 0x2u, PH_BUSY);
                }
            } else if (f->cur_data) {
                if (f->cur_inj_phase == INJ_BUF && f->inj_block <= 0) {
                    f_arm(f, f->cur_inj_bits << 16, PH_STUCK);
                } else {
                    f_arm(f, f->cur_read ? 0x20u : 0x10u, PH_BUF);
                }
            } else {
                f->phase = PH_IDLE;
            }
        }
        if ((cleared & 0x30u) && f->phase == PH_BUF) {
            const uint32_t lba = f->cur_arg + f->blk_done;

            f->phase = PH_DATA;
            f->data_i = 0u;
            if (f->cur_read) {
                if (lba < NBLK) {
                    memcpy(f->blk, f->card[lba], 512u);
                } else {
                    memset(f->blk, 0, 512u);
                }
            }
        }
        break;
    }
    case 0x034u: f->w34 = value; break;
    case 0x038u:
        f->w38 = value;
        if (value != 0u) {
            f->signal_nonzero++;
        }
        break;
    case 0x03Cu:
        if (value & (1u << 19)) {
            f->wrote_1v8++;
        }
        break;
    default:
        break;
    }

    /* CONV-SD1, from the fake's own clock model: at or below 400 kHz, the
     * next access must come at least four periods later; with no clock,
     * four periods of CONV-SD1's 200 kHz minimum. */
    {
        uint32_t fz = (clk_before == 0u) ? 200000u : clk_before;

        if (fz <= 400000u) {
            f->pause_pending = 1;
            f->t_write = f->now;
            f->pause_need = (uint32_t)((4000000u + fz - 1u) / fz);
        }
    }
}

static uint64_t f_now(void *ctx)
{
    fake_t *f = (fake_t *)ctx;

    f->now += f->us_per_now;
    return f->now;
}

static void f_barrier(void *ctx)
{
    ((fake_t *)ctx)->barrier_calls++;
}

static void f_hook(void *ctx)
{
    fake_t *f = (fake_t *)ctx;

    f->hook_calls++;
    f->hook_since = 1;
    if (f->hook_skip_armed && f->count[41] >= 2u) {
        f->hook_skip_armed = 0;
        f->now += f->hook_skip_us;
    }
}

static const am_sd_rpi4_port_t g_port = { f_read32, f_write32, f_now, f_barrier, &g_f };

static int run_init(am_sd_rpi4_t *sd)
{
    am_sd_rpi4_set_wait_hook(f_hook, &g_f);
    memset(sd, 0, sizeof(*sd));
    sd->mbox_base_clock_hz = g_f.mbox_hz;
    return am_sd_rpi4_init_port(sd, &g_port);
}

/* The i-th command from the end (0 = the last), from the ring. */
static uint32_t tail_idx(const fake_t *f, unsigned back)
{
    return f->tail[(f->ntail - 1u - back) % 8u];
}

static uint32_t tail_arg(const fake_t *f, unsigned back)
{
    return f->tail_arg[(f->ntail - 1u - back) % 8u];
}

static int seq_ends_with(const fake_t *f, const uint32_t *tail, unsigned n)
{
    unsigned i;

    if (n > 8u || f->ntail < n) {
        return 0;
    }
    for (i = 0u; i < n; i++) {
        if (tail_idx(f, n - 1u - i) != tail[i]) {
            return 0;
        }
    }
    return 1;
}

/* ====================================================================== */
/* 1. Identification (§3.7)                                               */
/* ====================================================================== */

static void test_identify_sdhc(void)
{
    am_sd_rpi4_t sd;
    static const uint32_t tail[] = { 2u, 3u, 7u };
    unsigned i;
    int rc;

    printf("1a. an SDHC card is accepted, by the specified sequence\n");
    f_default(&g_f);
    rc = run_init(&sd);
    check_u((uint64_t)rc, AM_SD_OK, "init returns 0");
    check(sd.ready == 1, "the device is ready");
    check(g_f.read_hc2_before_write == 1, "1.8V Signaling Enable is read before the first write (D7.2)");
    check_u(g_f.first_write_word, 0x02Cu, "the first write is to the 02Ch word");
    check_u((g_f.first_write_value >> 24) & 0x7u, 0x1u, "the first write is Software Reset For All (§3.2)");
    check(g_f.nseq >= 4u && g_f.seq[0] == 0u && g_f.seq[1] == 8u && g_f.seq[2] == 55u && g_f.seq[3] == 41u,
          "the sequence opens CMD0, CMD8, CMD55, ACMD41");
    check(seq_ends_with(&g_f, tail, 3u), "the sequence closes CMD2, CMD3, CMD7");
    check_u(g_f.count[0], 1u, "CMD0 once");
    check_u(g_f.count[8], 1u, "CMD8 once");
    check_u(g_f.count[2], 1u, "CMD2 once");
    check_u(g_f.count[3], 1u, "CMD3 once");
    check_u(g_f.count[7], 1u, "CMD7 once");
    check(g_f.count[41] >= 2u, "ACMD41 repeated while the card is busy");
    check_u(g_f.unexpected, 0u, "no other command: never CMD16, CMD6, ACMD6, CMD11, CMD5 (§2 items 7-9, §3.7)");
    check_u(g_f.seq_arg[1], 0x1AAu, "CMD8's argument: VHS 0001b, pattern 0xAA");
    check_u(g_f.acmd41_bad_arg, 0u, "every ACMD41 carries HCS=1, S18R=0, XPC=0, OCR bits 20-21");
    check_u(g_f.acmd41_without_55, 0u, "every ACMD41 is preceded by CMD55");
    check(g_f.max_gap41 < 50000u, "ACMD41s are less than 50 ms apart");
    check(g_f.ntail > 64u, "premise: more than 64 commands, so the tail is read from the ring");
    check_u(tail_arg(&g_f, 0u), 0x12340000u, "CMD7 carries the published RCA in [31:16]");
    for (i = 0u; i < g_f.nseq; i++) {
        if (g_f.seq[i] == 55u) {
            check_u(g_f.seq_arg[i], 0u, "CMD55 during identification carries RCA 0");
            break;
        }
    }
    check_u(sd.rca, 0x1234u, "the RCA is recorded");
    check_u(sd.id_clock_hz, 400000u, "identification clock: 100 MHz / 250 = 400 kHz");
    check_u(sd.data_clock_hz, 25000000u, "data clock: 100 MHz / 4 = 25 MHz");
    check_u(f_clock(&g_f), 25000000u, "the fake is supplying 25 MHz at the end");
    check_u(g_f.id_clock_bad, 0u, "every identification command ran at 200-400 kHz");
    check_u(g_f.cmd_without_clock, 0u, "no command was issued without an SD clock");
    check_u((g_f.w2c >> 16) & 0xFu, 0xEu, "Data Timeout Counter Value is 1110b (§3.6)");
    check_u((g_f.w28 >> 8) & 0xFu, 0xFu, "Power Control: 3.3 V selected and SD Bus Power on (§3.4)");
    check_u(g_f.w34 & 0xFFFFu, 0x33u, "Normal Interrupt Status Enable: the four polled bits");
    check_u(g_f.w34 >> 16, 0xFFu, "Error Interrupt Status Enable: bits 07-00");
    check_u(g_f.signal_nonzero, 0u, "the Signal Enables are never written non-zero (§2 item 1)");
    check_u(g_f.wrote_1v8, 0u, "1.8V Signaling Enable is never written to 1 (§2 item 9)");
    check(g_f.t_first_cmd0 - g_f.t_power_on >= 1000u, "at least 1 ms from bus power to CMD0 (§3.5)");
    check(g_f.t_sd_en_clear - g_f.t_busy_end >= 20u,
          "eight 400 kHz clocks (20 us) between CMD7's busy end and stopping the clock (PL §4.4)");
    check(g_f.pause_checked > 0u, "premise: CONV-SD1 pauses were exercised");
    check_u(g_f.pause_violations, 0u, "every write at or below 400 kHz is followed by four clock periods (CONV-SD1)");
    check_u(g_f.cmd_while_inhibit, 0u, "no command is written while Command Inhibit (CMD) is set");
    check_u(g_f.violations, 0u, "the hook runs between every not-ready status read and the next");
    check_u(g_f.barrier_calls, 2u, "init is bracketed by two barriers");
    check(sd.init_us > 0u, "init records its duration");
}

static void test_identify_refusals(void)
{
    am_sd_rpi4_t sd;
    int rc;

    printf("1b. SDSC (CCS = 0) is refused\n");
    f_default(&g_f);
    g_f.ccs = 0;
    rc = run_init(&sd);
    check_u((uint64_t)rc, AM_SD_ERR_SDSC, "init refuses with sdsc");
    check(sd.ready == 0, "not ready");
    check_u(g_f.count[2], 0u, "CMD2 is never sent");
    check_u((uint64_t)sd.last_error.step, AM_SD_STEP_ACMD41, "the step is ACMD41");
    check((sd.last_error.response & 0xC0000000u) == 0x80000000u,
          "the recorded Response is the OCR: ready, CCS 0");

    printf("1c. no CMD8 answer is refused\n");
    f_default(&g_f);
    g_f.cmd8_mode = CMD8_NO_RESPONSE;
    rc = run_init(&sd);
    check_u((uint64_t)rc, AM_SD_ERR_NO_CMD8_RESPONSE, "init refuses with no-cmd8-response");
    check_u(g_f.count[8], 1u, "CMD8 is not retried on no response");
    check_u(g_f.count[41], 0u, "no ACMD41");
    check(((sd.last_error.int_status >> 16) & 0x3u) == 0x1u,
          "the recorded Error Interrupt Status is Command Timeout Error alone");
    check_u(g_f.rst_cmd, 1u, "the error path ran Software Reset For CMD Line once");
    check_u(g_f.rst_dat, 0u, "and not For DAT Line (CMD8 is not a data command)");

    printf("1d. an ACMD41 busy reply for 1.1 s is refused at 1 s\n");
    f_default(&g_f);
    g_f.busy_us = 1100000u;
    rc = run_init(&sd);
    check_u((uint64_t)rc, AM_SD_ERR_ACMD41_TIMEOUT, "init refuses with acmd41-timeout");
    check_u(g_f.card_ready_seen, 0u, "premise: the card never reported ready");
    check(g_f.now - g_f.t_first41 >= 1000000u, "the refusal comes no earlier than 1 s after the first ACMD41");
    check(g_f.now - g_f.t_first41 < 1050000u, "and within one ACMD41 interval of 1 s - well before 1.1 s");
    check(g_f.n41_after_1s <= 1u, "at most one ACMD41 is issued after the 1 s mark");
    check_u(g_f.count[2], 0u, "CMD2 is never sent");
    f_default(&g_f);
    g_f.busy_us = 900000u;
    rc = run_init(&sd);
    check_u((uint64_t)rc, AM_SD_OK, "the same card busy for 0.9 s is accepted (the bound is not premature)");
    check(g_f.max_gap41 < 50000u, "its ACMD41s stay less than 50 ms apart");

    printf("1e. a bad CMD8 echo is retried once, then refused\n");
    f_default(&g_f);
    g_f.cmd8_mode = CMD8_BAD_ALWAYS;
    rc = run_init(&sd);
    check_u((uint64_t)rc, AM_SD_ERR_CMD8_ECHO, "init refuses with cmd8-echo");
    check_u(g_f.count[0], 2u, "CMD0 twice (steps 1-2 retried once)");
    check_u(g_f.count[8], 2u, "CMD8 twice");
    check_u(g_f.count[41], 0u, "no ACMD41");
    check_u(sd.last_error.response & 0xFFFu, 0x155u, "the recorded Response is the bad echo");
    f_default(&g_f);
    g_f.cmd8_mode = CMD8_BAD_ONCE;
    rc = run_init(&sd);
    check_u((uint64_t)rc, AM_SD_OK, "a bad echo once, then a good one: accepted");
    check_u(g_f.count[0], 2u, "CMD0 twice");
    check_u(g_f.count[8], 2u, "CMD8 twice");
    check_u(sd.cmd8_attempts, 2u, "two attempts recorded");
    f_default(&g_f);
    g_f.cmd8_mode = CMD8_CRC_ONCE;
    rc = run_init(&sd);
    check_u((uint64_t)rc, AM_SD_OK, "a CMD8 response with a CRC error once, then good: accepted after one retry");
    check_u(g_f.count[8], 2u, "CMD8 twice");
    check_u(g_f.rst_cmd, 1u, "the CRC error ran the CMD-line reset");

    printf("1f. RCA 0 makes CMD3 repeat\n");
    f_default(&g_f);
    g_f.rca_seq[0] = 0u;
    g_f.rca_seq[1] = 0x5678u;
    g_f.rca_n = 2u;
    rc = run_init(&sd);
    check_u((uint64_t)rc, AM_SD_OK, "RCA 0 then 0x5678: accepted");
    check_u(g_f.count[3], 2u, "CMD3 twice");
    check_u(sd.rca, 0x5678u, "the second RCA is used");
    check(g_f.ntail > 0u && tail_idx(&g_f, 0u) == 7u && tail_arg(&g_f, 0u) == 0x56780000u,
          "CMD7 carries it");
    f_default(&g_f);
    g_f.rca_seq[0] = 0u;
    g_f.rca_n = 1u;
    rc = run_init(&sd);
    check_u((uint64_t)rc, AM_SD_ERR_RCA_ZERO, "RCA 0 twice: refused with rca-zero (Gate 3 interpretation: one repeat)");
    check_u(g_f.count[3], 2u, "CMD3 exactly twice - bounded");
    check_u(g_f.count[7], 0u, "no CMD7");

    printf("1g. the controller-side refusals\n");
    f_default(&g_f);
    g_f.hc2 = 1u << 3;
    g_f.w3c = g_f.hc2 << 16;
    rc = run_init(&sd);
    check_u((uint64_t)rc, AM_SD_ERR_SIGNALING_1V8, "1.8V Signaling Enable found set: refused");
    check_u(g_f.writes, 0u, "before any write");
    check_u(sd.host_control2_as_found, 0x8u, "the as-found Host Control 2 is recorded");
    f_default(&g_f);
    g_f.caps &= ~(1u << 24);
    rc = run_init(&sd);
    check_u((uint64_t)rc, AM_SD_ERR_NO_3V3, "Voltage Support 3.3V = 0: refused");
    check_u(g_f.nseq, 0u, "no command sent");
    f_default(&g_f);
    g_f.caps &= ~(0xFFu << 8);
    g_f.mbox_hz = 0u;
    rc = run_init(&sd);
    check_u((uint64_t)rc, AM_SD_ERR_BASE_CLOCK_ZERO, "base clock 0 in Capabilities and in the mailbox: refused");
    check_u(g_f.nseq, 0u, "no command sent");
    f_default(&g_f);
    g_f.caps &= ~(0xFFu << 8);
    g_f.mbox_hz = 54000000u;
    rc = run_init(&sd);
    check_u((uint64_t)rc, AM_SD_OK, "Capabilities 0 and mailbox 54 MHz: accepted");
    check(sd.base_clock_from_mailbox == 1, "the base clock is recorded as the mailbox's");
    check_u(sd.id_clock_hz, 397058u, "54 MHz / 136 = 397,058 Hz");
    check_u(sd.data_clock_hz, 13500000u, "54 MHz / 4 = 13.5 MHz");
    f_default(&g_f);
    g_f.version = 0x01u;                          /* 2.00: 8-bit divider, 6-bit base */
    g_f.caps = (1u << 24) | (50u << 8);
    rc = run_init(&sd);
    check_u((uint64_t)rc, AM_SD_OK, "a Version 2.00 controller at 50 MHz: accepted");
    check_u(sd.id_clock_hz, 390625u, "8-bit mode: 50 MHz / 128 = 390,625 Hz");
    check_u(sd.data_clock_hz, 25000000u, "8-bit mode: 50 MHz / 2 = 25 MHz");
    check_u(g_f.id_clock_bad + g_f.data_clock_bad + g_f.pause_violations + g_f.violations, 0u,
            "its clocks, pauses and hook calls are all in bounds");

    printf("1h. a hook that stalls 60 ms inside identification breaks the ACMD41 interval, by name\n");
    f_default(&g_f);
    g_f.busy_us = 200000u;
    g_f.hook_skip_us = 60000u;
    g_f.hook_skip_armed = 1;
    rc = run_init(&sd);
    check_u((uint64_t)rc, AM_SD_ERR_ACMD41_INTERVAL, "init refuses with acmd41-interval");
}

/* ====================================================================== */
/* 2. The divider (§3.3)                                                  */
/* ====================================================================== */

/* The oracle: every divisor A2 §2.2.15 allows, ascending; the first whose
 * frequency is <= target. */
static int oracle(uint32_t base, uint32_t target, int ten_bit, uint32_t *field, uint32_t *freq)
{
    if (base == 0u) {
        return AM_SD_ERR_BASE_CLOCK_ZERO;
    }
    if (ten_bit) {
        uint32_t n;

        for (n = 0u; n <= 0x3FFu; n++) {
            uint64_t div = (n == 0u) ? 1u : 2u * (uint64_t)n;

            if ((uint64_t)base <= (uint64_t)target * div) {
                *field = ((n & 0xFFu) << 8) | (((n >> 8) & 0x3u) << 6);
                *freq = (uint32_t)(base / div);
                return AM_SD_OK;
            }
        }
    } else {
        static const uint32_t sel[] = { 0x00u, 0x01u, 0x02u, 0x04u, 0x08u, 0x10u, 0x20u, 0x40u, 0x80u };
        unsigned i;

        for (i = 0u; i < sizeof(sel) / sizeof(sel[0]); i++) {
            uint64_t div = (sel[i] == 0u) ? 1u : 2u * (uint64_t)sel[i];

            if ((uint64_t)base <= (uint64_t)target * div) {
                *field = sel[i] << 8;
                *freq = (uint32_t)(base / div);
                return AM_SD_OK;
            }
        }
    }
    return AM_SD_ERR_DATA_CLOCK_RANGE;
}

static const uint32_t k_bases[] = {
    0u, 1u, 150000u, 199999u, 200000u, 300000u, 400000u, 400001u, 1000000u,
    10000000u, 25000000u, 25000001u, 33000000u, 41666666u, 50000000u,
    54000000u, 63000000u, 100000000u, 102400000u, 102400001u, 255000000u,
    818400000u, 818400001u, 4000000000u
};

static void test_divider(void)
{
    static const uint32_t targets[] = { 400000u, 25000000u };
    char what[200];
    unsigned b, t;
    int mode;
    uint32_t field = 0u, freq = 0u, ofield = 0u, ofreq = 0u;
    int rc, orc;
    am_sd_rpi4_t sd;

    printf("2a. each mode picks the smallest divisor giving <= target (against a brute-force oracle)\n");
    for (mode = 0; mode <= 1; mode++) {
        for (b = 0u; b < sizeof(k_bases) / sizeof(k_bases[0]); b++) {
            for (t = 0u; t < 2u; t++) {
                rc = am_sd_rpi4_divider(k_bases[b], targets[t], mode, &field, &freq);
                orc = oracle(k_bases[b], targets[t], mode, &ofield, &ofreq);
                snprintf(what, sizeof(what), "%s mode, base %u Hz, target %u Hz: code",
                         mode ? "10-bit" : "8-bit", k_bases[b], targets[t]);
                check_u((uint64_t)rc, (uint64_t)orc, what);
                if (rc == AM_SD_OK && orc == AM_SD_OK) {
                    snprintf(what, sizeof(what), "%s mode, base %u Hz, target %u Hz: field and frequency",
                             mode ? "10-bit" : "8-bit", k_bases[b], targets[t]);
                    check(field == ofield && freq == ofreq && freq <= targets[t], what);
                }
            }
        }
    }
    rc = am_sd_rpi4_divider(33000000u, 25000000u, 0, &field, &freq);
    check(rc == AM_SD_OK && field == 0x0100u && freq == 16500000u,
          "A2 §2.2.15's own example: 33 MHz, 8-bit, 25 MHz target -> 01h, 16.5 MHz");
    rc = am_sd_rpi4_divider(33000000u, 400000u, 0, &field, &freq);
    check(rc == AM_SD_OK && field == 0x4000u && freq == 257812u,
          "A2 §2.2.15's own example: 33 MHz, 8-bit, 400 kHz target -> 40h, about 258 kHz");

    printf("2b. identification at 200-400 kHz or refusal, for the same table of base clocks (0 included)\n");
    for (mode = 0; mode <= 1; mode++) {
        for (b = 0u; b < sizeof(k_bases) / sizeof(k_bases[0]); b++) {
            int want;

            orc = oracle(k_bases[b], 400000u, mode, &ofield, &ofreq);
            want = (k_bases[b] == 0u) ? AM_SD_ERR_BASE_CLOCK_ZERO
                 : (orc == AM_SD_OK && ofreq >= 200000u) ? AM_SD_OK : AM_SD_ERR_ID_CLOCK_RANGE;
            f_default(&g_f);
            g_f.version = mode ? 0x02u : 0x01u;
            g_f.caps = 1u << 24;                 /* base clock field 0: the mailbox's */
            g_f.mbox_hz = k_bases[b];
            rc = run_init(&sd);
            snprintf(what, sizeof(what), "%s mode, base %u Hz: init %s",
                     mode ? "10-bit" : "8-bit", k_bases[b], am_sd_rpi4_error_name(want));
            check_u((uint64_t)rc, (uint64_t)want, what);
            if (want == AM_SD_OK) {
                snprintf(what, sizeof(what), "%s mode, base %u Hz: identification at the oracle's %u Hz, commands in bounds",
                         mode ? "10-bit" : "8-bit", k_bases[b], ofreq);
                check(sd.id_clock_hz == ofreq && g_f.id_clock_bad == 0u && g_f.data_clock_bad == 0u
                      && g_f.pause_violations == 0u, what);
            } else {
                snprintf(what, sizeof(what), "%s mode, base %u Hz: refused before any command", mode ? "10-bit" : "8-bit",
                         k_bases[b]);
                check(g_f.nseq == 0u, what);
            }
        }
    }
}

/* ====================================================================== */
/* 3. The error path (§4.1 steps 6-8)                                     */
/* ====================================================================== */

static int init_ready(am_sd_rpi4_t *sd)
{
    int rc = run_init(sd);

    check_u((uint64_t)rc, AM_SD_OK, "premise: init succeeds");
    g_f.rst_all = g_f.rst_cmd = g_f.rst_dat = 0u;
    memset(g_f.count, 0, sizeof(g_f.count));
    return rc;
}

static void test_error_path(void)
{
    am_sd_rpi4_t sd;
    uint8_t buf[4u * 512u];
    int rc;

    printf("3a. an error on a command without data: CMD-line reset, named error, no retry\n");
    f_default(&g_f);
    g_f.inj_cmd = 55;
    g_f.inj_phase = INJ_CMD;
    g_f.inj_bits = AM_SD_EIS_CMD_CRC;
    g_f.inj_left = 1u;
    rc = run_init(&sd);
    check_u((uint64_t)rc, AM_SD_ERR_CMD_ERROR, "init returns cmd-error");
    check_u(g_f.count[55], 1u, "CMD55 is not retried");
    check_u(g_f.rst_cmd, 1u, "Software Reset For CMD Line once");
    check_u(g_f.rst_dat, 0u, "no DAT-line reset for a command without data");
    check_u((uint64_t)sd.last_error.step, AM_SD_STEP_CMD55, "the step is CMD55");
    check_u(sd.last_error.cmd, 55u, "the command is 55");
    check((sd.last_error.int_status >> 16) == AM_SD_EIS_CMD_CRC, "the raw Error Interrupt Status is recorded");
    check((sd.last_error.int_status & AM_SD_INT_ERROR) != 0u, "with its Error Interrupt summary bit");
    check_u(sd.last_error.present_state & 1u, 1u, "the raw Present State is recorded (Command Inhibit (CMD) still set)");
    check_u(g_f.w30 >> 16, 0u, "the error status is cleared afterwards (A2 §3.10.1 (9))");
    check(sd.last_error.reset_timeout == 0, "the reset completed");

    printf("3b. an error on a data command's command phase: CMD- and DAT-line resets\n");
    f_default(&g_f);
    init_ready(&sd);
    g_f.inj_cmd = 24;
    g_f.inj_phase = INJ_CMD;
    g_f.inj_bits = AM_SD_EIS_CMD_INDEX;
    g_f.inj_left = 1u;
    memset(buf, 0xA5, sizeof(buf));
    rc = am_sd_rpi4_write(&sd, 3u, buf, 1u);
    check_u((uint64_t)rc, AM_SD_ERR_CMD_ERROR, "write returns cmd-error");
    check_u(g_f.count[24], 1u, "CMD24 is not retried");
    check_u(g_f.rst_cmd, 1u, "Software Reset For CMD Line once");
    check_u(g_f.rst_dat, 1u, "Software Reset For DAT Line once");
    check_u((uint64_t)sd.last_error.step, AM_SD_STEP_WRITE, "the step is write");

    printf("3c. an error in the data phase of a read: both resets, named, no retry\n");
    f_default(&g_f);
    init_ready(&sd);
    g_f.inj_cmd = 17;
    g_f.inj_phase = INJ_BUF;
    g_f.inj_bits = AM_SD_EIS_DATA_CRC;
    g_f.inj_left = 1u;
    rc = am_sd_rpi4_read(&sd, 5u, buf, 1u);
    check_u((uint64_t)rc, AM_SD_ERR_DATA_ERROR, "read returns data-error");
    check_u(g_f.count[17], 1u, "CMD17 is not retried");
    check_u(g_f.rst_cmd, 1u, "Software Reset For CMD Line once");
    check_u(g_f.rst_dat, 1u, "Software Reset For DAT Line once");
    check((sd.last_error.int_status >> 16) == AM_SD_EIS_DATA_CRC, "the raw Data CRC Error is recorded");

    printf("3d. a data timeout without Transfer Complete ends a write, both resets\n");
    f_default(&g_f);
    init_ready(&sd);
    g_f.inj_cmd = 24;
    g_f.inj_phase = INJ_XFER;
    g_f.inj_bits = AM_SD_EIS_DATA_TIMEOUT;
    g_f.inj_left = 1u;
    rc = am_sd_rpi4_write(&sd, 6u, buf, 1u);
    check_u((uint64_t)rc, AM_SD_ERR_DATA_ERROR, "write returns data-error");
    check_u(g_f.rst_cmd + g_f.rst_dat, 2u, "one CMD-line and one DAT-line reset");

    printf("3e. Transfer Complete with Data Timeout Error is a completion (A2 §2.2.18 bit 01)\n");
    f_default(&g_f);
    init_ready(&sd);
    g_f.xfer_with_timeout = 1;
    rc = am_sd_rpi4_read(&sd, 7u, buf, 1u);
    check_u((uint64_t)rc, AM_SD_OK, "read succeeds");
    check_u(g_f.rst_cmd + g_f.rst_dat, 0u, "no reset");
    check_u(g_f.w30 >> 16, 0u, "the Data Timeout Error bit is cleared with the Transfer Complete");

    printf("3f. a failure in the second of four blocks stops the read there\n");
    f_default(&g_f);
    init_ready(&sd);
    g_f.inj_cmd = 17;
    g_f.inj_phase = INJ_XFER;
    g_f.inj_bits = AM_SD_EIS_DATA_END_BIT;
    g_f.inj_nth = 1;
    g_f.inj_left = 1u;
    rc = am_sd_rpi4_read(&sd, 8u, buf, 4u);
    check_u((uint64_t)rc, AM_SD_ERR_DATA_ERROR, "read returns data-error");
    check_u(g_f.count[17], 2u, "exactly two CMD17: the failed block is not retried, the rest not attempted");

    printf("3g. a command that never completes is a named timeout, not a hang\n");
    f_default(&g_f);
    init_ready(&sd);
    g_f.never_cmd = 17;
    {
        uint64_t t0 = g_f.now;

        rc = am_sd_rpi4_read(&sd, 9u, buf, 1u);
        check_u((uint64_t)rc, AM_SD_ERR_CMD_TIMEOUT, "read returns cmd-timeout");
        check(g_f.now - t0 >= 100000u, "after at least 100 ms (CONV-SD6)");
        check(g_f.now - t0 < 200000u, "and not much later");
    }
    check_u(g_f.violations, 0u, "the hook ran on every not-ready poll of the wait");

    printf("3h. a card status with an E bit is refused as card-status (§4.1 step 6)\n");
    {
        /* PL §4.10.1 Table 4-42, PDF pp. 147-148, typed in from the table
         * independently of the header: the E bits, and the S bits. */
        static const unsigned e_bits[] = { 31, 30, 29, 28, 27, 26, 24, 23, 22, 21, 20, 19, 16, 15, 3 };
        /*
         * R0466: CURRENT_STATE is carried here as `tran` (4), not as 15.
         * The case's point is unchanged and is R0463's - an S-TYPE bit is
         * NOT an error and must not raise card-status - but CONV-SD9 now
         * reads CURRENT_STATE separately in CMD13's response, and a state
         * of 15 would legitimately fail that check. Keeping 15 here would
         * make this case assert that a card out of `tran` is accepted,
         * which is the opposite of what the release specifies.
         */
        const uint32_t s_bits = (1u << 25) | (1u << 14) | (1u << 13) | (4u << 9)
                              | (1u << 8) | (1u << 6) | (1u << 5);
        static const struct {
            int cmd; uint32_t bit; uint32_t base; int step; int dat; const char *name;
        } cases[] = {
            { 17, 1u << 30, 0x900u, AM_SD_STEP_READ,  1, "CMD17 ADDRESS_ERROR (bit 30)" },
            /* R0466: a 2-block write is now ONE CMD25 (CONV-SD9), so the
             * refusal this case injects belongs to CMD25's own R1. */
            { 25, 1u << 26, 0x900u, AM_SD_STEP_WRITE, 1, "CMD25 WP_VIOLATION (bit 26)" },
            {  7, 1u << 19, 0x700u, AM_SD_STEP_CMD7,  0, "CMD7 ERROR (bit 19)" },
            { 55, 1u << 22, 0x120u, AM_SD_STEP_CMD55, 0, "CMD55 ILLEGAL_COMMAND (bit 22)" },
        };
        static const int s_cmds[] = { 55, 7, 17, 24, 13 };
        uint32_t mask = 0u;
        char what[160];
        unsigned i;

        for (i = 0u; i < sizeof(e_bits) / sizeof(e_bits[0]); i++) {
            mask |= 1u << e_bits[i];
        }
        check_u(mask, AM_SD_CARD_STATUS_ERRORS, "the header's mask is Table 4-42's E bits");
        check_u(s_bits & mask, 0u, "premise: no S-type bit is in the mask");

        for (i = 0u; i < sizeof(cases) / sizeof(cases[0]); i++) {
            unsigned dp0;

            f_default(&g_f);
            if (cases[i].dat) {
                init_ready(&sd);
            }
            g_f.status_cmd = cases[i].cmd;
            g_f.status_bits = cases[i].bit;
            dp0 = g_f.dp_reads + g_f.dp_writes;
            if (cases[i].cmd == 17) {
                rc = am_sd_rpi4_read(&sd, 4u, buf, 2u);
            } else if (cases[i].cmd == 25) {
                memset(buf, 0x5A, sizeof(buf));
                rc = am_sd_rpi4_write(&sd, 4u, buf, 2u);
            } else {
                rc = run_init(&sd);
            }
            snprintf(what, sizeof(what), "%s: returns card-status", cases[i].name);
            check_u((uint64_t)rc, AM_SD_ERR_CARD_STATUS, what);
            snprintf(what, sizeof(what), "%s: last_error names the code, the step and the command", cases[i].name);
            check(sd.last_error.code == AM_SD_ERR_CARD_STATUS && sd.last_error.step == cases[i].step
                  && sd.last_error.cmd == (uint32_t)cases[i].cmd, what);
            snprintf(what, sizeof(what), "%s: not retried (and a 2-block transfer not continued)", cases[i].name);
            check_u(g_f.count[cases[i].cmd], 1u, what);
            snprintf(what, sizeof(what), "%s: Software Reset For CMD Line once", cases[i].name);
            check_u(g_f.rst_cmd, 1u, what);
            snprintf(what, sizeof(what), "%s: Software Reset For DAT Line %s", cases[i].name,
                     cases[i].dat ? "once (a data command)" : "never (not a data command)");
            check_u(g_f.rst_dat, (uint64_t)cases[i].dat, what);
            snprintf(what, sizeof(what), "%s: the raw Response is recorded", cases[i].name);
            check_u(sd.last_error.response, cases[i].base | cases[i].bit, what);
            snprintf(what, sizeof(what), "%s: the line resets completed", cases[i].name);
            check(sd.last_error.reset_timeout == 0, what);
            snprintf(what, sizeof(what), "%s: no data port access after the refusal", cases[i].name);
            check_u(g_f.dp_reads + g_f.dp_writes, dp0, what);
        }

        for (i = 0u; i < sizeof(s_cmds) / sizeof(s_cmds[0]); i++) {
            int rc_r, rc_w;

            f_default(&g_f);
            g_f.status_cmd = s_cmds[i];
            g_f.status_bits = s_bits;
            rc = run_init(&sd);
            rc_r = am_sd_rpi4_read(&sd, 4u, buf, 1u);
            rc_w = am_sd_rpi4_write(&sd, 4u, buf, 1u);
            snprintf(what, sizeof(what),
                     "only S-type bits (CARD_IS_LOCKED, CURRENT_STATE, READY_FOR_DATA, APP_CMD, ...) on CMD%d: init, read and write succeed, no line reset",
                     s_cmds[i]);
            check(rc == AM_SD_OK && rc_r == AM_SD_OK && rc_w == AM_SD_OK
                  && g_f.rst_cmd + g_f.rst_dat == 0u, what);
        }
    }

    printf("3i. the line resets follow the error bits (§4.1 step 7, A2 §3.10.1)\n");
    f_default(&g_f);
    g_f.inj_cmd = 7;
    g_f.inj_phase = INJ_BUSY;
    g_f.inj_bits = AM_SD_EIS_DATA_TIMEOUT;
    g_f.inj_left = 1u;
    rc = run_init(&sd);
    check_u((uint64_t)rc, AM_SD_ERR_CMD_ERROR, "CMD7's busy wait, Data Timeout Error without Transfer Complete: cmd-error");
    check_u((uint64_t)sd.last_error.step, AM_SD_STEP_CMD7, "at step CMD7");
    check_u(g_f.count[7], 1u, "CMD7 is not retried");
    check_u(g_f.rst_cmd, 1u, "Software Reset For CMD Line once");
    check_u(g_f.rst_dat, 1u, "Software Reset For DAT Line once: D04 is a DAT-line error, though CMD7 carries no data");
    f_default(&g_f);
    g_f.inj_cmd = 55;
    g_f.inj_phase = INJ_CMD;
    g_f.inj_bits = AM_SD_EIS_CURRENT_LIMIT;
    g_f.inj_left = 1u;
    rc = run_init(&sd);
    check_u((uint64_t)rc, AM_SD_ERR_CMD_ERROR, "Current Limit Error on CMD55: cmd-error");
    check_u(g_f.rst_cmd + g_f.rst_dat, 2u, "a bit A2 §3.10.1 does not name resets both lines (I-SD9)");
    /* The CMD-line-only case (a Command CRC Error on CMD55) is 3a, unchanged. */

    printf("3j. CMD13 after the last block of a call (§4.3)\n");
    {
        uint8_t blk[3u * 512u];

        memset(blk, 0x3C, sizeof(blk));
        f_default(&g_f);
        init_ready(&sd);
        rc = am_sd_rpi4_write(&sd, 30u, blk, 2u);
        check_u((uint64_t)rc, AM_SD_OK, "a clean 2-block write succeeds");
        check_u(g_f.count[13], 1u, "exactly one CMD13");
        check(tail_idx(&g_f, 0u) == 13u && tail_idx(&g_f, 1u) == 12u && tail_idx(&g_f, 2u) == 25u,
              "R0466 (CONV-SD9): the call issues CMD25, CMD12, then CMD13 - not two CMD24s");
        check_u(tail_arg(&g_f, 0u), 0x12340000u, "CMD13 carries the RCA in [31:16], [15:0] = 0");
        rc = am_sd_rpi4_read(&sd, 30u, blk, 2u);
        check_u((uint64_t)rc, AM_SD_OK, "a clean 2-block read succeeds");
        check_u(g_f.count[13], 2u, "one more CMD13");
        check(tail_idx(&g_f, 0u) == 13u && tail_idx(&g_f, 1u) == 17u && tail_idx(&g_f, 2u) == 17u,
              "the call issues CMD17, CMD17, then CMD13");

        f_default(&g_f);
        init_ready(&sd);
        g_f.status_cmd = 13;
        g_f.status_bits = 1u << 21;
        rc = am_sd_rpi4_write(&sd, 30u, blk, 2u);
        check_u((uint64_t)rc, AM_SD_ERR_CARD_STATUS, "a write whose CMD13 reports CARD_ECC_FAILED (bit 21): card-status");
        check(sd.last_error.step == AM_SD_STEP_CMD13 && sd.last_error.cmd == 13u, "at step CMD13, command 13");
        check(g_f.count[13] == 1u && g_f.count[25] == 1u, "not retried: one CMD13, the CMD25 run not reissued");
        /* R0466: rst_dat is 1 because CONV-SD9's own CMD12 performs the
         * DAT-line reset A2 §3.8.2 names, before CMD13 runs at all. What
         * this case is about is unchanged: the CMD13 REFUSAL adds only the
         * CMD-line reset, because CMD13 carries no data. */
        check(g_f.rst_cmd == 1u && g_f.rst_dat == 1u,
              "the CMD13 refusal adds the CMD-line reset only (the DAT reset is the run's own)");
        check_u(sd.last_error.response, 0x900u | (1u << 21), "the raw Response is recorded");

        f_default(&g_f);
        init_ready(&sd);
        g_f.status_cmd = 13;
        g_f.status_bits = 1u << 19;
        rc = am_sd_rpi4_write(&sd, 30u, blk, 1u);
        check_u((uint64_t)rc, AM_SD_ERR_CARD_STATUS, "a write whose CMD13 reports ERROR (bit 19): card-status");
        check(g_f.count[13] == 1u && g_f.count[24] == 1u && sd.last_error.response == (0x900u | (1u << 19)),
              "not retried, the raw Response recorded");

        f_default(&g_f);
        init_ready(&sd);
        g_f.status_cmd = 13;
        g_f.status_bits = 1u << 21;
        rc = am_sd_rpi4_read(&sd, 30u, blk, 2u);
        check_u((uint64_t)rc, AM_SD_ERR_CARD_STATUS, "a read whose CMD13 reports CARD_ECC_FAILED: card-status");
        check(sd.last_error.step == AM_SD_STEP_CMD13 && g_f.count[13] == 1u && g_f.count[17] == 2u,
              "at step CMD13, not retried");

        f_default(&g_f);
        init_ready(&sd);
        /* R0466: a 3-block write is ONE CMD25, so the refusal this case
         * injects lands on that command's own R1, before any block moves. */
        g_f.status_cmd = 25;
        g_f.status_bits = 1u << 21;
        rc = am_sd_rpi4_write(&sd, 30u, blk, 3u);
        check_u((uint64_t)rc, AM_SD_ERR_CARD_STATUS, "CARD_ECC_FAILED in CMD25's R1: card-status");
        check(sd.last_error.step == AM_SD_STEP_WRITE && sd.last_error.cmd == 25u, "at step write, command 25");
        check(g_f.count[25] == 1u && g_f.count[13] == 0u,
              "refused there: the run is not reissued, and CMD13 never runs");
        /* R0466: the ONE CMD12 here is not the run's own ending - the run
         * never got that far - but A2 §3.10.1 step (10)'s abort command,
         * issued by the data-command recovery this release adds. */
        check_u(g_f.count[12], 1u,
                "A2 §3.10.1 step (10)'s abort command was issued by the recovery");
        check_u(g_f.dp_writes, 0u, "and not one data port write");
        check(g_f.rst_cmd == 1u && g_f.rst_dat == 1u, "both line resets (a data command)");
    }
}

/* ====================================================================== */
/* 4. The wait hook (§2 item 2, ADR-0059 D3)                               */
/* ====================================================================== */

static void test_wait_hook(void)
{
    am_sd_rpi4_t sd;
    uint8_t buf[8u * 512u];
    unsigned h0, u0;
    int rc;

    printf("4a. every poll iteration calls the hook: identification with slow events\n");
    f_default(&g_f);
    g_f.K = 4u;
    g_f.linger = 3u;
    rc = run_init(&sd);
    check_u((uint64_t)rc, AM_SD_OK, "init succeeds with events on the 4th read");
    check(g_f.unready_reads > 100u, "premise: many not-ready status reads happened");
    check_u(g_f.violations, 0u, "no not-ready status read was re-read without a hook call");
    check(g_f.hook_calls >= g_f.unready_reads, "hook calls >= not-ready status reads");

    printf("4b. once per block\n");
    f_default(&g_f);
    g_f.K = 1u;
    init_ready(&sd);
    h0 = g_f.hook_calls;
    u0 = g_f.unready_reads;
    rc = am_sd_rpi4_read(&sd, 0u, buf, 8u);
    check_u((uint64_t)rc, AM_SD_OK, "an 8-block read succeeds");
    check_u(g_f.unready_reads - u0, 0u, "premise: every event was ready on its first read (no poll hooks)");
    check_u(g_f.hook_calls - h0, 8u, "exactly one hook call per block");
    g_f.K = 3u;
    h0 = g_f.hook_calls;
    u0 = g_f.unready_reads;
    rc = am_sd_rpi4_write(&sd, 16u, buf, 8u);
    check_u((uint64_t)rc, AM_SD_OK, "an 8-block write with slow events succeeds");
    check_u(g_f.violations, 0u, "no hook rule violation");
    check(g_f.hook_calls - h0 >= (g_f.unready_reads - u0) + 8u,
          "hook calls >= not-ready reads + one per block");
}

/*
 * 4c/4d - THE DEFAULT (spec §1.1 "The wait hook's default", I-SD14; §8.1
 * item 8). Gate 3 part 3 ships the unit in the image with NO hook installed:
 * the stage's install is the wiring release's. Unset must mean the hook call
 * is skipped and NOTHING ELSE - in particular not a skipped poll, which would
 * turn a bounded wait into a different wait the moment the stage installed
 * the drain, and would make D7.6's hook-interval measurement meaningless.
 *
 * The proof is a pair of runs whose fake is configured identically, one with
 * the hook and one without: the poll counts, the data-port counts and the
 * command counts must be EQUAL. The fake's own hook-rule detector (violations)
 * is what proves the second run really had no hook - it counts exactly the
 * not-ready re-reads that arrived without an intervening hook call.
 */
static void test_wait_hook_unset(void)
{
    am_sd_rpi4_t sd;
    uint8_t buf[8u * 512u];
    unsigned hooked_unready, hooked_dp, hooked_cmd17, hooked_now_calls;
    unsigned h0;
    int rc;

    printf("4c. with a hook installed: the reference run\n");
    f_default(&g_f);
    g_f.K = 3u;
    rc = run_init(&sd);
    check_u((uint64_t)rc, AM_SD_OK, "init succeeds");
    rc = am_sd_rpi4_read(&sd, 0u, buf, 8u);
    check_u((uint64_t)rc, AM_SD_OK, "an 8-block read succeeds");
    check(g_f.hook_calls > 0u, "premise: the hook ran");
    check_u(g_f.violations, 0u, "premise: no hook-rule violation with a hook installed");
    hooked_unready = g_f.unready_reads;
    hooked_dp      = g_f.dp_reads;
    hooked_cmd17   = g_f.count[17];
    hooked_now_calls = (unsigned)(g_f.now / (g_f.us_per_now == 0u ? 1u : g_f.us_per_now));

    printf("4d. with NO hook installed: unset is a no-op, never a skipped poll (I-SD14)\n");
    f_default(&g_f);
    g_f.K = 3u;
    am_sd_rpi4_set_wait_hook(NULL, NULL);          /* the shipped default */
    memset(&sd, 0, sizeof(sd));
    sd.mbox_base_clock_hz = g_f.mbox_hz;
    rc = am_sd_rpi4_init_port(&sd, &g_port);
    check_u((uint64_t)rc, AM_SD_OK, "identification succeeds with no hook installed");
    rc = am_sd_rpi4_read(&sd, 0u, buf, 8u);
    check_u((uint64_t)rc, AM_SD_OK, "an 8-block read succeeds with no hook installed");
    check_u(g_f.hook_calls, 0u, "not one hook call arrived");
    check(g_f.violations > 0u,
          "the fake's hook-rule detector fires, which is how we know the hook was really absent");
    check_u(g_f.unready_reads, hooked_unready, "the same number of not-ready status reads: no poll was skipped");
    check_u(g_f.dp_reads, hooked_dp, "the same number of data port reads");
    check_u(g_f.count[17], hooked_cmd17, "the same number of CMD17s");
    check_u((unsigned)(g_f.now / (g_f.us_per_now == 0u ? 1u : g_f.us_per_now)), hooked_now_calls,
            "the same number of generic-timer reads: the bounded waits are unchanged");

    printf("4e. NULL uninstalls: a hook installed and then removed is not called again\n");
    am_sd_rpi4_set_wait_hook(f_hook, &g_f);
    h0 = g_f.hook_calls;
    rc = am_sd_rpi4_read(&sd, 8u, buf, 2u);
    check_u((uint64_t)rc, AM_SD_OK, "a 2-block read succeeds");
    check(g_f.hook_calls > h0, "premise: the re-installed hook ran");
    am_sd_rpi4_set_wait_hook(NULL, NULL);
    h0 = g_f.hook_calls;
    rc = am_sd_rpi4_read(&sd, 8u, buf, 2u);
    check_u((uint64_t)rc, AM_SD_OK, "a 2-block read succeeds after NULL");
    check_u(g_f.hook_calls, h0, "no call arrived after NULL uninstalled it");
    am_sd_rpi4_set_wait_hook(f_hook, &g_f);        /* leave the fixture as found */
}

/* ====================================================================== */
/* 5. The transactions themselves (§4.2)                                  */
/* ====================================================================== */

static void test_transactions(void)
{
    am_sd_rpi4_t sd;
    uint8_t out[3u * 512u];
    uint8_t in[3u * 512u];
    uint32_t as_found[AM_SD_RPI4_AS_FOUND_WORDS];
    unsigned i;
    int rc;

    printf("5a. a block device that is not initialised touches nothing\n");
    f_default(&g_f);
    memset(&sd, 0, sizeof(sd));
    rc = am_sd_rpi4_read(&sd, 0u, in, 1u);
    check_u((uint64_t)rc, AM_SD_ERR_NOT_READY, "read before init: not-ready");
    check_u(g_f.writes + g_f.dp_reads, 0u, "no register access");

    printf("5b. write then read three blocks\n");
    f_default(&g_f);
    init_ready(&sd);
    for (i = 0u; i < sizeof(out); i++) {
        out[i] = (uint8_t)(0xC3u ^ (i * 13u));
    }
    g_f.barrier_calls = 0u;
    rc = am_sd_rpi4_write(&sd, 10u, out, 3u);
    check_u((uint64_t)rc, AM_SD_OK, "write succeeds");
    check_u(g_f.barrier_calls, 2u, "the write is bracketed by two barriers");
    check(memcmp(g_f.card[10], out, 512u) == 0 && memcmp(g_f.card[11], out + 512u, 512u) == 0
          && memcmp(g_f.card[12], out + 1024u, 512u) == 0, "the card holds the three blocks at LBA 10-12");
    /*
     * R0466 (CONV-SD9, spec §6.1 B1-B3): a 3-block write is ONE counted
     * CMD25 run, not three CMD24s. This is the one existing assertion the
     * release INVERTS, and it inverts by design: the comment it replaces
     * read "CONV-SD5: no CMD25", which is CONV-SD5's third clause - the
     * clause CONV-SD9 supersedes.
     *
     * Every expected register word is computed from am_sd_rpi4.h's own
     * transcribed bit macros, never hard-coded, so a changed transcription
     * FAILS this test instead of being copied into it.
     */
    check_u(g_f.count[25], 1u, "one CMD25 for the whole run (CONV-SD9)");
    check_u(g_f.count[24], 0u, "and not one CMD24");
    check_u(g_f.count[12], 1u, "one CMD12 ends the run");
    check_u(g_f.count[13], 1u, "one CMD13 after it");
    check_u(g_f.dp_writes, 3u * 128u, "128 32-bit data port writes per block (CONV-SD1)");
    check_u(g_f.count_mismatch, 0u, "the block count programmed matches the blocks written");
    check_u(g_f.w04_at_25,
            AM_SD_BLOCK_BYTES | (3u << AM_SD_SHIFT(AM_SD_REG_BLOCK_COUNT)),
            "Block Size 512 and Block Count 3 in one 32-bit write (CONV-SD1)");
    check_u(g_f.w0c_at_25,
            (AM_SD_TM_MULTI_BLOCK | AM_SD_TM_BLOCK_COUNT_EN)
            | (((AM_SD_CMD25 << AM_SD_CMD_INDEX_SHIFT) | AM_SD_RESP_TYPE_R1
                | AM_SD_CMD_DATA_PRESENT) << AM_SD_SHIFT(AM_SD_REG_COMMAND)),
            "Transfer Mode with Multi/Single Block Select and Block Count Enable; CMD25 R1 with data present");
    check_u(g_f.w0c_at_25 & (0x3u << 2), 0u, "Auto CMD Enable is 00b - the CMD12 is explicit");
    check_u(g_f.w0c_at_12,
            (((AM_SD_CMD12 << AM_SD_CMD_INDEX_SHIFT) | AM_SD_RESP_TYPE_R1B
              | AM_SD_CMD_TYPE_ABORT) << AM_SD_SHIFT(AM_SD_REG_COMMAND)),
            "CMD12 is R1b with Command Type Abort (A2 §2.2.6), and no data");
    check_u(g_f.rst_dat, 1u, "the DAT-line reset A2 §3.8.2 names after an Abort command");
    memset(in, 0, sizeof(in));
    rc = am_sd_rpi4_read(&sd, 10u, in, 3u);
    check_u((uint64_t)rc, AM_SD_OK, "read succeeds");
    check(memcmp(in, out, sizeof(out)) == 0, "the three blocks read back byte for byte");
    check_u(g_f.count[17], 3u, "one CMD17 per block (no CMD18)");
    check_u(g_f.dp_reads, 3u * 128u, "128 32-bit data port reads per block");
    check_u(g_f.w0c_at_17, 0x113A0010u, "Transfer Mode read; CMD17 R1 with data present");
    check_u(g_f.dp_bad, 0u, "no data port access outside a data phase");
    check_u(g_f.data_clock_bad, 0u, "data commands ran at <= 25 MHz and >= 200 kHz");
    /* R0466 (spec §6.1 B9): this assertion SPLITS rather than disappearing.
     * CMD18 stays at zero - reads remain single-block, CONV-SD9 - and CMD16
     * and CMD6 are never issued at all. CMD12 and CMD25 moved to the counted
     * assertions above. */
    check_u(g_f.count[18] + g_f.count[16] + g_f.count[6], 0u,
            "no CMD18, CMD16 or CMD6 (reads stay CMD17, one block per command)");
    g_f.card[20][0] = 0x01u; g_f.card[20][1] = 0x02u; g_f.card[20][2] = 0x03u; g_f.card[20][3] = 0x04u;
    rc = am_sd_rpi4_read(&sd, 20u, in, 1u);
    check(rc == AM_SD_OK && in[0] == 0x01u && in[1] == 0x02u && in[2] == 0x03u && in[3] == 0x04u,
          "byte 0 of a block is D[07:00] of the first data port word (A2 §1.7.1)");
    rc = am_sd_rpi4_read(&sd, 0xFFFFFFFFu, in, 2u);
    check_u((uint64_t)rc, AM_SD_ERR_ARGUMENT, "an LBA range past 2^32 is refused as an argument error");
    rc = am_sd_rpi4_read(&sd, 0u, in, 0u);
    check_u((uint64_t)rc, AM_SD_OK, "a zero-block read is a no-op");

    printf("5c. the as-found dump is read-only and complete\n");
    f_default(&g_f);
    for (i = 0u; i < 64u; i++) {
        g_f.dump[i] = 0xA0000000u | i;
    }
    g_f.w3c = 1u << 19;
    am_sd_rpi4_read_as_found_port(&g_port, as_found);
    check_u(g_f.writes, 0u, "no write");
    check_u(as_found[0x14u / 4u], 0xA0000005u, "word 014h as found");
    check_u(AM_SD_AS_FOUND_1V8(as_found), 1u, "1.8V Signaling Enable is visible in the dump");
    check_u(g_f.dp_bad, 1u, "all 64 words were read (the fake counts the one data port read outside a transfer)");

    printf("5d. every code has one distinct name\n");
    {
        int a, b, dup = 0, unnamed = 0;

        for (a = 0; a < AM_SD_ERR_COUNT; a++) {
            if (strcmp(am_sd_rpi4_error_name(a), "?") == 0) {
                unnamed++;
            }
            for (b = a + 1; b < AM_SD_ERR_COUNT; b++) {
                if (strcmp(am_sd_rpi4_error_name(a), am_sd_rpi4_error_name(b)) == 0) {
                    dup++;
                }
            }
        }
        check_u((uint64_t)unnamed, 0u, "no code is unnamed");
        check_u((uint64_t)dup, 0u, "no two codes share a name");
        check(strcmp(am_sd_rpi4_error_name(AM_SD_ERR_COUNT), "?") == 0, "outside the set is \"?\"");
    }
}

/* ====================================================================== */
/* 6. R0466: the counted multi-block write (CONV-SD9)                     */
/*                                                                        */
/* releases/R0466_SD_Write_Speed/specs/sd_write_speed.md §6.1 B. These    */
/* cases live here, beside the fake they need, rather than in a second    */
/* controller model that could drift from this one.                       */
/* ====================================================================== */

static void test_multi_block_run(void)
{
    am_sd_rpi4_t sd;
    uint8_t out[8u * 512u];
    uint8_t in[8u * 512u];
    unsigned i;
    unsigned h0, u0;
    int rc;

    for (i = 0u; i < sizeof(out); i++) {
        out[i] = (uint8_t)(i * 31u + 7u);
    }

    printf("6a. a write of exactly ONE block is still CMD24, with no CMD12 (spec §2.2)\n");
    f_default(&g_f);
    init_ready(&sd);
    rc = am_sd_rpi4_write(&sd, 10u, out, 1u);
    check_u((uint64_t)rc, AM_SD_OK, "the write succeeds");
    check_u(g_f.count[24], 1u, "CMD24 once");
    check_u(g_f.count[25], 0u, "no CMD25: with a count of 1 it IS CMD24, and §6.5 forbids paying for it");
    check_u(g_f.count[12], 0u, "and no CMD12");
    check_u(g_f.w04_at_24,
            AM_SD_BLOCK_BYTES | (1u << AM_SD_SHIFT(AM_SD_REG_BLOCK_COUNT)),
            "Block Size 512 and Block Count 1, exactly as R0463 wrote them");
    check_u(g_f.w0c_at_24 & (AM_SD_TM_MULTI_BLOCK | AM_SD_TM_BLOCK_COUNT_EN), 0u,
            "neither Multi/Single Block Select nor Block Count Enable: Table 2-9's Single Transfer");
    check(memcmp(g_f.card[10], out, 512u) == 0, "the block reached the card");

    printf("6b. an 8-block write is ONE counted CMD25 run, and the hook still runs per block\n");
    f_default(&g_f);
    g_f.K = 1u;
    init_ready(&sd);
    h0 = g_f.hook_calls;
    u0 = g_f.unready_reads;
    rc = am_sd_rpi4_write(&sd, 20u, out, 8u);
    check_u((uint64_t)rc, AM_SD_OK, "the run succeeds");
    check_u(g_f.count[25], 1u, "ONE CMD25 for eight blocks");
    check_u(g_f.count[24], 0u, "and not one CMD24");
    check_u(g_f.count[12], 1u, "one CMD12 ends it");
    check_u(g_f.count[13], 1u, "one CMD13 after that");
    check_u(g_f.dp_writes, 8u * 128u, "eight blocks of 128 32-bit data port writes");
    check_u(g_f.count_mismatch, 0u, "the Block Count programmed matches the blocks written");
    check_u(g_f.w04_at_25,
            AM_SD_BLOCK_BYTES | (8u << AM_SD_SHIFT(AM_SD_REG_BLOCK_COUNT)),
            "Block Size 512 and Block Count 8 in one 32-bit write");
    for (i = 0u; i < 8u; i++) {
        check(memcmp(g_f.card[20u + i], out + 512u * i, 512u) == 0,
              "each block of the run landed at its own LBA, in order");
    }
    /* E-9's N = 1, asserted rather than assumed (spec §6.1 B10). */
    check_u(g_f.unready_reads - u0, 0u, "premise: every event was ready on its first read");
    check_u(g_f.hook_calls - h0, 8u,
            "the wait hook ran once per block of the run (N = 1, ADR-0059 D3)");

    printf("6c. reads are untouched by CONV-SD9: eight CMD17, no CMD18, no CMD25, no CMD12\n");
    memset(g_f.count, 0, sizeof(g_f.count));
    memset(in, 0, sizeof(in));
    rc = am_sd_rpi4_read(&sd, 20u, in, 8u);
    check_u((uint64_t)rc, AM_SD_OK, "the read succeeds");
    check(memcmp(in, out, sizeof(out)) == 0, "the eight blocks read back byte for byte");
    check_u(g_f.count[17], 8u, "one CMD17 per block");
    check_u(g_f.count[18] + g_f.count[25] + g_f.count[12], 0u,
            "no CMD18, no CMD25 and no CMD12 on the read path");

    printf("6d. a CMD13 answering a CURRENT_STATE other than tran fails as state-not-tran\n");
    f_default(&g_f);
    init_ready(&sd);
    g_f.state13 = 7u;                                  /* PL Table 4-42: prg */
    rc = am_sd_rpi4_write(&sd, 30u, out, 4u);
    check_u((uint64_t)rc, AM_SD_ERR_STATE_NOT_TRAN, "the call fails with state-not-tran");
    check_u((uint64_t)sd.last_error.step, AM_SD_STEP_CMD13, "at step CMD13");
    check_u(sd.last_error.response, 0x100u | (7u << 9), "the raw Response is recorded");
    check_u(g_f.count[13], 1u, "no retry: exactly one CMD13");
    check_u(g_f.count[25], 1u, "and the run itself is not reissued");
    f_default(&g_f);
    init_ready(&sd);
    g_f.state13 = 4u;                                  /* tran */
    rc = am_sd_rpi4_write(&sd, 30u, out, 4u);
    check_u((uint64_t)rc, AM_SD_OK, "a card answering tran passes - the check is not always-on");

    printf("6e. an error at block k of a run: named at block k's LBA, and no further block written\n");
    f_default(&g_f);
    init_ready(&sd);
    g_f.inj_cmd = 25;
    g_f.inj_phase = INJ_BUF;
    g_f.inj_bits = AM_SD_EIS_DATA_CRC;
    g_f.inj_block = 3;
    g_f.inj_left = 1u;
    rc = am_sd_rpi4_write(&sd, 40u, out, 8u);
    check_u((uint64_t)rc, AM_SD_ERR_DATA_ERROR, "the call fails with data-error");
    check_u(sd.last_error.lba, 43u,
            "last_error.lba names block 3 of the run, not the run's first (I-lba)");
    check_u(g_f.dp_writes, 3u * 128u, "the three blocks before it were written, and no more");
    check(g_f.rst_cmd >= 1u && g_f.rst_dat >= 1u, "both line resets ran (A2 §3.10.1 (3)(6))");
    check(g_f.count[12] >= 1u,
          "A2 §3.10.1 step (10)'s abort command was issued by the recovery");
    check_u(g_f.count[13], 0u, "and the failed call never reached CMD13");

    printf("6f. a count past A2 §2.2.3's 16-bit Block Count is refused as argument\n");
    f_default(&g_f);
    init_ready(&sd);
    rc = am_sd_rpi4_write(&sd, 0u, out, AM_SD_MAX_BLOCK_COUNT + 1u);
    check_u((uint64_t)rc, AM_SD_ERR_ARGUMENT, "65,536 blocks: argument, not a truncated count");
    check_u(g_f.count[25] + g_f.count[24], 0u, "no command was issued at all");
}

int main(void)
{
    printf("=== R0463 EMMC2 block device (am_sd_rpi4) - host acceptance against a fake controller ===\n");
    test_identify_sdhc();
    test_identify_refusals();
    test_divider();
    test_error_path();
    test_wait_hook();
    test_wait_hook_unset();
    test_transactions();
    test_multi_block_run();                 /* R0466 (CONV-SD9) */
    printf("=== %d checks, %d failures ===\n", g_checks, g_failures);
    if (g_failures == 0) {
        printf("  [PASS] R0463 am_sd_rpi4: all %d checks\n", g_checks);
        return 0;
    }
    return 1;
}
