# R0440 — Implementation specification: the DMA line copy

**Authority (§11.1):** ADR-0048 (pending Gate 2 / ratification) >
this spec > the tests > the code. Every register, bit and address below
is from the Gate 0 record (F-DM1–F-DM10; the sources in
`docs/sources/`). Nothing here touches `src/machine/`, `include/aminds/`
or the host mock.

## 1. `src/hal/rpi4/am_dma_rpi4.h/.c` — the channel driver (new, board-confined)

```c
#define DMA_BASE        (PERIPHERAL_BASE + 0x7000u)   /* legacy 0x7e007000 -> ARM 0xFE007000 (F-DM2/F-DM9) */
#define DMA_CH(n)       (DMA_BASE + 0x100u * (n))     /* channel n, n = 0..14 (F-DM2)                      */
#define DMA_ENABLE      (DMA_BASE + 0xFF0u)           /* global enable bits (F-DM8)                        */
#define DMA_INT_STATUS  (DMA_BASE + 0xFE0u)           /* read for the diagnostic line only                 */
/* per-channel offsets (F-DM4) */
#define DMA_CS          0x00u
#define DMA_CONBLK_AD   0x04u
#define DMA_TI          0x08u   /* read-only: loaded from the CB */
#define DMA_SOURCE_AD   0x0Cu
#define DMA_DEST_AD     0x10u
#define DMA_TXFR_LEN    0x14u
#define DMA_STRIDE      0x18u
#define DMA_NEXTCONBK   0x1Cu
#define DMA_DEBUG       0x20u
/* CS bits (F-DM5) */
#define DMA_CS_ACTIVE   (1u << 0)
#define DMA_CS_END      (1u << 1)    /* W1C */
#define DMA_CS_INT      (1u << 2)
#define DMA_CS_ERROR    (1u << 8)
#define DMA_CS_RESET    (1u << 31)   /* W1SC */
/* TI bits (F-DM6) */
#define DMA_TI_INTEN      (1u << 0)
#define DMA_TI_TDMODE     (1u << 1)
#define DMA_TI_WAIT_RESP  (1u << 3)
#define DMA_TI_DEST_INC   (1u << 4)
#define DMA_TI_DEST_WIDTH (1u << 5)   /* 128-bit destination writes */
#define DMA_TI_SRC_INC    (1u << 8)
#define DMA_TI_SRC_WIDTH  (1u << 9)   /* 128-bit source reads       */

typedef struct am_dma_cb {            /* Table 34 (F-DM3): 8 words, 256-bit aligned; 64 here so no CB shares a cache line */
    uint32_t ti, source_ad, dest_ad, txfr_len, stride, nextconbk, reserved0, reserved1;
} __attribute__((aligned(64))) am_dma_cb_t;

typedef struct am_dma_rpi4 {
    uint32_t mask;      /* the firmware's usable-channel mask (tag 0x60001), as returned */
    int      channel;   /* the chosen channel 0..6, or -1 = none usable -> fallback      */
    uint32_t debug0;    /* DEBUG readback after the first transfer (diagnostic)          */
    uint32_t cs_err;    /* CS with ERROR after the first transfer, if any (diagnostic)   */
    uint32_t stalls;    /* polls that found ACTIVE still set before an arm (previous line's copy) */
    uint32_t timeouts;  /* bounded waits that expired -> the line dropped, fallback engaged       */
    uint32_t errors;    /* CS.ERROR seen on the poll                                             */
} am_dma_rpi4_t;

int  am_dma_rpi4_init(am_dma_rpi4_t *d);            /* mask query, choose, ENABLE bit, CS.RESET; 0 = ok, -1 = no channel */
void am_dma_rpi4_arm(const am_dma_rpi4_t *d, const am_dma_cb_t *cb);   /* clean cb; dsb; CONBLK_AD = bus(cb); CS = ACTIVE | END | INT */
void am_dma_rpi4_stop(am_dma_rpi4_t *d);            /* CS = RESET; brief re-poll - the timeout path, before the fallback */
int  am_dma_rpi4_busy(const am_dma_rpi4_t *d);      /* CS.ACTIVE != 0 */
int  am_dma_rpi4_wait_idle(am_dma_rpi4_t *d);       /* bounded spin until !busy; samples CS.ERROR; dsb after the last read; 0 = idle, -1 = timeout */
void am_dma_rpi4_reset_counters(am_dma_rpi4_t *d);  /* stalls/timeouts/errors = 0 (per run) */
```

- **Mask query:** one property message, tag `0x00060001`, request
  length 0, response u32 (F-DM10), through the mailbox helper
  `am_fb_rpi4.c` already has (exposed to the driver, or the query placed
  in `am_fb_rpi4.c` and its result handed over — Gate 3's choice,
  recorded). **Ordering constraint, load-bearing (§16.3):** that helper
  has ONE static message buffer (`g_mbox`, `am_fb_rpi4.c:78`) and
  `am_fb_rpi4_init` reads the granted base/pitch/geometry OUT of it
  after the allocate; the mask query therefore runs only after those
  words have been latched into `am_fb_rpi4_t` — never between the
  allocate and its readback.
- **Choice:** the lowest set bit in `mask & 0x7F` (channels 0-6). None
  → `channel = -1`, return −1 (the sink falls back — §2.4).
- **Enable/reset:** `ENABLE = ENABLE | (1 << channel)` — **read-modify-
  write, load-bearing**: bits 31:28 PAGELITE and 27:24 PAGE (the 1 GB
  window of "the 30-bit DMA engines (DMA0-6)", reset 0 — F-DM15) and the
  other channels' enables live in this register, and "Disabling whilst
  the DMA is operating will be fatal"; then `CS = RESET`; a short bounded
  spin until `CS.ACTIVE == 0`; then **clear the DEBUG error flags once**
  (write 1s to READ_ERROR / FIFO_ERROR / READ_LAST_NOT_SET_ERROR — W1C —
  so a previous user's latched error does not print as ours).
- **Below-1 GB check (F-DM15):** `am_dma_rpi4_init` is given the two
  ranges (staging block; `fb->base .. + height × pitch`) and returns −1
  (fallback) if either end exceeds `0x40000000`; both bus addresses are
  recorded for the diagnostic line.
- **Arm:** `dc cvac` the CB's one 64-byte line, `dsb sy` (**the arm
  owns the CB clean** — `fb_on_line` does not clean it a second time,
  m-3), `CONBLK_AD = ARM_TO_VC_BUS(cb)`, `CS = ACTIVE | END | INT` (END
  and INT are W1C; a plain write is correct — every other RW field of CS
  is wanted at its reset 0, PRIORITY/PANIC_PRIORITY included, recorded in
  ADR-0048 D1). The DMA IRQ stays masked at the interrupt controller
  (reset state; this release wires no IRQ).
- **Stop (the timeout path):** `CS = RESET`, re-poll `ACTIVE` briefly;
  called before `dma_path` is cleared so the engine and the ARM are
  never both live on the framebuffer (ADR-0048 D3). Peripheral writes through
  `volatile uint32_t *`; a `dsb sy` before the first peripheral access
  after RAM writes (datasheet §1.3).
- **Busy:** `(CS & ACTIVE) != 0`.
- **Wait idle (the arm's invariant — ADR-0048 D1 step 3):** spin while
  busy, counting `stalls` on the first busy read; the spin is **bounded**
  by an iteration cap (Gate 3 sizes it from the generic timer to several
  lines' worth — ~1 ms — and records the number); on expiry `timeouts++`
  and return −1. On every poll sample `CS.ERROR` → `errors++`. After the
  last `CS` read, `dsb sy` (datasheet §1.3's read barrier) before the
  caller's next RAM stores.

## 2. `src/hal/rpi4/am_fb_rpi4.c/.h` — the sink

### 2.1 State added to `am_fb_rpi4_t`

`am_dma_rpi4_t dma;` `int dma_path;` (1 = the DMA path is live, 0 =
direct-draw fallback); `uint32_t lines_dma;` (lines armed — diagnostic).
Static, file-scope, **64-byte aligned**, in .bss: `uint32_t
g_stage[2][AM_FB_RPI4_REQ_WIDTH]` and `am_dma_cb_t g_cb[2]` (3,648 =
57 × 64, so no staging line or CB shares a cache line with its
neighbour); `unsigned g_next` (0/1).

### 2.2 Init (after the existing allocate/geometry code)

1. `am_dma_rpi4_init(&fb->dma, staging range, framebuffer range)` —
   after the allocate's readback (the `g_mbox` constraint above);
   `fb->dma_path = (channel >= 0)` (−1 also when a range is above 1 GB).
   **`am_fb_rpi4_init` runs twice in the shipped image** (`main.c`: the
   bands stage and the R-PO stage), so this init is idempotent by
   construction: the mask query, the `ENABLE` read-modify-write,
   `CS.RESET`, the DEBUG clear and the CB prefill all repeat harmlessly,
   and the second `CS.RESET` aborts any transfer still in flight from the
   previous stage — intended.
2. If `dma_path`: clean-and-invalidate the whole framebuffer once
   (`dc civac` per 64-byte line over `height × pitch`, `dsb sy`) — the
   ARM will never write it again (D3); prefill both CBs' constant words
   (`ti = SRC_INC | DEST_INC | SRC_WIDTH | DEST_WIDTH`, `stride = 0`,
   `nextconbk = 0`, `source_ad = ARM_TO_VC_BUS(g_stage[i])`,
   reserved 0).
3. Print (from `main.c`): mask, channel (or "none — direct draw").

### 2.3 `fb_on_line` (the DMA path)

```
if (fb == NULL || !fb->ready || line == NULL || line->vpos >= fb->height) return;
if (!fb->dma_path) { direct draw as today; return; }
n = min(line->units, fb->width, AM_FB_RPI4_REQ_WIDTH);   /* the staging buffers' own size bounds n (C-8) */
if (n == 0) return;                                        /* never delivered by the bus; guarded anyway (F-DM7) */
i = g_next; g_next ^= 1;                                   /* the buffer NOT used by the previous line */
for (x = 0; x < n; x++) g_stage[i][x] = expand_12_to_xrgb8888(line->colour[x]);   /* plain stores, L1-resident;
                                                              this conversion OVERLAPS the previous line's copy */
clean g_stage[i][0 .. n*4) with dc cvac per 64 B
dsb sy
g_cb[i].dest_ad  = ARM_TO_VC_BUS((uint8_t *)fb->base + vpos * fb->pitch);
g_cb[i].txfr_len = n * 4;                  /* the arm cleans the CB (m-3) */
/* THE ARM'S INVARIANT: the channel idle before every CONBLK_AD write - this waits for the
   PREVIOUS LINE's transfer (CS.ACTIVE is the channel's, not a buffer's) */
if (am_dma_rpi4_wait_idle(&fb->dma) != 0) {
    am_dma_rpi4_stop(&fb->dma);            /* CS = RESET first: never two masters on the framebuffer (D3) */
    fb->dma_path = 0; return;              /* this line dropped; direct draw from now on; printed */
}
am_dma_rpi4_arm(&fb->dma, &g_cb[i]);       /* CONBLK_AD = bus(cb); CS = ACTIVE | END | INT */
fb->lines_dma++;
```

*Why the wait is after the conversion and immediately before the arm:*
`CS.ACTIVE` is cleared when the channel's current transfer ends; the
wait here is for line N−1's copy, and it is placed after line N's
conversion and clean so that the conversion overlaps the copy — the
second staging buffer exists for exactly that overlap. Reuse of a
buffer is safe by construction: the buffer converted now was armed two
lines ago, and that transfer completed before line N−1's arm (this same
wait). Writing `CONBLK_AD` while `ACTIVE` is set is never done: the
datasheet's start protocol is "CONBLK_AD … and then … ACTIVE", and the
only licence it gives to alter a live descriptor is "when the DMA is
paused".

### 2.4 Fallback

If `!fb->dma_path` — no usable full channel, a range above 1 GB, or a
wait timeout during the run — `fb_on_line` is the R0436 direct draw
exactly as it stands (the volatile per-pixel loop), and
`am_fb_rpi4_flush` keeps its meaning (its header comment says both).
On the DMA path `am_fb_rpi4_flush` returns immediately (the ARM owns no
framebuffer lines). A timeout switch mid-run is printed by the stage
(the `timeouts` counter) so the capture cannot misattribute the path.

### 2.5 `on_frame`

Unchanged: a no-op (ADR-0044 D3).

## 3. `src/hal/rpi4/main.c`

- **The R0436 bands stage:** unchanged in what it draws; before the
  field `am_dma_rpi4_reset_counters`; after it prints `[R0440] dma:
  mask=0x… channel=n bus_stage=0x… bus_fb=0x… below1G=yes debug=0x…
  cs_err=0x… stalls=N timeouts=N errors=N lines=N path=dma` (or
  `channel=none, direct draw` / `path=fallback`), then the same
  eight-band expectation text. The `am_fb_rpi4_flush` call stays (a
  no-op on the DMA path, the fallback's flush otherwise).
- **The R-PO stage, reduced to the target configuration with the
  interleaved controls kept:** `none`, `+fb` (the sink as shipped — the
  DMA path), `none`, `+fb+audio`, `none`; the `nullfill_*` and
  `efficient_on_line` variants and their runs are removed; the printed
  text becomes ADR-0048 D5's validity criterion (controls flat within ±1,
  none below 124), the release's own acceptance (`+fb` ≥ 118 at
  identical workload, else not shipped — the not-shipped mechanism is
  `dma_path` forced to 0 on the release branch, driver kept) and the
  rule's three cases. The `print_health` calls and the
  `[run]` lines stay. The counters are reset before and printed after
  each configuration.
- `#ifndef AM_ENGINE_PROFILE` guards stay as they are (the research
  image still skips the stage).

## 4. Host-side proof (Gate 3/4)

- The model side is untouched: `verify` must be byte-for-byte green
  with no golden or suite change; `tests/machine/test_display_sink.c`
  (the host mock of the sink boundary) unchanged and green.
- `tools/check_rpi4_driver_syntax.sh` compiles the new file
  freestanding (add it where the script lists the HAL files).
- Both cross builds green; `sizeof(am_machine_t)` unchanged (asserted).
- A **host unit test of the CB arithmetic** is not owed: the CB is
  four constants and two per-line words (`dest_ad`, `txfr_len`) whose
  derivation is one line each; the board is the proof (D4). Stated,
  not skipped silently.

## 5. Target session (Francesco's, one boot, ~6 min + the bands)

Copy `build-rpi4/kernel8.img` (the SHIPPED image, not the PMU one);
`config.txt` unchanged. Capture: the `[R0440] dma:` line, the eight
bands on the monitor (a photo, compared with R0436's), and the R-PO
block. ADR-0048 D5's rule reads `+fb+audio` against `none`.
