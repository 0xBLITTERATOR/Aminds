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

typedef struct am_dma_cb {            /* Table 34 (F-DM3): 8 words, 32-byte aligned */
    uint32_t ti, source_ad, dest_ad, txfr_len, stride, nextconbk, reserved0, reserved1;
} __attribute__((aligned(32))) am_dma_cb_t;

typedef struct am_dma_rpi4 {
    uint32_t mask;      /* the firmware's usable-channel mask (tag 0x60001), as returned */
    int      channel;   /* the chosen channel 0..6, or -1 = none usable -> fallback      */
    uint32_t debug0;    /* DEBUG readback after the first transfer (diagnostic)          */
    uint32_t cs_err;    /* CS with ERROR after the first transfer, if any (diagnostic)   */
    uint32_t stalls;    /* polls that found ACTIVE still set before a buffer reuse       */
} am_dma_rpi4_t;

int  am_dma_rpi4_init(am_dma_rpi4_t *d);            /* mask query, choose, ENABLE bit, CS.RESET; 0 = ok, -1 = no channel */
void am_dma_rpi4_arm(const am_dma_rpi4_t *d, const am_dma_cb_t *cb);   /* clean cb; dsb; CONBLK_AD = bus(cb); CS = ACTIVE */
int  am_dma_rpi4_busy(const am_dma_rpi4_t *d);      /* CS.ACTIVE != 0 */
```

- **Mask query:** one property message, tag `0x00060001`, request
  length 0, response u32 (F-DM10), through the mailbox helper
  `am_fb_rpi4.c` already has (exposed to the driver, or the query placed
  in `am_fb_rpi4.c` and its result handed over — Gate 3's choice,
  recorded).
- **Choice:** the lowest set bit in `mask & 0x7F` (channels 0-6). None
  → `channel = -1`, return −1 (the sink falls back — §2.4).
- **Enable/reset:** `ENABLE |= 1 << channel`; `CS = RESET`; a short
  spin until `CS.ACTIVE == 0` (bounded; the count printed if non-zero).
- **Arm:** `dc cvac` the 32-byte CB, `dsb sy`, `CONBLK_AD =
  ARM_TO_VC_BUS(cb)`, `CS = ACTIVE` (the END/INT bits are W1C — writing
  `ACTIVE | END` clears a stale END; do so). Peripheral writes through
  `volatile uint32_t *`; a `dsb sy` before the first peripheral access
  after RAM writes (datasheet §1.3).
- **Busy:** `(CS & ACTIVE) != 0`.

## 2. `src/hal/rpi4/am_fb_rpi4.c/.h` — the sink

### 2.1 State added to `am_fb_rpi4_t`

`am_dma_rpi4_t dma;` `int dma_path;` (1 = the DMA path is live, 0 =
direct-draw fallback); `uint32_t lines_dma;` (lines armed — diagnostic).
Static, file-scope, 32-byte aligned, in .bss: `uint32_t
g_stage[2][AM_FB_RPI4_REQ_WIDTH]` and `am_dma_cb_t g_cb[2]`; `unsigned
g_next` (0/1).

### 2.2 Init (after the existing allocate/geometry code)

1. `am_dma_rpi4_init(&fb->dma)`; `fb->dma_path = (channel >= 0)`.
2. If `dma_path`: clean-and-invalidate the whole framebuffer once
   (`dc civac` per 64-byte line over `height × pitch`, `dsb sy`) — the
   ARM will never write it again (D3); prefill both CBs' constant words
   (`ti = SRC_INC | DEST_INC | SRC_WIDTH | DEST_WIDTH`, `stride = 0`,
   `nextconbk = 0`, `source_ad = ARM_TO_VC_BUS(g_stage[i])`,
   reserved 0).
3. Print (from `main.c`): mask, channel (or "none — direct draw").

### 2.3 `fb_on_line` (the DMA path)

```
if (!fb->ready || line == NULL || line->vpos >= fb->height) return;
n = min(line->units, fb->width);
i = g_next; g_next ^= 1;
/* the buffer armed two lines ago must be done */
while (am_dma_rpi4_busy(&fb->dma)) { fb->dma.stalls++; }   /* bounded: a line never takes > 1 field; count it */
for (x = 0; x < n; x++) g_stage[i][x] = expand_12_to_xrgb8888(line->colour[x]);   /* plain stores, L1-resident */
clean g_stage[i][0 .. n*4) with dc cvac per 64 B; dsb sy
g_cb[i].dest_ad  = ARM_TO_VC_BUS((uint8_t *)fb->base + vpos * fb->pitch);
g_cb[i].txfr_len = n * 4;
am_dma_rpi4_arm(&fb->dma, &g_cb[i]);       /* cleans the CB, dsb, CONBLK_AD, CS = ACTIVE|END */
fb->lines_dma++;
```

*Why the poll is before the conversion and not after the arm:* the
buffer about to be filled is the one the channel may still be reading
(ping-pong); waiting there is the only wait the shape needs, and it is
expected to find the channel idle (F-DM12) — the stall counter is the
measurement.

### 2.4 Fallback

If `!fb->dma_path`, `fb_on_line` is the R0436 direct draw exactly as it
stands (the volatile per-pixel loop), and `am_fb_rpi4_flush` keeps its
meaning. On the DMA path `am_fb_rpi4_flush` returns immediately (the
ARM owns no framebuffer lines).

### 2.5 `on_frame`

Unchanged: a no-op (ADR-0044 D3).

## 3. `src/hal/rpi4/main.c`

- **The R0436 bands stage:** unchanged in what it draws; after the field
  it prints `[R0440] dma: mask=0x… channel=n debug=0x… cs_err=0x…
  stalls=N lines=N` (or `channel=none, direct draw`), then the same
  eight-band expectation text. The `am_fb_rpi4_flush` call stays (a
  no-op on the DMA path, the fallback's flush otherwise).
- **The R-PO stage, reduced to the target configuration:** `none`,
  `+fb` (the sink as shipped — the DMA path), `+fb+audio`, `none`; the
  `nullfill_*` and `efficient_on_line` variants and their runs are
  removed; the printed rule line becomes ADR-0048 D5's three cases. The
  `print_health` calls and the `[run]` lines stay. The stall counter is
  printed after `+fb+audio`.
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
