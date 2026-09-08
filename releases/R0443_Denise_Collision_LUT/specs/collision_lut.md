# R0443 — Implementation specification: the Denise collision LUT

**Authority (§11.1):** ADR-0051 (RATIFIED 2026-09-08) > this spec > the tests >
the code. Amends the IMPLEMENTATION of ADR-0039 only; CLXDAT bit-identical.

## 1. `include/aminds/am_chipset.h` — the per-machine tables

Add to `am_chipset_t`, **immediately after `den_hist`** (so the prefix
determinism `memcmp` up to `offsetof(…, den_hist)` is preserved, and the fields
join `clxcon`/`clxdat` in the post-`den_hist` region — obligation 9(i)):

```c
uint8_t clx_cpf_lut[64];    /* code -> (cpf1<<1)|cpf2, 2 bits; f(clxcon) */
uint8_t clx_sp_lut[256];    /* present -> sp0|sp1<<1|sp2<<2|sp3<<3, 4 bits; f(clxcon) */
```

Both are a pure function of `clxcon` (rebuilt eagerly on every change), so they
are byte-identical across two same-script machines (obligation 9(iii)).

## 2. `src/machine/am_chipset.c` — tables, rebuild, and the new `den_collide`

### 2.1 The constant combination table (file-static, built once)

```c
static uint16_t g_clx_hits_lut[64];   /* (cpf<<4)|sp -> CLXDAT bits; clxcon-independent */
static int g_clx_hits_ready = 0;
```

`g_clx_hits_lut[i]` for `i = (cpf<<4)|sp`, `cpf` in 0..3 (bit1=cpf1, bit0=cpf2),
`sp` in 0..15 (bit k = sp[k]), reproduces ADR-0039 step 4 EXACTLY:

```
cpf1 = (cpf>>1)&1; cpf2 = cpf&1; sp0..3 = (sp>>k)&1
hits = 0
if (cpf1 && cpf2) hits |= AM_CHIPSET_CLXDAT_PF1_PF2
for k in 0..3: if (sp[k]) { if (cpf1) hits |= PF1_SP01<<k; if (cpf2) hits |= PF2_SP01<<k; }
if (sp0&&sp1) hits |= SP01_SP23; if (sp0&&sp2) hits |= SP01_SP45; if (sp0&&sp3) hits |= SP01_SP67
if (sp1&&sp2) hits |= SP23_SP45; if (sp1&&sp3) hits |= SP23_SP67; if (sp2&&sp3) hits |= SP45_SP67
```

Built once (guard `g_clx_hits_ready`); file-static const-after-init, not in
`am_chipset_t` (constant, shared, deterministic).

### 2.2 The eager rebuild helper (from `clxcon`)

```c
static void den_collide_rebuild(am_chipset_t *chipset)  /* call after clxcon changes */
{
    uint16_t clxcon = chipset->clxcon;
    uint16_t mvbp = clxcon & AM_CHIPSET_CLXCON_MVBP_MASK;
    unsigned code, present, i, k;
    if (!g_clx_hits_ready) { /* build g_clx_hits_lut per 2.1 */; g_clx_hits_ready = 1; }
    for (code = 0u; code < 64u; code++) {
        int cpf1 = 1, cpf2 = 1;
        for (i = 1u; i <= 6u; i++) {
            unsigned bit = i - 1u;
            if ((clxcon & (uint16_t)(1u << (AM_CHIPSET_CLXCON_ENBP_SHIFT + bit))) == 0u) continue;
            if (((code >> bit) & 1u) != ((unsigned)(mvbp >> bit) & 1u)) { if (i & 1u) cpf1 = 0; else cpf2 = 0; }
        }
        chipset->clx_cpf_lut[code] = (uint8_t)((cpf1 << 1) | cpf2);
    }
    for (present = 0u; present < 256u; present++) {
        unsigned sp = 0u;
        for (k = 0u; k < 4u; k++) {
            unsigned even = (present >> (2u*k)) & 1u;
            unsigned odd  = (present >> (2u*k + 1u)) & 1u;
            unsigned ensp = (unsigned)(clxcon >> (AM_CHIPSET_CLXCON_ENSP_SHIFT + k)) & 1u;
            if (even || (odd && ensp)) sp |= (1u << k);
        }
        chipset->clx_sp_lut[present] = (uint8_t)sp;
    }
}
```

These two loops are **the same plane/sprite arithmetic the old `den_collide`
ran per pixel** (ADR-0039 steps 2 and 3), lifted to a per-`clxcon` build.

### 2.3 The new `den_collide`

```c
static void den_collide(am_chipset_t *chipset, uint8_t code, uint8_t present, int in_window)
{
    if (!in_window) return;   /* C-CX1 unchanged */
    chipset->clxdat = (uint16_t)(chipset->clxdat |
        g_clx_hits_lut[((unsigned)chipset->clx_cpf_lut[code & 0x3Fu] << 4) |
                       chipset->clx_sp_lut[present]]);
}
```

The `code & 0x3F` is defensive (code is already `b & 0x3F` at
`am_chipset.c:6775`). The window guard and the `|=` accumulation are unchanged.

### 2.4 Wire BOTH `clxcon` writers to rebuild

- **Register write** (`am_chipset.c:1508`, `chipset->clxcon = value;` — CPU and
  Copper): call `den_collide_rebuild(chipset)` immediately after.
- **Reset** (`am_chipset.c:876`, `chipset->clxcon = 0u;`): call
  `den_collide_rebuild(chipset)` immediately after (C1 — so an unprogrammed
  machine's tables give `PF1_PF2` and CLXDAT reads $0001).

No-Magic invariant (comment): `clxcon` is written ONLY at these two sites, both
of which rebuild; a future writer must call `den_collide_rebuild`.

### 2.5 The preserved oracle (test only, compiled out of the shipped image)

Keep the pre-change monolithic computation as `den_collide_reference(...)`
under `#ifdef AM_COLLISION_LUT_SELFTEST` (so `-Werror`/`-Wunused-function`
stays clean in the shipped build; the host test defines the macro).

## 3. Host test — `tests/host/test_collision_lut.c` (wired into `verify`)

`#define AM_COLLISION_LUT_SELFTEST` then `#include "am_chipset.c"`. Two parts:
- **(i) exhaustive contents:** for a sweep of `clxcon` (the full 2^16 as its own
  run; a bounded representative set — all ENSP/ENBP patterns × a MVBP/code/present
  sample — inside `verify` if the full 1,073,741,824-case sweep is too slow per
  `verify`) × `code` 0..63 × `present` 0..255: set `chipset.clxcon`, rebuild,
  assert `g_clx_hits_lut[...] (LUT path) == den_collide_reference(...) hits`.
- **(ii) state machine:** after reset, the first in-window `den_collide` leaves
  CLXDAT with `PF1_PF2` set (→ a read returns $0001, obligation 9(ii)); and a
  `clxcon` write immediately followed by an in-window period uses the rebuilt
  table.

Wire as its own `add_executable` + `add_test` + a line in the `verify` custom
target (the R0442 `test_colour_lut` precedent), verified clean under
`-Wall -Wextra -Werror`.

## 4. Verification (Gate 3/4)

`verify` green; `test_collision_lut` PASS; `test_denise_collisions` and all
Denise/timing suites unchanged and green; **the frozen goldens
(`busy68k.golden`, `rulez68k.golden`) bit-identical** (CLXDAT is in the
published contract); `sizeof(am_machine_t)` updated at EVERY site
(`main.c:134`, `mmu.h`, `am_chipset.h:2589`) read off the failing build; both
cross builds green; the shipped kernel is NOT byte-identical (record new
size/sha); `check_no_dynamic_allocation.sh` PASS; **host gprof shows
`den_collide` self-time collapse** from ~50% (record the before/after busy-guest
ratio, MEASURED ON QEMU/M1). Diff touches only `src/machine/am_chipset.c`,
`include/aminds/am_chipset.h`, the `sizeof` sites, `CMakeLists.txt`, the release
folder.

## 5. Out of bounds

The collision semantics; the other Denise functions; the CPU/bus/display; the
DENCOL PMU slot (used, not changed).
