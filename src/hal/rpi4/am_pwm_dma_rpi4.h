/*
 * am_pwm_dma_rpi4.h - R0454 (ADR-0056 D1-D5, D7): the PWM1 FIFO fed by one
 * DREQ-paced BCM2711 DMA channel from a chain of segments, each with its own
 * self-linked hold control block.
 *
 * WHAT THIS IS. The engine drains a chain of N segments of S stereo pairs at
 * the PWM's physical rate, paced by PWM1's DREQ (DREQ 1, PERMAP 1). Every
 * segment C_i is followed by its own hold H_i, a 16-pair buffer holding
 * segment i's last pair and linked to itself, so an engine that outruns the
 * producer replays the last pair it delivered (ADR-0046 R1, D5) and never
 * stale audio. The producer appends segment k by publishing it (data, hold,
 * both control blocks; cleaned to the Point of Coherency; dsb) and only then
 * linking it from the tail's control block AND the tail's hold, in memory
 * (D4). No pause and no NEXTCONBK register write is ever made.
 *
 * THE SPLIT (Gate 3 brief). The .c has two parts:
 *   part 1, THE CHAIN LOGIC - the seq bookkeeping, the append decisions,
 *     the hold invariants, the watchdog rules, the self-tests and the
 *     whole-queue read. It reaches the engine ONLY through an
 *     am_pwm_dma_port_t, so the host unit
 *     (releases/R0454_Audio_DMA_Delivery/tests/host/test_pwm_dma_chain.c)
 *     compiles this very translation unit and drives part 1 against a
 *     simulated engine and a simulated cache;
 *   part 2, THE MMIO PORT - the register accesses, the cache maintenance,
 *     the channel choice and the static storage. Target only; it compiles
 *     on the host but is never called there.
 *
 * THE DRIVER NEVER PRINTS AND NEVER CALLS THE MAILBOX (D1): it runs inside
 * the UART's and the mailbox's wait hooks, so either would recurse. It
 * records its status in am_pwm_dma_chain_t; main.c prints it.
 * tools/check_rpi4_boot_image.sh enforces both, on this file and on
 * am_audio_rpi4.c.
 *
 * SOURCES (No Magic 7.2, No Fabricated Knowledge 6.4). The "BCM2711 ARM
 * Peripherals" datasheet: chapter 4 as stored with R0440
 * (releases/R0440_Display_DMA_Line_Copy/docs/sources/
 * bcm2711_ch4_dma_controller.txt - Tables 34/35 the CB, 38 CS, 39 CONBLK_AD,
 * 40 TI, 43 TXFR_LEN, 46 DEBUG, 47 Lite TI, 48 Lite TXFR_LEN, 49 Lite DEBUG,
 * 62 ENABLE, and section 4.2.1.3 the DREQ table and PACTL_CS), and R0454's
 * own extracts (releases/R0454_Audio_DMA_Delivery/docs/sources/ - chapter 8
 * PWM with Table 155 DMAC; section 4.5 DMA Lite). The Gate 0 findings are
 * F-AD1..F-AD15 in that release's docs/research_gate0.md.
 *
 * NOT HARDWARE-VALIDATED (Manifest 34.5). The re-fetch premise (a
 * self-linked hold is fetched from memory at every transfer start, D4), the
 * FIFO depth (R-AD3) and the DREQ/PANIC threshold semantics are target
 * VERIFYs of R0454's Gate 4 session (ADR-0056 D8.9, D8.10, D9).
 *
 * Per ADR-0008 this is a concrete Pi 4 driver, confined to src/hal/rpi4/.
 */
#ifndef AMINDS_HAL_RPI4_AM_PWM_DMA_RPI4_H
#define AMINDS_HAL_RPI4_AM_PWM_DMA_RPI4_H

#include <stdint.h>

/*
 * D2's geometry: N = 8 segments of S = 256 pairs (2 KiB, 4.6175 ms at
 * 55,441.5 pairs/s), each with a 16-pair hold (128 B, 0.29 ms, one "lap").
 * The static storage is sized by these. The chain carries its OWN n and s
 * (at most these) so the host unit can run D4's N = 2 wrap-around and short
 * segments against the same code; the target always binds 8 x 256.
 */
#define AM_PWM_DMA_NSEG        8u
#define AM_PWM_DMA_SEG_PAIRS   256u
#define AM_PWM_DMA_HOLD_PAIRS  16u
#define AM_PWM_DMA_NCB         (1u + 2u * AM_PWM_DMA_NSEG)   /* H_init + C_i + H_i */

/*
 * Control-block indices in am_pwm_dma_store_t.cb[]: [0] is H_init, then
 * C_0 H_0 C_1 H_1 ... Hold-buffer indices in .hold[]: [0] is h_init, then
 * h_0 h_1 ...
 */
#define AM_PWM_DMA_CB_HINIT    0u
#define AM_PWM_DMA_CB_C(i)     (1u + 2u * (uint32_t)(i))
#define AM_PWM_DMA_CB_H(i)     (2u + 2u * (uint32_t)(i))

/*
 * ARM physical -> legacy master (bus) address (datasheet section 1.2.4,
 * F-AD15): the low 30 bits OR 0xC000_0000, R0440's ARM_TO_VC_BUS. The Lite
 * engines reach the first gigabyte through ENABLE.PAGELITE (Table 62, reset
 * 0, never written), so everything the engine reads must lie below
 * 0x4000_0000; part 2 checks it rather than assuming it.
 */
#define AM_PWM_DMA_BUS(p) \
    ((((uint32_t)(uintptr_t)(p)) & 0x3FFFFFFFu) | 0xC0000000u)
#define AM_PWM_DMA_RAM_LIMIT 0x40000000u

/*
 * The destination: PWM1's FIF1, legacy address 0x7E20C800 + 0x18 (chapter
 * 8.6, Table 152: "the PWM1 register base address is 0x7e20c800"; FIF1 at
 * offset 0x18). The chip's peripherals are addressed by their legacy master
 * addresses from the DMA (chapter 4.1).
 */
#define AM_PWM_DMA_FIF1_BUS    0x7E20C818u

/*
 * TI fields (Table 40 full / Table 47 Lite), each by name (D1). Every field
 * this design sets to 0 is written through its own macro too, so the value
 * of AM_PWM_DMA_TI is readable field by field.
 */
#define AM_PWM_DMA_TI_INTEN(v)        (((uint32_t)(v) & 1u) << 0)
#define AM_PWM_DMA_TI_WAIT_RESP(v)    (((uint32_t)(v) & 1u) << 3)
#define AM_PWM_DMA_TI_DEST_INC(v)     (((uint32_t)(v) & 1u) << 4)
#define AM_PWM_DMA_TI_DEST_WIDTH(v)   (((uint32_t)(v) & 1u) << 5)
#define AM_PWM_DMA_TI_DEST_DREQ(v)    (((uint32_t)(v) & 1u) << 6)
#define AM_PWM_DMA_TI_SRC_INC(v)      (((uint32_t)(v) & 1u) << 8)
#define AM_PWM_DMA_TI_SRC_WIDTH(v)    (((uint32_t)(v) & 1u) << 9)
#define AM_PWM_DMA_TI_SRC_DREQ(v)     (((uint32_t)(v) & 1u) << 10)
#define AM_PWM_DMA_TI_BURST_LENGTH(v) (((uint32_t)(v) & 0xFu) << 12)
#define AM_PWM_DMA_TI_PERMAP(v)       (((uint32_t)(v) & 0x1Fu) << 16)
#define AM_PWM_DMA_TI_WAITS(v)        (((uint32_t)(v) & 0x1Fu) << 21)

/* DREQ 1 = "DSI0 / PWM1", selected for PWM1 by PACTL_CS bit 23 (section
 * 4.2.1.3's table and footnote; F-AD2). */
#define AM_PWM_DMA_DREQ_PWM1   1u

/*
 * D1's TI, the same for every CB. WAIT_RESP 1: "the DMA WAIT_RESP mechanism
 * can be used to ensure that only one write is in flight at any one time"
 * (section 4.2.1.3). DEST_DREQ 1, PERMAP 1: the writes are paced by PWM1's
 * DREQ. SRC_INC 1, 32-bit widths, no burst, no waits, no interrupt.
 *   = (1<<3) | (1<<6) | (1<<8) | (1<<16) = 0x00010148.
 */
#define AM_PWM_DMA_TI ( AM_PWM_DMA_TI_INTEN(0)          \
                      | AM_PWM_DMA_TI_WAIT_RESP(1)      \
                      | AM_PWM_DMA_TI_DEST_INC(0)       \
                      | AM_PWM_DMA_TI_DEST_WIDTH(0)     \
                      | AM_PWM_DMA_TI_DEST_DREQ(1)      \
                      | AM_PWM_DMA_TI_SRC_INC(1)        \
                      | AM_PWM_DMA_TI_SRC_WIDTH(0)      \
                      | AM_PWM_DMA_TI_SRC_DREQ(0)       \
                      | AM_PWM_DMA_TI_BURST_LENGTH(0)   \
                      | AM_PWM_DMA_TI_PERMAP(AM_PWM_DMA_DREQ_PWM1) \
                      | AM_PWM_DMA_TI_WAITS(0) )

/*
 * The bits Table 47 marks RESERVED on a Lite channel: 31:26, 11
 * (SRC_IGNORE on a full channel), 7 (DEST_IGNORE), 2:1 (TDMODE and a
 * reserved bit). They must be written 0; on a full channel the same bits
 * (NO_WIDE_BURSTS, SRC_IGNORE, DEST_IGNORE, TDMODE) are written 0 too. The
 * host unit asserts AM_PWM_DMA_TI has none of them.
 */
#define AM_PWM_DMA_TI_LITE_RESERVED 0xFC000886u

/* CS bits the chain logic reads (Table 38). */
#define AM_PWM_DMA_CS_ACTIVE          (1u << 0)
#define AM_PWM_DMA_CS_END             (1u << 1)
#define AM_PWM_DMA_CS_INT             (1u << 2)
#define AM_PWM_DMA_CS_DREQ_STOPS_DMA  (1u << 5)
#define AM_PWM_DMA_CS_ERROR           (1u << 8)
#define AM_PWM_DMA_CS_RESET           (1u << 31)

/*
 * One control block (Table 34 full / Table 35 Lite): word 4 is STRIDE on a
 * full channel and "Reserved - set to zero" on a Lite one; both are written
 * 0. Words 6-7 are reserved, 0. The block is 8 words; it is aligned (and
 * therefore padded) to 64 bytes so that no CB shares a Cortex-A72 cache line
 * with any other object (D2, R0440 D1's rule) - the ARM cleans one while the
 * engine may be fetching a neighbour.
 */
typedef struct am_pwm_dma_cb {
    uint32_t ti;
    uint32_t source_ad;
    uint32_t dest_ad;
    uint32_t txfr_len;
    uint32_t word4;       /* STRIDE (full) / reserved (Lite): 0 */
    uint32_t nextconbk;
    uint32_t word6;       /* reserved: 0 */
    uint32_t word7;       /* reserved: 0 */
} __attribute__((aligned(64))) am_pwm_dma_cb_t;

/*
 * Everything the engine reads, in ONE object (D2: static .bss, 64-byte
 * aligned, about 18 KiB): the 17 CBs (1,088 B), the eight 2 KiB segment
 * buffers and the nine 128 B hold buffers. One object so that the
 * below-1 GB check is one range and no other .bss object can share a line
 * with any of it. Each segment row (2,048 B) and hold row (128 B) is a
 * multiple of 64, so every buffer starts on a line.
 */
typedef struct am_pwm_dma_store {
    am_pwm_dma_cb_t cb[AM_PWM_DMA_NCB];
    uint32_t seg[AM_PWM_DMA_NSEG][2u * AM_PWM_DMA_SEG_PAIRS] __attribute__((aligned(64)));
    uint32_t hold[1u + AM_PWM_DMA_NSEG][2u * AM_PWM_DMA_HOLD_PAIRS] __attribute__((aligned(64)));
} __attribute__((aligned(64))) am_pwm_dma_store_t;

/*
 * THE PORT: everything part 1 needs from the engine and the memory system.
 * Part 2 implements it with MMIO and cache maintenance; the host unit with a
 * simulated engine that fetches CBs from a simulated DRAM at every transfer
 * start, where a store becomes visible only at its clean or at an earlier
 * random eviction.
 */
typedef struct am_pwm_dma_port {
    uint32_t (*conblk_ad)(void *ctx);   /* CONBLK_AD: the current CB (Table 39) */
    uint32_t (*txfr_len)(void *ctx);    /* TXFR_LEN's XLENGTH: bytes left (Tables 43/48) */
    uint32_t (*cs)(void *ctx);          /* CS (Table 38) */
    uint64_t (*now)(void *ctx);         /* the ARM generic timer */
    void     (*clean)(void *ctx, const void *p, uint32_t bytes);  /* dc cvac, to the PoC */
    void     (*barrier)(void *ctx);     /* dsb sy */
    void     (*arm)(void *ctx, uint32_t cb_bus);   /* D1's arming, on cb_bus */
    void     (*quiesce)(void *ctx);     /* D7's fallback steps 1-3 */
    void     *ctx;
} am_pwm_dma_port_t;

/*
 * THE SOURCE: what the chain asks the audio producer. prefill_ready: the ring
 * holds TARGET_FILL (D3). can_fill: the ring can deliver n pairs through the
 * resampler without running dry. fill: write n pairs (2n words, right then
 * left, today's order) into `words`.
 */
typedef struct am_pwm_dma_source {
    int  (*prefill_ready)(void *ctx);
    int  (*can_fill)(void *ctx, uint32_t npairs);
    void (*fill)(void *ctx, uint32_t *words, uint32_t npairs);
    void *ctx;
} am_pwm_dma_source_t;

/* Chain states. */
enum {
    AM_PWM_DMA_OFF = 0,     /* not armed (or stopped by am_pwm_dma_chain_stop) */
    AM_PWM_DMA_PREFILL,     /* armed on H_init; the first link waits for TARGET_FILL (D3) */
    AM_PWM_DMA_RUNNING,     /* the first link is made */
    AM_PWM_DMA_FAILED       /* fallen back (D7): sticky for the rest of the boot */
};

/* The recorded fallback reason (D7), printed by main.c at every stage. */
enum {
    AM_PWM_DMA_REASON_NONE = 0,
    AM_PWM_DMA_REASON_NO_CHANNEL,   /* no usable channel in the firmware's mask (D1) */
    AM_PWM_DMA_REASON_RANGE,        /* the storage lies above 0x4000_0000 */
    AM_PWM_DMA_REASON_PACING,       /* self-test stage 1 failed (init) */
    AM_PWM_DMA_REASON_REFETCH,      /* self-test stage 2 failed (first link) */
    AM_PWM_DMA_REASON_CS_ERROR,     /* CS.ERROR at a producer call */
    AM_PWM_DMA_REASON_STALL_HOLD,   /* watchdog rule 1 */
    AM_PWM_DMA_REASON_STALL_SEGMENT,/* watchdog rule 2 */
    AM_PWM_DMA_REASON_UNKNOWN_CB    /* CONBLK_AD outside the known set */
};

/*
 * D8's chain-side counters. Every one counts from its last reset
 * (am_pwm_dma_counters_reset, called at the prime - the window's start);
 * the audio driver snapshots them at the run's end (the window's end).
 */
typedef struct am_pwm_dma_counters {
    uint32_t hold_episodes;   /* starvation holds: the engine in the tail's
                               * self-linked hold, one per episode */
    uint32_t late_links;      /* appends whose tail was the engine's current
                               * CB or its hold at that call's read */
    uint32_t min_fresh;       /* smallest pre-append count of queued fresh
                               * segments at a call (0xFFFFFFFF = no call) */
    uint32_t ring_short;      /* calls where a segment was free, fewer than
                               * N-1 were queued, and the ring lacked a segment */
    uint32_t errors;          /* CS.ERROR or an unknown CONBLK_AD */
    uint32_t stalls;          /* watchdog rule 1 or rule 2 */
    uint32_t fallbacks;
    uint32_t appends;         /* segments appended (a diagnostic) */
} am_pwm_dma_counters_t;

typedef struct am_pwm_dma_chain {
    /* Bound once (part 2 on the target, the host unit on the host). */
    am_pwm_dma_store_t      *st;
    const am_pwm_dma_port_t *port;
    uint32_t nseg;            /* N: 8 on the target; 2..8 on the host */
    uint32_t spairs;          /* S: 256 on the target; 1..256 on the host */
    uint32_t hold_r;          /* H_init's pair: sample_to_pwm(0) twice (D2) */
    uint32_t hold_l;
    uint64_t lap_ticks;       /* one 16-pair hold lap in timer ticks */
    uint64_t ms_ticks;        /* one millisecond in timer ticks */

    int      state;

    /* THE RECORDED STATUS (D1: the driver records, main.c prints). */
    uint32_t mask;            /* the firmware's usable-channel mask, as passed */
    int      channel;         /* the chosen channel, -1 = none */
    int      lite;            /* 1 = a DMA-Lite channel (7..10), 0 = full (0..6) */
    int      debug_lite;      /* DEBUG.LITE (bit 28) read back at arming, -1 = never */
    int      pacing;          /* self-test stage 1: 0 not run, 1 pass, -1 fail */
    int      refetch;         /* self-test stage 2: 0 not run, 1 pass, -1 fail */
    int      reason;          /* AM_PWM_DMA_REASON_*, sticky */
    uint32_t reason_word;     /* the CS / CONBLK_AD / TXFR_LEN word at the failure */
    uint32_t quiesce_timeouts;/* bounded waits in step 2 of D7 that expired */

    /* D4's bookkeeping. seq 0 = never assigned; appended segments get 1, 2, ... */
    uint32_t seq[AM_PWM_DMA_NSEG];
    uint32_t next_seq;
    int      tail;            /* the last appended slot, -1 = H_init */
    int      linked[1u + AM_PWM_DMA_NSEG];     /* hold index: its in-memory link is no longer self */
    uint64_t t_link[1u + AM_PWM_DMA_NSEG];     /* when that link's dsb completed (the self-test's origin) */
    int      seen[1u + AM_PWM_DMA_NSEG];       /* A1: the engine sighted in this re-linked hold */
    uint64_t t_seen[1u + AM_PWM_DMA_NSEG];     /* A1: the first sighting's time - watchdog rule 1's origin */

    /* Watchdog rule 2 (D7): the last (CONBLK_AD, TXFR_LEN) seen in a segment. */
    int      r2_valid;
    uint32_t r2_conblk;
    uint32_t r2_txfr;
    uint64_t r2_since;

    uint32_t ep_seq;          /* the seq of the tail hold whose starvation was
                               * last counted (0 = H_init; 0xFFFFFFFF = none):
                               * each tail hold is one episode at most */

    am_pwm_dma_counters_t cnt;
} am_pwm_dma_chain_t;

/* ---- part 1: the chain logic (host-built) ---------------------------- */

/*
 * Bind the chain to its storage, its port and its geometry. State OFF,
 * status cleared. `lap_ticks` is one 16-pair hold lap and `ms_ticks` one
 * millisecond, both in the port's timer ticks. `hold_r`/`hold_l` are
 * H_init's pair.
 */
void am_pwm_dma_chain_bind(am_pwm_dma_chain_t *ch, am_pwm_dma_store_t *st,
                           const am_pwm_dma_port_t *port,
                           uint32_t nseg, uint32_t spairs,
                           uint64_t lap_ticks, uint64_t ms_ticks,
                           uint32_t hold_r, uint32_t hold_l);

/*
 * D7 re-initialisation step 2's first part (the fallback sequence's steps
 * 1-3 through port->quiesce), only if the chain is live. The caller then
 * performs step 4 (PWM_CTL.CLRF, as init writes PWM_CTL). A FAILED chain
 * stays FAILED; any other ends OFF.
 */
void am_pwm_dma_chain_stop(am_pwm_dma_chain_t *ch);

/*
 * D7 re-initialisation steps 3-5: rewrite every segment, CB and hold; arm
 * on H_init (self-linked); run the pacing self-test (a bounded busy-wait of
 * at most 5 ms); enter the prefill. Returns 0 (state PREFILL) or -1: the
 * chain is FAILED - now (the pacing self-test failed; the engine has been
 * quiesced and the caller must perform step 4) or since earlier (sticky).
 */
int am_pwm_dma_chain_arm(am_pwm_dma_chain_t *ch);

/*
 * One producer call's chain work (D4, D7, D8): read CS and CONBLK_AD once,
 * run the runtime detection and the watchdog, count, and append every
 * segment that is free while fewer than N-1 are queued and the source can
 * fill one; in the prefill, only once the source is prefill-ready, and then
 * run the re-fetch self-test. `now` is the caller's one timer read for this
 * call. On any failure the engine is quiesced and the chain is FAILED; the
 * caller performs step 4 and switches to the polled drain.
 */
void am_pwm_dma_service(am_pwm_dma_chain_t *ch, const am_pwm_dma_source_t *src,
                        uint64_t now);

/*
 * D6: the chain's part of the whole output queue, in pairs - the queued
 * fresh segments x S plus the current segment's remainder (TXFR_LEN / 8; 0
 * in a hold). The controller's own read: CONBLK_AD, TXFR_LEN, CONBLK_AD
 * again, retried on a change. 0 unless the chain is PREFILL or RUNNING.
 */
uint32_t am_pwm_dma_queued_pairs(am_pwm_dma_chain_t *ch);

/* D8: reset the chain-side counters (the window's start, at the prime). */
void am_pwm_dma_counters_reset(am_pwm_dma_chain_t *ch);

/* 1 once the chain has fallen back (D7), else 0. */
int am_pwm_dma_failed(const am_pwm_dma_chain_t *ch);

/* A fixed name for a reason code, for main.c's print (no formatting here). */
const char *am_pwm_dma_reason_name(int reason);

/* ---- part 2: the MMIO port (target only) ----------------------------- */

/*
 * The one chain of the board: on the first call choose the channel from
 * `mask` (D1: the lowest usable DMA-Lite channel 7..10, else the lowest
 * usable full channel 0..6), check the storage's reach, and bind the static
 * chain to the MMIO port with N = 8, S = 256. Later calls return the same
 * chain untouched (the mask is queried once per boot and a fallback is
 * sticky). With no usable channel, or storage above 0x4000_0000, the chain
 * is returned FAILED with its reason recorded. Never prints.
 */
am_pwm_dma_chain_t *am_pwm_dma_rpi4_open(uint32_t mask, uint64_t lap_ticks,
                                         uint64_t ms_ticks,
                                         uint32_t hold_r, uint32_t hold_l);

/*
 * D8.10 (R-AD3's VERIFY) helper: PWM_DMAC.ENAB = 0 alone - the first step
 * of the fallback sequence, with nothing after it - so the caller can time
 * the FIFO's drain from the instant the DREQ-paced refill stops.
 */
void am_pwm_dma_rpi4_dreq_disable(void);

#endif /* AMINDS_HAL_RPI4_AM_PWM_DMA_RPI4_H */
