# R0536 — Barrier Instrument: specification (Gate 1), revision 1

**Model in force: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`; Gate Model Policy rule 13: "Gates 0, 1, and 5 stay on Sonnet even in an escalated release"). Gate 0 ran on Opus (recorded deviation); Gates 2-4 are Opus. Settings read, not assumed (see `docs/adr_0075.md`, top). No fallback was observed.

**Status.** The implementable specification of release R0536, written at Gate 1 of *SMP Substrate*'s fourth release on `main` at `51f6b665`, **to be read with `docs/adr_0075.md`** (PROPOSED, not ratified: Gate 3 starts only after the blind Gate 2 and Francesco's ratification; where this text and the ratified ADR disagree, the ADR wins, Manifest §11.1). The Release Document outranks this text (§11.1) and carries Francesco's answers of 2026-10-10 to Gate 0's Q1-Q6. **No `src/`, `tests/`, `tools/`, CMake or ADR file was edited by Gate 1.** The listings below are normative; what Gate 1 built in a scratch tree to check them is `docs/prototype/gate1_scratch.patch` (non-normative evidence, SPEC §4.4).

Citations: **ADR §n / Dn** = `docs/adr_0075.md`; **G0 §n** = `docs/gate0_research.md`; **R0535 SPEC** = `releases/R0535_Secondary_Release/specs/secondary_release.md`. Grades as in the ADR: **[read]**, **[inferred]**, **[hypothesis]**, **[prototype]**.

## Contents

0. Where this specification differs from Gate 0's design, and why
1. What is being built, and the invariants it must keep
2. The code change (files; the three new files as listings; the edits to six existing files as hunks; CMake; the other edits)
3. The output (grammar; a shape example; the boot)
4. When something goes wrong; what Gate 1 built and measured
5. Host-side validation (OFF identity; the structural check B1-B17; the unit and live tests; mutants)
6. The board sitting (images, steps, the pass rule P1-P6, predictions, what each outcome means)
7. How R0537 reuses the option; acceptance (A1-A8)
8. R0535's review findings, and where this draft closes each
9. Out of scope

---

## 0. Where this specification differs from Gate 0's design, and why

Gate 0 (`docs/gate0_research.md` §3-§4) is a research record and its §4 a proposal; Gate 1 built the proposal in a scratch tree, and the prototype changed eleven things. **Every one is a departure Gate 2 should read.**

| # | Gate 0 said | This specification | Why |
|---|---|---|---|
| 0.1 | one control line per worker holding the sequence and the payload (§3.4, §4.3) | **per-worker control cell of two lines: line 0 the sequence alone, line 1 the payload** (ADR D2.3) | a payload store to the monitored line wakes the worker before the publish and costs core 0 a second ownership transfer; found by analysis, the layout is what the prototype's host run uses [prototype] |
| 0.2 | the acknowledgement is "its last completed sequence, a counter stamp" (§3.4) | **one packed 64-bit word** (sequence, `x_d`, `w_t`, lines, miss), stored last by `STLR`; payload only for Part A's check word (ADR D2.2) | the pipelined wait lets a worker start round p+1 while core 0 reads round p's payload; a multi-word acknowledgement would be read torn |
| 0.3 | field schedule `OFF/ON-1/OFF/ON-3` keyed to the field count (§4.3) | **period-8 table `AB13BA31`**, every class at both parities (ADR D7.3, Context 11) | mod 4 ties ON/OFF to the interlace parity; the A/A control could not see it |
| 0.4 | Part A "on core 0 after the `[SMP]` lines and before the Kickstart stage" (§4.1) | **inside `guest_run_kickstart`, right after `am_pmu_rpi4_begin()` and before `am_machine_init`** (ADR D6.1) | the cycle counter is begun there (`guest.c:845`); before the stage it is not running |
| 0.5 | the hook hands the worker "an address and a length" of the closed record (§4.3) | **the ring's geometry is registered once by `main.c`**; the worker finds the slot by serial and derives the used lengths from the record itself (ADR D12.2) | the hook may not read `m->` or pass `m` (R18, ADR-0072 D9); compiler-derived offsets cannot be second copies |
| 0.6 | the record streamed whole or by used length (§2.3, §4.3) | **header and entries, words, and a tail read at capacity** (ADR D12.4, A-Q2) | `pa_n` is Paula's word, forbidden outside her unit by R15 (f); the first prototype failed that check |
| 0.7 | a timeout "e.g. 100,000 cycles" (§4.3) | **ticks**: `CNTFRQ/10000` (100 µs) in the shadow, `CNTFRQ/500` (2 ms) in Part A; a timeout marks the worker dead | ticks are cheap to read in the poll; a lost wake-up is then reported once, not repeated |
| 0.8 | the field's machine cycles are its `PMCCNTR` delta minus the time spent inside `on_field` (§4.3) | **consecutive bracketed cycle reads at FIELD boundaries; a status print voids 8 fields** (ADR D7.4) | no bracket inside the callbacks is needed when every class carries them alike; the print and its UART drain are the one asymmetry |
| 0.9 | OFF builds "byte-identical to the base by hash (plain and Kickstart bench)" (§5) | **four configurations: plain, Kickstart bench, K-SMP, K-SMP-FAULT** | R0536's edits sit in R0535's files; R0535's own images must not move [prototype: they do not] |
| 0.10 | a rule on "the hook's single site in `guest.c` and its callee set" (§6.1) | **the hook's argument text is the rule** (rule B9): `watch.serial, (b & AM_LINE_WATCH_FIELD) != 0u` | the callee is one function of the new unit; what could leak a machine object is its arguments |
| 0.11 | R0535's rules R7, R14, R16 "amended where the assertion lives" (§6.1) | **none is amended**: the new code is in new files, behind `#ifdef AMINDS_SMP_BARRIER` in the old ones, and in separate (not nested) `main.c` blocks; **R0535's 30 rules pass on K-SMP and on K-BAR objects unedited** [prototype] | a nested block failed R7 in the first prototype; separating it removed the need |

## 1. What is being built, and the invariants it must keep

When `AMINDS_SMP_BARRIER` is ON (default OFF; needs `AMINDS_SMP` and the Kickstart ROM), the Kickstart bench image gains (A) a boot micro-benchmark of the cross-core barrier primitive, (B) a shadow barrier at every line boundary of the running machine, and (C) the worker loop the secondaries run instead of R0535's idle loop. **Nothing the machine computes changes.**

**Invariants** (each is checked, §5):

- **J1 — nothing shipped changes.** OFF: `kernel8.img` and `.elf` of plain, Kickstart bench, K-SMP and K-SMP-FAULT are byte-identical to the base's (§5.1); every difference from the base is inside an `#ifdef AMINDS_SMP_BARRIER` block (B11).
- **J2 — release first.** Core 0 publishes only to workers `smp_rpi4_usable_mask()` names (arrived, no latched fault, canary intact), and only after `smp_rpi4_release_all` returned.
- **J3 — one writer, one reader per line.** Control and data cells: core 0 → worker. Acknowledgement cells: worker → core 0. The ring descriptor: core 0, before the first `STREAM`. Nothing else is shared.
- **J4 — the sequence is the last store.** Core 0's payload stores precede its `STLR`; the worker's acknowledgement payload precedes its one `STLR` (or `DMB ISH` + `STR`) of the packed word.
- **J5 — core 0 never waits unboundedly**: 100 µs per worker in the shadow, 2 ms in Part A; a worker that timed out is dead for the rest of the run and is never waited for again.
- **J6 — the worker** calls nothing, prints nothing, executes no `sev`, touches no PMU register, uses no exclusive pair but its one `LDAXR`, stores only to its own acknowledgement cell and its own late record line, and **reads the machine's records read-only**.
- **J7 — the hook** has one site, names no machine object, calls no model entry, runs on core 0 only.
- **J8 — no machine header** in the new files, **no Paula word** named anywhere new, and no copy of a machine layout constant (ADR D12.2).
- **J9 — nothing the machine computes changes** (structural, Q3 (a), §5.5).
- **J10 — the instrument's output is complete or says why not**: every variant prints a line or a `void` line with its reason; every count (`to`, `ms`, `dead`, `chk`) is printed.

---


## 2. The code change

### 2.1 Files

**New** (all in `src/hal/rpi4/` except the checks):

| file | role | size [prototype] |
|---|---|---|
| `smp_bar.h` | the barrier's numbers (cell geometry, offsets, commands, disciplines, the ring descriptor) as plain macros an assembler may include; core 0's API under `#ifndef __ASSEMBLER__`; `_Static_assert`s | 106 lines |
| `smp_bar_worker.S` | the worker: `smp_bar_worker`, in section `.text.smp_bar` | 203 lines; **748 bytes** assembled |
| `smp_bar.c` | core 0's side: storage, seams, histograms, Part A, Part B, the status field; compiled `-fno-lto` | 571 lines; `.text` 24,512, `.bss` 14,432 bytes |
| `tests/check_smp_barrier.sh` | the structural check, B1-B17 (§5.2) | Gate 3 |
| `releases/R0536_Barrier_Instrument/tests/host/` | `test_smp_bar.c` (T1-T9), `live_bar.c` (T10), `run_unit_tests.sh`, `gen_golden.py` + goldens, `check_log_grammar.sh`, `offbuild_identity.sh` + `baseline_hashes.txt` + `base_commit.txt`, `mutate_smp_bar.sh`, `untouched_set.sh`, `bar_sitting_rule.py` | Gate 3 |

**Edited**, **every hunk under `#ifdef AMINDS_SMP_BARRIER`** (the CMake hunks under the option) — the unified diffs are §2.5:

| file | edit |
|---|---|
| `src/hal/rpi4/smp_entry.S` | `smp_idle:` branches to `smp_bar_worker` in K-BAR images (4 added lines: `#ifdef … #else … #endif` round R0535's five-instruction body) |
| `src/hal/rpi4/smp_rpi4.c` | `smp_rpi4_usable_mask()` (15 added lines) |
| `src/hal/rpi4/am_pmu_rpi4.c` | `am_pmu_rpi4_cycles_sync()` (12 added lines) |
| `src/hal/rpi4/guest.c` | the include; `smp_bar_part_a(pmu_ok)` after `am_pmu_rpi4_begin()`; `smp_bar_boundary(...)` after `am_pmu_rpi4_poll();` (11 added lines) |
| `src/hal/rpi4/main.c` | (18 added lines) the include; the ring registration after `smp_rpi4_release_all()`; `smp_bar_status_field()` in `ks_on_status` — **three separate blocks, none nested in an `#ifdef AMINDS_SMP` block** (R0535's R7) |
| `src/hal/rpi4/CMakeLists.txt` | the option, three new refusals, ` smp-bar=on`, the sources (§2.6; 35 added lines) |
| `CMakeLists.txt` (root) | `add_test(smp_barrier_check …)`, `add_test(smp_barrier_unit …)` and a pair of echo + run lines in `verify`, in R0535's form (its `:3619-3620`, `:4203-4206`) |
| `tools/check_rpi4_driver_syntax.sh` | three `-fsyntax-only` passes (`main.c`, `guest.c` with `-DAMINDS_KICKSTART=1 -DAMINDS_SMP=1 -DAMINDS_SMP_BARRIER=1`; `smp_bar.c` with `-DAMINDS_SMP=1 -DAMINDS_SMP_BARRIER=1`) |

**Not edited**: `boot.S`, `mmu.c`, `mmu.h`, `link.ld`, `uart0.*`, `config.txt`, `smp_layout.h`, `smp_rpi4.h`, `smp_entry.S` outside the `smp_idle` hunk, `substrate_probe.*`, everything under `src/machine/`, `include/aminds/`, `reference/`, `tests/check_smp_release.sh`, `tests/check_pmu_confinement.sh`, `tests/check_component_observation.sh` (rules B11, B12).

Gate 3 may add comments, labels and blank lines to the listings; it renames nothing a check names and changes no order, base register, offset or value (rules B2-B6, B9, B15). Comments in assembly are C block comments only (`tests/check_pmu_confinement.sh` strips the two C forms and nothing else).

### 2.2 `smp_bar.h` (normative)

```c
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
 * stores to it exactly once per publish, by STLR. The payload is in LINE 1, written before the STLR (ADR-0075 D2, D5). */
#define BAR_C_SEQ       0x00
#define BAR_C_CMD       0x40
#define BAR_C_TPUB      0x48     /* CNTPCT_EL0 stamp taken by core 0 just before the publish */
#define BAR_C_A0        0x50     /* ECHO/PING: unused; STREAM: the expected serial; MODE: the mode */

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
_Static_assert(BAR_C_A0 + 8 <= 128 && BAR_A_CHK + 8 <= 128 && BAR_C_CMD >= 64 && BAR_A_CHK >= 64, "payload in line 1");
_Static_assert(sizeof(smp_bar_cell_t) == BAR_CELL_SIZE, "cell");
_Static_assert(sizeof(smp_bar_ring_t) == BAR_CELL_SIZE, "ring cell");
#define BAR_CHK_R(f, o) _Static_assert(offsetof(smp_bar_ring_t, f) == (o), #f)
BAR_CHK_R(base0, BAR_R_BASE0); BAR_CHK_R(base1, BAR_R_BASE1); BAR_CHK_R(off_serial, BAR_R_OFF_SER); BAR_CHK_R(off_n, BAR_R_OFF_N);
BAR_CHK_R(off_nwords, BAR_R_OFF_NW); BAR_CHK_R(off_e, BAR_R_OFF_E); BAR_CHK_R(esize, BAR_R_ESIZE); BAR_CHK_R(off_words, BAR_R_OFF_W);
BAR_CHK_R(wsize, BAR_R_WSIZE); BAR_CHK_R(cap_e, BAR_R_CAP_E); BAR_CHK_R(cap_w, BAR_R_CAP_W); BAR_CHK_R(off_tail, BAR_R_OFF_TAIL);
BAR_CHK_R(rec_size, BAR_R_REC_SIZE);

extern smp_bar_cell_t g_bar_ctl[SMP_NSEC], g_bar_dat[SMP_NSEC], g_bar_ack[SMP_NSEC];   /* smp_bar.c, aligned(128) */
extern smp_bar_cell_t g_bar_ring;                                                    /* smp_bar.c, aligned(128) */

uint64_t am_pmu_rpi4_cycles_sync(void);               /* am_pmu_rpi4.c, only under AMINDS_SMP_BARRIER: isb; mrs pmccntr_el0; isb */
unsigned smp_rpi4_usable_mask(void);                   /* smp_rpi4.c, only under AMINDS_SMP_BARRIER: bit n-1 = core n arrived, no fault, canary intact */

void smp_bar_register_ring(const smp_bar_ring_t *r);   /* main.c, once, before the Kickstart stage: compiler-derived geometry */
void smp_bar_part_a(int pmu_ok);                       /* guest.c, right after am_pmu_rpi4_begin(): Part A, then Part B's begin line */
void smp_bar_boundary(uint64_t serial, unsigned is_field);   /* guest.c, beside am_pmu_rpi4_poll(): Part B's hook */
void smp_bar_status_field(void);                       /* main.c, ks_on_status, after smp_rpi4_status_field(): " bar: ..." */
#endif

#endif
```

The relations a reader should check by eye, and the compiler checks: the cell is 128 bytes (`BAR_CELL_SHIFT` 7); a control cell's payload offsets (`0x40`…) lie in line 1; an acknowledgement word's fields are 12, 12 and 7 bits wide, the miss flag is bit 63; the ring descriptor is 16 words; the descriptor's last member is `rec_size`.

### 2.3 `smp_bar_worker.S` (normative listing)

```asm
/*
 * smp_bar_worker.S -- R0536 (ADR-0075 D2, D4, D8). Only with AMINDS_SMP_BARRIER=ON. The barrier worker: what a released
 * secondary does instead of R0535's idle loop. Assembly only, no call, no stack, no print, no sev, no store outside its own
 * cells (invariants I6, J2-J4 of specs/barrier_instrument.md).
 *
 * Entered by `b smp_bar_worker` from smp_idle (smp_entry.S) with x20 = this core's record, x22 = core - 1, x26 = the late area.
 *   x9  control cell (core 0 writes, this core reads)      x10 acknowledgement cell (this core writes)
 *   x11 data cell (core 0 writes, this core reads)         x12 t_seen        x13 ring descriptor      x14 the closed record
 *   x17 check word  x19 lines read  x23 miss flag  x24 command  x27 last sequence handled  x28 waiting discipline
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
    ldr     x24, [x9, #BAR_C_CMD]
    mov     x17, #0
    mov     x19, #0
    mov     x23, #0
    cmp     x24, #BAR_CMD_ECHO
    b.eq    bw_echo
    cmp     x24, #BAR_CMD_STREAM
    b.eq    bw_stream
    cmp     x24, #BAR_CMD_MODE
    b.ne    bw_ack                           /* PING, NOP, anything else: acknowledge only */
    ldr     x28, [x9, #BAR_C_A0]             /* MODE: the discipline for the NEXT wait */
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
    ldr     x2, [x9, #BAR_C_A0]              /* the expected serial */
    ldr     x14, [x13, #BAR_R_BASE0]
    ldr     x15, [x13, #BAR_R_BASE1]
    ldr     x16, [x13, #BAR_R_OFF_SER]
    ldr     x3, [x14, x16]
    cmp     x3, x2
    csel    x14, x14, x15, eq                /* slot 0 if it holds the serial, else slot 1 */
    ldr     x3, [x14, x16]
    cmp     x3, x2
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
    ldr     x3, [x9, #BAR_C_TPUB]
    subs    x4, x12, x3                      /* x_d = t_seen - t_pub, ticks; negative -> 0; saturate at 4095 */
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
```

**Reading it.** `bw_loop` dispatches on the discipline in `x28`. The three waiting forms are the disciplines of ADR D4: `bw_wait_mon` (`LDAXR`, compare, `WFE`: the base loop, ADR O6), `bw_wait_spin` (`LDAR`), `bw_wait_dmb` (plain `LDR`, then `DMB ISH`), `bw_wait_sev` (`LDAR`, `WFE`). Each branches to `bw_got` with the new sequence in `x1`; only the two forms that sleep count a wake (`BW_WAKE`: R0535's own late-line counter, `SMP_L_WAKES`). `bw_got` takes the stamp after an `ISB` (D12-1), reads the command, and dispatches: `ECHO` sums the data cell's eight words; `STREAM` finds the slot whose `serial` equals the expected one (slot 0, else slot 1, else a miss) and reads three segments — header and used entries `[rec, rec + off_e + esize·n)`, used words `[rec + off_words, + wsize·n_words)` and the tail `[rec + off_tail, rec + rec_size)` — 64 bytes per iteration, clamping each count to its capacity (the record may be rewritten under it); `MODE` loads the new discipline for the next wait; `PING` and anything else fall to the acknowledgement. `bw_ack` computes `x_d` and `w_t` (saturating, negative → 0), stores the check word in line 1 and then the packed word in line 0 — **by `STLR`**, or by `DMB ISH` + `STR` in the `dmb` discipline.

**Assembled facts** [prototype: `aarch64-none-elf-gcc 15.2.1`, `-mcpu=cortex-a72 -mgeneral-regs-only -x assembler-with-cpp -I src/hal/rpi4`, object `.text.smp_bar` 748 bytes, `.balign 4`]: five stores in all, bases `x26` (two wake counters) and `x10` (the check word, the `STLR`, the `DMB`-path `STR`); one `ldaxr`; two `ldar`; two `wfe`; two `dmb ish`; one `stlr`; two `mrs` (both `cntpct_el0`); no `bl`, `blr`, `ret`, `sev`, `stxr`, `msr`.

**The one difference from K11.3.4** (supplementary, ADR O6): the idiom there is `SEVL; WFE; LDAXR; CBNZ`, which sleeps first and tests after; `bw_wait_mon` tests first (`LDAXR; CMP; B.NE`) and sleeps after, because the first test usually succeeds when a publish is already there. The two are equivalent for wake-ups: after the `LDAXR` has marked the line, a clearing store sets the Event Register ("an event is generated", B2.12.6) and the next `WFE` "completes immediately" (D1.7.1.1), so no wake-up can be lost between the test and the sleep.

### 2.4 `smp_bar.c` (normative listing)

```c
/*
 * smp_bar.c -- R0536 (ADR-0075; specs/barrier_instrument.md 2.4). Core 0's side of the cross-core barrier and its in-image
 * instrument. Only with AMINDS_SMP_BARRIER (src/hal/rpi4/CMakeLists.txt adds it, compiled -fno-lto, as smp_rpi4.c is, so that
 * tests/check_smp_barrier.sh reads real machine code in its object). Core 0 alone runs this file; the workers run smp_bar_worker.S.
 *
 *   smp_bar_register_ring()   main.c, once: the closed-record ring's geometry, derived by the compiler from the machine's headers;
 *   smp_bar_part_a()          guest.c, after am_pmu_rpi4_begin(): the boot micro-benchmark (ADR-0075 D6), then Part B's begin line;
 *   smp_bar_boundary()        guest.c, beside am_pmu_rpi4_poll(), at every line boundary: the shadow barrier (D7);
 *   smp_bar_status_field()    main.c, ks_on_status, after smp_rpi4_status_field(): " bar: ..." (D10) and the window's reset.
 *
 * THE PRIMITIVE (D2): a star with one control cell and one acknowledgement cell per worker, each cell the sole property of one
 * writer. Core 0 stores the payload, then publishes the sequence by Store-Release (STLR); a worker acquires it (LDAXR + WFE, or
 * LDAR) and acknowledges by Store-Release of one word that holds its sequence. No read-modify-write, no STXR, no cache maintenance
 * (D5), no sev outside bar_sev_publish (Part A's comparison variant, D4).
 *
 * Grades and reasons are ADR-0075's; this file restates none of them beyond what a reader of the code needs.
 */
#include <stdint.h>
#include <stddef.h>
#include "uart0.h"
#include "smp_layout.h"
#include "smp_rpi4.h"
#include "smp_bar.h"

/* ---- storage: .bss, 128-aligned, written and read only after the join (D5) -------------------------------------------- */
smp_bar_cell_t g_bar_ctl[SMP_NSEC]  __attribute__((aligned(BAR_CELL_SIZE)));
smp_bar_cell_t g_bar_dat[SMP_NSEC]  __attribute__((aligned(BAR_CELL_SIZE)));
smp_bar_cell_t g_bar_ack[SMP_NSEC]  __attribute__((aligned(BAR_CELL_SIZE)));
smp_bar_cell_t g_bar_ring           __attribute__((aligned(BAR_CELL_SIZE)));

/* ---- the seams (R0535's pattern: every hardware access is here) ---------------------------------------------------- */
#ifndef BAR_HOST_SEAM
static inline uint64_t bar_cyc(void)  { return am_pmu_rpi4_cycles_sync(); }
static inline uint64_t bar_cnt(void)  { uint64_t v; __asm__ volatile("mrs %0, cntpct_el0" : "=r"(v) :: "memory"); return v; }
static inline uint64_t bar_freq(void) { uint64_t v; __asm__ volatile("mrs %0, cntfrq_el0"  : "=r"(v)); return v; }
static inline uint64_t bar_isar0(void){ uint64_t v; __asm__ volatile("mrs %0, id_aa64isar0_el1" : "=r"(v)); return v; }
static inline uint64_t bar_ctr(void)  { uint64_t v; __asm__ volatile("mrs %0, ctr_el0" : "=r"(v)); return v; }
static inline uint64_t bar_ldar(uintptr_t a) { uint64_t v; __asm__ volatile("ldar %0, [%1]" : "=r"(v) : "r"(a) : "memory"); return v; }
static inline void     bar_stlr(uintptr_t a, uint64_t v) { __asm__ volatile("stlr %0, [%1]" :: "r"(v), "r"(a) : "memory"); }
static inline uint64_t bar_ldr(uintptr_t a)  { uint64_t v; __asm__ volatile("ldr %0, [%1]" : "=r"(v) : "r"(a) : "memory"); return v; }
static inline void     bar_str(uintptr_t a, uint64_t v)  { __asm__ volatile("str %0, [%1]" :: "r"(v), "r"(a) : "memory"); }
static inline void     bar_dmb_ish(void) { __asm__ volatile("dmb ish" ::: "memory"); }
static inline void     bar_dsb_ish(void) { __asm__ volatile("dsb ish" ::: "memory"); }
static inline void     bar_sev_insn(void){ __asm__ volatile("sev" ::: "memory"); }
#endif

/* ---- constants ----------------------------------------------------------------------------------------------------- */
#define BAR_N           65536u          /* samples per Part A variant (after BAR_WARM discarded rounds) */
#define BAR_WARM        256u
#define BAR_CAL_N       4096u
#define BAR_TMO_A_DIV   500u            /* Part A wait bound: CNTFRQ / 500 = 2 ms */
#define BAR_TMO_B_DIV   10000u          /* Part B wait bound: CNTFRQ / 10000 = 100 us */
#define BAR_HB          512u            /* cycle histogram: 512 buckets of 8 cycles; the 513th collects the rest */
#define BAR_TB          256u            /* tick histogram: 256 buckets of 1 tick */
#define BAR_PERIOD      8u              /* the field schedule's period */
#define BAR_TAINT       8u              /* fields voided by a status print: the print's own and the seven after it - one whole period, so the classes stay balanced */

enum { BAR_CLS_A = 0, BAR_CLS_B = 1, BAR_CLS_K1 = 2, BAR_CLS_K3 = 3, BAR_NCLS = 4 };
static const uint8_t k_sched[BAR_PERIOD] = { BAR_CLS_A, BAR_CLS_B, BAR_CLS_K1, BAR_CLS_K3, BAR_CLS_B, BAR_CLS_A, BAR_CLS_K3, BAR_CLS_K1 };
static const char    k_sched_txt[BAR_PERIOD + 1] = "AB13BA31";   /* k_sched, as the [BAR] B begin line prints it */
_Static_assert(sizeof k_sched_txt == BAR_PERIOD + 1u && BAR_TB <= BAR_HB, "schedule text and histogram sizes");

/* ---- histograms ---------------------------------------------------------------------------------------------------- */
typedef struct { uint32_t h[BAR_HB + 1u]; uint32_t nb, sh; uint64_t n, min, max, sum; } bar_hist_t;

static void hist_init(bar_hist_t *s, uint32_t nb, uint32_t sh)
{
    uint32_t i;

    for (i = 0u; i <= BAR_HB; i++) {
        s->h[i] = 0u;
    }
    s->nb = nb; s->sh = sh; s->n = 0u; s->min = ~0ull; s->max = 0u; s->sum = 0u;
}

static void hist_add(bar_hist_t *s, uint64_t v)
{
    const uint64_t b = v >> s->sh;

    s->h[(b < s->nb) ? (uint32_t)b : s->nb]++;
    s->n++;
    s->sum += v;
    if (v < s->min) { s->min = v; }
    if (v > s->max) { s->max = v; }
}

/* the lower edge of the bucket holding the ceil(n * num / den)-th smallest sample; the overflow bucket answers with max */
static uint64_t hist_pct(const bar_hist_t *s, uint32_t num, uint32_t den)
{
    uint64_t want, acc = 0u;
    uint32_t i;

    if (s->n == 0u) {
        return 0u;
    }
    want = (s->n * num + den - 1u) / den;
    for (i = 0u; i < s->nb; i++) {
        acc += s->h[i];
        if (acc >= want) {
            const uint64_t edge = (uint64_t)i << s->sh;      /* the bucket's lower edge, held inside [min, max] so the order is real */

            return (edge < s->min) ? s->min : ((edge > s->max) ? s->max : edge);
        }
    }
    return s->max;
}

/* ---- formatting (own helpers, no printf) --------------------------------------------------------------------------- */
static void bar_put_hex(uint64_t v, unsigned digits)
{
    static const char k_hex[] = "0123456789ABCDEF";
    char b[2 + 16 + 1];
    unsigned i;

    b[0] = '0'; b[1] = 'x';
    for (i = 0u; i < digits; i++) {
        b[2 + i] = k_hex[(v >> (4u * (digits - 1u - i))) & 0xFu];
    }
    b[2 + digits] = '\0';
    uart0_puts(b);
}

static void bar_put_dec(uint64_t v)
{
    char b[21];
    unsigned i = sizeof b - 1u;

    b[i] = '\0';
    do { b[--i] = (char)('0' + (v % 10u)); v /= 10u; } while (v != 0u);
    uart0_puts(&b[i]);
}

static void bar_put_kv(const char *k, uint64_t v) { uart0_puts(k); bar_put_dec(v); }

/* ---- private state (core 0 only, plain statics) --------------------------------------------------------------------- */
typedef struct {
    int      ring_ok, b_on;
    unsigned mask, dead;                  /* usable workers; workers that timed out (bit n-1) */
    uint64_t cal, freq, tmo_a, tmo_b;
    uint64_t seqn[SMP_NSEC + 1u];         /* publishes so far to core n (index = core) */
    unsigned mode[SMP_NSEC + 1u];         /* the discipline core n is waiting in */
    uint64_t seen[SMP_NSEC + 1u];         /* the last round whose statistics were taken */
    uint64_t fields, prev_serial, s_prev, serial_prev_field;
    int      have_field;
    unsigned taint;                       /* fields still to be voided after a status print */
    uint64_t f_x, f_b;                    /* this field's pending X sum and boundary count (ON classes) */
    /* the window (reset by smp_bar_status_field) */
    uint64_t nf[BAR_NCLS], sumf[BAR_NCLS], suml[BAR_NCLS], nbv[BAR_NCLS], xsv[BAR_NCLS];
    uint64_t lag[BAR_NCLS], to[BAR_NCLS], ms[BAR_NCLS];
    uint64_t nls, nlr;                    /* 64-byte lines the workers read, and the rounds that read them */
} bar_state_t;

static bar_state_t g_bar;
static bar_hist_t  g_bar_x[2];            /* X_pipe, cycles: ON-1, ON-3 */
static bar_hist_t  g_bar_xd, g_bar_wt;    /* ticks, both ON classes */
static bar_hist_t  g_bar_a, g_bar_axd;    /* Part A: the variant's round trip (cycles) and one-way latency (ticks) */

/* ---- the primitive, core 0's half --------------------------------------------------------------------------------- */
static uintptr_t bar_ctl(unsigned n) { return (uintptr_t)&g_bar_ctl[n - 1u]; }
static uintptr_t bar_dat(unsigned n) { return (uintptr_t)&g_bar_dat[n - 1u]; }
static uintptr_t bar_ack(unsigned n) { return (uintptr_t)&g_bar_ack[n - 1u]; }

/* the one SEV in the image: Part A's comparison variant. noinline so that no loop duplicates it (rule B9). */
static __attribute__((noinline)) void bar_sev_publish(uintptr_t ctl, uint64_t seq)
{
    bar_stlr(ctl + BAR_C_SEQ, seq);
    bar_dsb_ish();                        /* DDI 0487 D1.7.1.5: a DSB before any SEV */
    bar_sev_insn();
}

/* payload first, then the sequence, by the discipline the worker waits in */
static void bar_publish(unsigned n, uint64_t seq, uint64_t cmd, uint64_t a0, unsigned mode)
{
    const uintptr_t c = bar_ctl(n);

    bar_str(c + BAR_C_CMD, cmd);
    bar_str(c + BAR_C_A0, a0);
    bar_str(c + BAR_C_TPUB, bar_cnt());
    if (mode == BAR_MODE_DMB) {
        bar_dmb_ish();
        bar_str(c + BAR_C_SEQ, seq);
    } else if (mode == BAR_MODE_SEV) {
        bar_sev_publish(c, seq);
    } else {
        bar_stlr(c + BAR_C_SEQ, seq);
    }
}

/* wait until core n's acknowledged sequence has reached `want` (modulo 2^32); the packed word is returned in *w.
 * 0 = reached, 1 = the bound passed first. The time is read only every 64th spin: the bound is coarse by design. */
static int bar_wait(unsigned n, uint64_t want, uint64_t tmo, unsigned mode, uint64_t *w)
{
    const uintptr_t a = bar_ack(n);
    uint64_t t0 = 0u, v;
    unsigned i = 0u;

    for (;;) {
        v = (mode == BAR_MODE_DMB) ? bar_ldr(a + BAR_A_WORD) : bar_ldar(a + BAR_A_WORD);
        if ((int32_t)((uint32_t)v - (uint32_t)want) >= 0) {
            break;
        }
        if (i == 0u) {
            t0 = bar_cnt();
        }
        if ((++i & 63u) == 0u && bar_cnt() - t0 > tmo) {
            *w = v;
            return 1;
        }
    }
    if (mode == BAR_MODE_DMB) {
        bar_dmb_ish();
    }
    *w = v;
    return 0;
}

static uint64_t bar_xd_of(uint64_t w) { return (w >> BAR_A_XD_SH) & BAR_A_FIELD12; }
static uint64_t bar_wt_of(uint64_t w) { return (w >> BAR_A_WT_SH) & BAR_A_FIELD12; }
static uint64_t bar_nl_of(uint64_t w) { return (w >> BAR_A_NL_SH) & BAR_A_NL_MAX; }
static uint64_t bar_ms_of(uint64_t w) { return (w >> BAR_A_MISS_SH) & 1u; }

/* switch core n's waiting discipline: one MODE publish in the discipline it is in now, its acknowledgement in the new one */
static int bar_set_mode(unsigned n, unsigned mode)
{
    uint64_t w;
    const uint64_t p = ++g_bar.seqn[n];

    bar_publish(n, p, BAR_CMD_MODE, mode, g_bar.mode[n]);
    if (bar_wait(n, p, g_bar.tmo_a, mode, &w) != 0) {
        g_bar.dead |= 1u << (n - 1u);
        return 1;
    }
    g_bar.mode[n] = mode;
    return 0;
}

/* ---- Part A: the boot micro-benchmark (D6) ------------------------------------------------------------------------- */
static void bar_a_cal(void)
{
    uint32_t i;
    uint64_t t0, t1;

    hist_init(&g_bar_a, BAR_HB, 3);
    for (i = 0u; i < BAR_CAL_N; i++) {
        t0 = bar_cyc();
        t1 = bar_cyc();
        hist_add(&g_bar_a, t1 - t0);
    }
    g_bar.cal = hist_pct(&g_bar_a, 1, 2);
    uart0_puts("[BAR] A id isar0="); bar_put_hex(bar_isar0(), 16);
    uart0_puts(" ctr=");             bar_put_hex(bar_ctr(), 16);
    bar_put_kv(" cntfrq=", g_bar.freq);
    bar_put_kv(" cal_min=", g_bar_a.min);
    bar_put_kv(" cal_p50=", g_bar.cal);
    bar_put_kv(" cal_max=", g_bar_a.max);
    bar_put_kv(" n=", BAR_CAL_N);
    uart0_puts("\n");
}

/* one variant: `k` workers in wmask, discipline `mode`, command `cmd`; the line is printed whatever happened */
static void bar_a_variant(const char *name, unsigned wmask, unsigned mode, unsigned cmd)
{
    unsigned n, k = 0u, w_ok = 1u;
    uint64_t chk_bad = 0u, to = 0u, r, rounds = 0u;
    uint64_t t0, t1, w;

    hist_init(&g_bar_a, BAR_HB, 3);
    hist_init(&g_bar_axd, BAR_TB, 0);
    for (n = 1u; n <= SMP_NSEC; n++) {
        if ((wmask >> (n - 1u)) & 1u) {
            k++;
        }
    }
    if ((wmask & g_bar.dead) != 0u) {                            /* a worker that timed out earlier is not asked again */
        w_ok = 0u;
    }
    for (n = 1u; w_ok && n <= SMP_NSEC; n++) {
        if (((wmask >> (n - 1u)) & 1u) && mode != BAR_MODE_MON && bar_set_mode(n, mode) != 0) {
            w_ok = 0u;
        }
    }
    for (r = 0u; w_ok && r < (uint64_t)BAR_N + BAR_WARM; r++) {
        uint64_t seq[SMP_NSEC + 1u];

        for (n = 1u; n <= SMP_NSEC; n++) {                       /* the payload: eight words, before the publish */
            if (((wmask >> (n - 1u)) & 1u) && cmd == BAR_CMD_ECHO) {
                unsigned i;
                const uint64_t s = g_bar.seqn[n] + 1u;

                for (i = 0u; i < BAR_D_WORDS; i++) {
                    bar_str(bar_dat(n) + 8u * i, s + (uint64_t)i * BAR_DATA_K);
                }
            }
        }
        t0 = bar_cyc();
        for (n = 1u; n <= SMP_NSEC; n++) {
            if ((wmask >> (n - 1u)) & 1u) {
                seq[n] = ++g_bar.seqn[n];
                bar_publish(n, seq[n], cmd, 0u, mode);
            }
        }
        for (n = 1u; n <= SMP_NSEC; n++) {
            if (((wmask >> (n - 1u)) & 1u) && bar_wait(n, seq[n], g_bar.tmo_a, mode, &w) != 0) {
                to++;
                g_bar.dead |= 1u << (n - 1u);
                w_ok = 0u;
            }
        }
        t1 = bar_cyc();
        if (!w_ok) {
            break;
        }
        for (n = 1u; n <= SMP_NSEC; n++) {                       /* checks, outside the timed region */
            if ((wmask >> (n - 1u)) & 1u) {
                const uint64_t wv = bar_ldar(bar_ack(n) + BAR_A_WORD);

                if (cmd == BAR_CMD_ECHO) {
                    const uint64_t want = 8u * seq[n] + 28u * BAR_DATA_K;

                    if (bar_ldr(bar_ack(n) + BAR_A_CHK) != want || (uint32_t)wv != (uint32_t)seq[n]) {
                        chk_bad++;
                    }
                }
                if (r >= BAR_WARM) {
                    hist_add(&g_bar_axd, bar_xd_of(wv));
                }
            }
        }
        if (r >= BAR_WARM) {
            const uint64_t d = t1 - t0;

            hist_add(&g_bar_a, d > g_bar.cal ? d - g_bar.cal : 0u);
            rounds++;
        }
    }
    for (n = 1u; n <= SMP_NSEC; n++) {                           /* back to the monitor loop */
        if (((wmask >> (n - 1u)) & 1u) && mode != BAR_MODE_MON && !((g_bar.dead >> (n - 1u)) & 1u)) {
            (void)bar_set_mode(n, BAR_MODE_MON);
        }
    }
    uart0_puts("[BAR] A "); uart0_puts(name);
    bar_put_kv(" k=", k);
    uart0_puts(" w=");
    for (n = 1u; n <= SMP_NSEC; n++) {
        if ((wmask >> (n - 1u)) & 1u) { bar_put_dec(n); }
    }
    if (rounds == 0u) {                                          /* nothing was measured: a void line, with the reason */
        uart0_puts(" void reason=");
        uart0_puts(to != 0u ? "timeout" : "dead");
        uart0_puts("\n");
        uart0_tx_flush();
        return;
    }
    bar_put_kv(" n=", rounds);
    bar_put_kv(" min=", rounds != 0u ? g_bar_a.min : 0u);
    bar_put_kv(" p50=", hist_pct(&g_bar_a, 1, 2));
    bar_put_kv(" p99=", hist_pct(&g_bar_a, 99, 100));
    bar_put_kv(" max=", rounds != 0u ? g_bar_a.max : 0u);
    bar_put_kv(" xd50=", hist_pct(&g_bar_axd, 1, 2));
    bar_put_kv(" xd99=", hist_pct(&g_bar_axd, 99, 100));
    bar_put_kv(" xdmax=", g_bar_axd.n != 0u ? g_bar_axd.max : 0u);
    uart0_puts(cmd == BAR_CMD_ECHO ? " chk=" : " chk=-");
    if (cmd == BAR_CMD_ECHO) { bar_put_dec(chk_bad); }
    bar_put_kv(" to=", to);
    uart0_puts("\n");
    uart0_tx_flush();
}

static unsigned bar_lowest(unsigned m) { return m & (~m + 1u); }

void smp_bar_part_a(int pmu_ok)
{
    const unsigned usable = smp_rpi4_usable_mask();
    unsigned n, first;

    g_bar.freq = (bar_freq() != 0u) ? bar_freq() : (uint64_t)SMP_FREQ_DEFAULT;   /* the board's CNTFRQ, as R0535 reads it */
    g_bar.tmo_a = g_bar.freq / BAR_TMO_A_DIV;
    g_bar.tmo_b = g_bar.freq / BAR_TMO_B_DIV;
    if (!pmu_ok || usable == 0u || !g_bar.ring_ok) {
        uart0_puts("[BAR] A void reason=");
        uart0_puts(!pmu_ok ? "pmu" : (usable == 0u ? "no-worker" : "ring"));
        uart0_puts("\n");
        return;
    }
    g_bar.mask = usable;
    bar_a_cal();
    first = bar_lowest(usable);
    for (n = 1u; n <= SMP_NSEC; n++) {                           /* the round trip to each core, four disciplines */
        const unsigned m = 1u << (n - 1u);

        if (!(usable & m)) { continue; }
        bar_a_variant("rt-mon", m, BAR_MODE_MON, BAR_CMD_ECHO);
        bar_a_variant("rt-spin", m, BAR_MODE_SPIN, BAR_CMD_ECHO);
        bar_a_variant("rt-dmb", m, BAR_MODE_DMB, BAR_CMD_ECHO);
        bar_a_variant("rt-sev", m, BAR_MODE_SEV, BAR_CMD_ECHO);
    }
    bar_a_variant("ping-mon", first, BAR_MODE_MON, BAR_CMD_PING);
    bar_a_variant("ping-spin", first, BAR_MODE_SPIN, BAR_CMD_PING);
    if ((usable & 3u) == 3u) {                                   /* the star: k = 2, k = 3 */
        bar_a_variant("star-mon", 3u, BAR_MODE_MON, BAR_CMD_ECHO);
        bar_a_variant("star-spin", 3u, BAR_MODE_SPIN, BAR_CMD_ECHO);
    }
    if (usable == 7u) {
        bar_a_variant("star-mon", 7u, BAR_MODE_MON, BAR_CMD_ECHO);
        bar_a_variant("star-spin", 7u, BAR_MODE_SPIN, BAR_CMD_ECHO);
    }
    g_bar.mask = usable & ~g_bar.dead;
    g_bar.b_on = (g_bar.mask != 0u);
    hist_init(&g_bar_x[0], BAR_HB, 3); hist_init(&g_bar_x[1], BAR_HB, 3);
    hist_init(&g_bar_xd, BAR_TB, 0);   hist_init(&g_bar_wt, BAR_TB, 0);
    uart0_puts("[BAR] B begin workers="); bar_put_hex(g_bar.mask, 1);
    uart0_puts(" sched="); uart0_puts(k_sched_txt);
    bar_put_kv(" tmo_us=", 1000000u / BAR_TMO_B_DIV);
    bar_put_kv(" cal=", g_bar.cal);
    uart0_puts("\n");
    uart0_tx_flush();
}

/* ---- the ring and Part B (D7) -------------------------------------------------------------------------------------- */
void smp_bar_register_ring(const smp_bar_ring_t *r)
{
    unsigned i;

    for (i = 0u; i < 16u; i++) {
        g_bar_ring.w[i] = ((const uint64_t *)r)[i];
    }
    g_bar.ring_ok = (r->base0 != 0u && r->base1 != 0u && r->cap_e != 0u && r->cap_w != 0u && r->rec_size > r->off_tail);
}

static void bar_window_reset(void)
{
    unsigned c;

    for (c = 0u; c < BAR_NCLS; c++) {
        g_bar.nf[c] = g_bar.sumf[c] = g_bar.suml[c] = g_bar.nbv[c] = g_bar.xsv[c] = 0u;
        g_bar.lag[c] = g_bar.to[c] = g_bar.ms[c] = 0u;
    }
    g_bar.nls = g_bar.nlr = 0u;
    hist_init(&g_bar_x[0], BAR_HB, 3); hist_init(&g_bar_x[1], BAR_HB, 3);
    hist_init(&g_bar_xd, BAR_TB, 0);   hist_init(&g_bar_wt, BAR_TB, 0);
}

/* one ON boundary: publish to every active worker, then wait for each to have acknowledged the PREVIOUS publish (the merge's
 * S+k-2: everything but the line just closed); X_pipe is the cycles of all of it, minus the bracket's own cost */
static void bar_shadow(unsigned cls, uint64_t serial)
{
    const unsigned wm = (cls == BAR_CLS_K1) ? bar_lowest(g_bar.mask & ~g_bar.dead) : (g_bar.mask & ~g_bar.dead);
    uint64_t p[SMP_NSEC + 1u], w[SMP_NSEC + 1u], t0, t1, x;
    unsigned n;

    t0 = bar_cyc();
    for (n = 1u; n <= SMP_NSEC; n++) {
        if ((wm >> (n - 1u)) & 1u) {
            p[n] = ++g_bar.seqn[n];
            bar_publish(n, p[n], BAR_CMD_STREAM, serial - 1u, BAR_MODE_MON);
        }
    }
    for (n = 1u; n <= SMP_NSEC; n++) {
        if ((wm >> (n - 1u)) & 1u) {
            const uint64_t want = p[n] - 1u;

            w[n] = bar_ldar(bar_ack(n) + BAR_A_WORD);
            if ((int32_t)((uint32_t)w[n] - (uint32_t)want) < 0) {
                const uint64_t lag = (uint32_t)want - (uint32_t)w[n];

                if (lag > g_bar.lag[cls]) { g_bar.lag[cls] = lag; }
                if (bar_wait(n, want, g_bar.tmo_b, BAR_MODE_MON, &w[n]) != 0) {
                    g_bar.to[cls]++;
                    g_bar.dead |= 1u << (n - 1u);
                }
            }
        }
    }
    t1 = bar_cyc();
    x = (t1 - t0 > g_bar.cal) ? (t1 - t0 - g_bar.cal) : 0u;
    hist_add(&g_bar_x[cls - BAR_CLS_K1], x);
    g_bar.f_x += x;
    g_bar.f_b++;
    for (n = 1u; n <= SMP_NSEC; n++) {                            /* each worker's newest completed round, once */
        if (((wm >> (n - 1u)) & 1u) && !((g_bar.dead >> (n - 1u)) & 1u) && (uint32_t)w[n] != (uint32_t)g_bar.seen[n]) {
            g_bar.seen[n] = w[n];
            hist_add(&g_bar_xd, bar_xd_of(w[n]));
            hist_add(&g_bar_wt, bar_wt_of(w[n]));
            g_bar.ms[cls] += bar_ms_of(w[n]);
            g_bar.nls += bar_nl_of(w[n]);
            g_bar.nlr++;
        }
    }
}

void smp_bar_boundary(uint64_t serial, unsigned is_field)
{
    unsigned cls;

    if (!g_bar.b_on) {
        return;
    }
    cls = k_sched[g_bar.fields % BAR_PERIOD];
    if (cls >= BAR_CLS_K1) {
        bar_shadow(cls, serial);
    }
    g_bar.prev_serial = serial;
    if (is_field) {
        const uint64_t s = bar_cyc();

        if (g_bar.have_field && g_bar.taint == 0u && serial > g_bar.serial_prev_field && s > g_bar.s_prev) {
            g_bar.nf[cls]++;
            g_bar.sumf[cls] += s - g_bar.s_prev;
            g_bar.suml[cls] += serial - g_bar.serial_prev_field;
            g_bar.nbv[cls] += g_bar.f_b;
            g_bar.xsv[cls] += g_bar.f_x;
        }
        g_bar.have_field = 1;
        if (g_bar.taint != 0u) {
            g_bar.taint--;
        }
        g_bar.s_prev = s;
        g_bar.serial_prev_field = serial;
        g_bar.f_x = g_bar.f_b = 0u;
        g_bar.fields++;
    }
}

/* ---- the status field and the window's reset (D10) ----------------------------------------------------------------- */
static void bar_put_cls(unsigned c, const char *tag)
{
    uart0_puts(tag);
    bar_put_dec(g_bar.nf[c]);
    uart0_puts("/");
    if (g_bar.suml[c] != 0u) { bar_put_dec(g_bar.sumf[c] / g_bar.suml[c]); } else { uart0_puts("-"); }
    uart0_puts("/");
    bar_put_dec(g_bar.suml[c]);
    if (c >= BAR_CLS_K1) {
        const bar_hist_t *x = &g_bar_x[c - BAR_CLS_K1];

        uart0_puts("/"); bar_put_dec(g_bar.nbv[c]);
        uart0_puts("/"); bar_put_dec(g_bar.xsv[c]);
        uart0_puts("/"); bar_put_dec(hist_pct(x, 1, 2));
        uart0_puts("/"); bar_put_dec(hist_pct(x, 99, 100));
        uart0_puts("/"); bar_put_dec(x->n != 0u ? x->max : 0u);
        uart0_puts("/"); bar_put_dec(g_bar.lag[c]);
        uart0_puts("/"); bar_put_dec(g_bar.to[c]);
        uart0_puts("/"); bar_put_dec(g_bar.ms[c]);
    }
}

static void bar_put_tri(const char *tag, const bar_hist_t *s)
{
    uart0_puts(tag);
    bar_put_dec(hist_pct(s, 1, 2));
    uart0_puts("/"); bar_put_dec(hist_pct(s, 99, 100));
    uart0_puts("/"); bar_put_dec(s->n != 0u ? s->max : 0u);
}

void smp_bar_status_field(void)
{
    if (!g_bar.b_on) {
        uart0_puts(" bar=void");
        return;
    }
    g_bar.taint = BAR_TAINT;                                     /* the print and the UART drain behind it are not machine work */
    bar_put_cls(BAR_CLS_A, " bar: A=");
    bar_put_cls(BAR_CLS_B, " B=");
    bar_put_cls(BAR_CLS_K1, " 1=");
    bar_put_cls(BAR_CLS_K3, " 3=");
    bar_put_tri(" xd=", &g_bar_xd);
    bar_put_tri(" wt=", &g_bar_wt);
    uart0_puts(" rl="); bar_put_dec(g_bar.nls); uart0_puts("/"); bar_put_dec(g_bar.nlr);
    uart0_puts(" dead="); bar_put_hex(g_bar.dead, 1);
    bar_window_reset();
}
```

**Reading it.** `bar_publish` is the only place core 0 sends: payload (`CMD`, `A0`, `TPUB`), then the sequence by the discipline — `STLR`, `DMB ISH` + `STR`, or `bar_sev_publish` (`STLR`; `DSB ISH`; `SEV`, `noinline`). `bar_wait` is the only wait: `LDAR` (or a plain `LDR` + `DMB ISH` in the `dmb` discipline) until `(int32_t)((uint32_t)v − (uint32_t)want) ≥ 0`, the clock read every 64th spin. `bar_a_variant` is one Part A variant; `smp_bar_part_a` is the sequence of variants (twelve `rt-*`, two `ping-*`, up to four `star-*`) and the `B begin` line. `bar_shadow` is one ON boundary; `smp_bar_boundary` is the hook (class from the period-8 table, the shadow in ON classes, the field accounting); `smp_bar_status_field` prints ` bar:` and resets the window. The seams (`bar_cyc`, `bar_cnt`, `bar_ldar`, `bar_stlr`, …) are the only hardware accesses; the host test defines `BAR_HOST_SEAM` and supplies them before it includes this file, as R0535's does.

Two choices worth a sentence. **The percentile is the bucket's lower edge held inside `[min, max]`**, so that `min ≤ p50 ≤ p99 ≤ max` is a real check of the histogram (a lower edge alone can sit below the exact minimum: the prototype's first host run printed `min=3 p50=0`). **`bar_sev_publish` is the only function in the image that contains a `SEV` instruction**, and it is not inlined (`noinline`), so rule B6 can name it.

### 2.5 The hunks in existing files (normative; unified diffs against `51f6b665`)

**`src/hal/rpi4/smp_entry.S`**

```diff
@@ -237,11 +237,15 @@
 #endif
 
 smp_idle:
+#ifdef AMINDS_SMP_BARRIER
+    b       smp_bar_worker                   /* ADR-0075 D8: the idle loop continues in smp_bar_worker.S (assembly, no call) */
+#else
     wfe
     ldr     x0, [x26, #SMP_L_WAKES]
     add     x0, x0, #1
     str     x0, [x26, #SMP_L_WAKES]
     b       smp_idle
+#endif
 
 smp_park:
 smp_halt:
```

**`src/hal/rpi4/smp_rpi4.c`**

```diff
@@ -484,6 +484,21 @@
     }
 }
 
+#ifdef AMINDS_SMP_BARRIER
+/* R0536 (ADR-0075 D6): the workers the barrier may use - arrived, no latched fault, stack canary intact. Core 0 only. */
+unsigned smp_rpi4_usable_mask(void)
+{
+    unsigned n, m = 0u;
+
+    for (n = 1u; n <= SMP_NSEC; n++) {
+        if (g_smp.arrived[n] && !g_smp.fault[n].valid && !g_smp.canary_bad[n] && smp_fetch(SMP_STACK_BASE(n)) == SMP_CANARY) {
+            m |= 1u << (n - 1u);
+        }
+    }
+    return m;
+}
+
+#endif
 void smp_core0_fatal(uint64_t esr, uint64_t elr, uint64_t far_, uint64_t spsr, uint64_t vec)
 {
     const uint64_t ec = (esr >> 26) & 0x3Fu;
```

**`src/hal/rpi4/am_pmu_rpi4.c`**

```diff
@@ -98,6 +98,18 @@
     __asm__ volatile("isb" : : : "memory");
 }
 
+#ifdef AMINDS_SMP_BARRIER
+/* R0536 (ADR-0075 D9): one reading of the cycle counter for a per-sample bracket - ISB on each side, so that no earlier instruction is
+ * still in flight when it is read and no later one is issued before. Compiled only under AMINDS_SMP_BARRIER; every PMU access stays here. */
+uint64_t am_pmu_rpi4_cycles_sync(void)
+{
+    uint64_t v;
+
+    __asm__ volatile("isb\n\tmrs %0, pmccntr_el0\n\tisb" : "=r"(v) : : "memory");
+    return v;
+}
+
+#endif
 int am_pmu_rpi4_begin(void)
 {
     uint64_t v;
```

**`src/hal/rpi4/guest.c`**

```diff
@@ -23,6 +23,9 @@
 #include "aminds/am_display_sink.h"
 #include "aminds/am_audio_sink.h"
 #include "uart0.h"
+#ifdef AMINDS_SMP_BARRIER
+#include "smp_bar.h"        /* R0536 (ADR-0075): the barrier instrument - Kickstart bench images with AMINDS_SMP_BARRIER only */
+#endif
 
 #include "aminds/am_machine.h"
 #include "aminds/am_memory.h"
@@ -843,6 +846,9 @@
 
     /* R0532 A2.D2: the counters run from here to power-off, begun before everything the stage does so that the probe's spin is in no window. */
     pmu_ok = am_pmu_rpi4_begin();
+#ifdef AMINDS_SMP_BARRIER
+    smp_bar_part_a(pmu_ok);   /* R0536 (ADR-0075 D6): the boot micro-benchmark, before the machine exists; the governor is primed after it (on_start) */
+#endif
     if (am_machine_init(m) != AM_OK) {
         uart0_puts("[R0449 KS] [FAIL] am_machine_init\n");
         return 4;
@@ -985,6 +991,11 @@
                  * the 45,210-CCK step seen on the board, against INST_RETIRED's 1.33 s wrap (0.95 s at the core's
                  * 3-issue ceiling). A no-op unless am_pmu_rpi4_begin() succeeded: one mrs, an msr only on a wrap. */
                 am_pmu_rpi4_poll();
+#ifdef AMINDS_SMP_BARRIER
+                /* R0536 (ADR-0075 D7): the shadow barrier, beside the poll - outside am_machine_step and src/machine, naming no machine
+                 * object: the watch's serial (this stage's own local) and whether this boundary closed a field. Core 0 only. */
+                smp_bar_boundary(watch.serial, (b & AM_LINE_WATCH_FIELD) != 0u);
+#endif
 #ifdef AMINDS_BOARD_HASH
                 /* R0522 (ADR-0070 D2, D4): the key at boundary entry, [BK] by both rules */
                 g_ks_key_field = watch.fields;
```

**`src/hal/rpi4/main.c`**

```diff
@@ -22,6 +22,9 @@
 #ifdef AMINDS_SMP
 #include "smp_rpi4.h"      /* R0535 (ADR-0074) - the secondary release: ON images only */
 #endif
+#ifdef AMINDS_SMP_BARRIER
+#include "smp_bar.h"       /* R0536 (ADR-0075) - the barrier instrument: AMINDS_SMP_BARRIER images only */
+#endif
 #include "am_sd_rpi4.h"    /* R0463 (ADR-0059 D2/D3) - the EMMC2 block device */
 #include "am_storage_rpi4.h" /* R0463 (ADR-0059 D4/D5/D6) - the storage file  */
 #include "aminds/am_disk_medium.h" /* R0462 (ADR-0061 D1) - the diskette      */
@@ -2009,6 +2012,9 @@
 #ifdef AMINDS_SMP
     smp_rpi4_status_field();    /* R0535 (ADR-0074 D10): " smp=a/3 wk=..." and the latched WARNINGs, after pmu: */
 #endif
+#ifdef AMINDS_SMP_BARRIER
+    smp_bar_status_field();     /* R0536 (ADR-0075 D10): " bar: ..." after " smp=..." and its latched WARNINGs, before " fifo_empty_drains=" */
+#endif
     __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(freq));
     uart0_puts(" fifo_empty_drains=");
     put_dec((uint64_t)g_audio.fifo_empty_drains);
@@ -2821,6 +2827,18 @@
 #ifdef AMINDS_SMP
     smp_rpi4_release_all();     /* R0535 (ADR-0074 D2): cores 1-3, after mmu_enable and never before (I2) */
 #endif
+#ifdef AMINDS_SMP_BARRIER
+    {   /* R0536 (ADR-0075 D12): the closed-record ring's geometry, from the compiler and the machine's own headers - addresses and sizes, no read of machine state */
+        const smp_bar_ring_t ring = {
+            (uint64_t)(uintptr_t)&g_machine.den_rec[0], (uint64_t)(uintptr_t)&g_machine.den_rec[1],
+            offsetof(am_den_record_t, serial), offsetof(am_den_record_t, n), offsetof(am_den_record_t, n_words),
+            offsetof(am_den_record_t, e), sizeof g_machine.den_rec[0].e[0],
+            offsetof(am_den_record_t, words), sizeof g_machine.den_rec[0].words[0],
+            AM_DEN_ENTRY_CAP, AM_DEN_WORDS_CAP,
+            offsetof(am_den_record_t, words) + sizeof g_machine.den_rec[0].words, sizeof(am_den_record_t), 0u, 0u, 0u };
+        smp_bar_register_ring(&ring);
+    }
+#endif
 
     marker("5 C environment live, machine model linked");
 
```

The ring initializer is positional against `smp_bar_ring_t`'s members (`smp_bar.h`); `AM_DEN_ENTRY_CAP`, `AM_DEN_WORDS_CAP` and `offsetof`/`sizeof` of `am_den_record_t` come from `include/aminds/am_denise.h`, which `main.c` already reaches through `am_machine.h`. It names `serial`, `n`, `n_words`, `e`, `words` and no Paula word (rule B10, B17). `g_machine` is the file-scope `static am_machine_t g_machine;` of `main.c:277` and is what `guest_run_kickstart` is given as `m` (so `&g_machine.den_rec[0]` is the ring `am_bus_den_start` was handed, `src/machine/am_machine.c:149`).

### 2.6 `src/hal/rpi4/CMakeLists.txt` (normative hunks)

```diff
@@ -240,6 +240,27 @@
 endif()
 message(STATUS "R0535 secondary release: ${AMINDS_SMP}, fault test: ${AMINDS_SMP_FAULT_TEST}")
 
+# ------------------------------------------------------------------
+# R0536 (SMP Substrate; ADR-0075 D1) - THE BARRIER INSTRUMENT: the cross-core barrier
+# primitive and its in-image measurement (a boot micro-benchmark and a shadow barrier
+# at every line boundary of the Kickstart stage). OFF by default; with it OFF every
+# image is byte-identical to the base, K-SMP and K-SMP-FAULT included. Refused without
+# AMINDS_SMP (the workers are R0535's), without the Kickstart stage (the hook is in
+# it), with the fault test (a core that faults on purpose is not a barrier worker) and
+# - through AMINDS_SMP's own refusal - with the board hash.
+# ------------------------------------------------------------------
+option(AMINDS_SMP_BARRIER "R0536 (ADR-0075): the cross-core barrier and its in-image instrument (needs AMINDS_SMP and AMINDS_KICKSTART_ROM; OFF = byte-identical images)" OFF)
+if(AMINDS_SMP_BARRIER AND NOT AMINDS_SMP)
+    message(FATAL_ERROR "R0536: AMINDS_SMP_BARRIER=ON needs AMINDS_SMP=ON - the workers are R0535's (a stale option must not silently do nothing).")
+endif()
+if(AMINDS_SMP_BARRIER AND AMINDS_SMP_FAULT_TEST)
+    message(FATAL_ERROR "R0536: AMINDS_SMP_BARRIER=ON with AMINDS_SMP_FAULT_TEST=ON is refused - cores 2 and 3 fault on purpose there; a combination nobody sits is not offered.")
+endif()
+if(AMINDS_SMP_BARRIER)
+    add_compile_definitions(AMINDS_SMP_BARRIER=1)
+endif()
+message(STATUS "R0536 barrier instrument: ${AMINDS_SMP_BARRIER}")
+
 # R0510-B: the vblank-aligned deferred flip. WITHDRAWN AS DEFAULT after the
 # 2026-10-02 sitting (release document: every resync waited a whole period,
 # flips late by up to a field across long machine steps, ratio 98, audio lead
@@ -310,6 +331,9 @@
     if(AMINDS_SMP_FAULT_TEST)
         string(APPEND _img_cfg " smp-fault-test=on")
     endif()
+    if(AMINDS_SMP_BARRIER)
+        string(APPEND _img_cfg " smp-bar=on")      # R0536: the image says which one it is
+    endif()
 endif()
 if(NOT AMINDS_IMAGE_NAME)
     set(AMINDS_IMAGE_NAME "unnamed-build")
@@ -532,6 +556,10 @@
     add_compile_definitions(AMINDS_BOARD_HASH=1)
 endif()
 message(STATUS "R0522 board hash image: ${AMINDS_BOARD_HASH}")
+# R0536 (ADR-0075 D1): after the ROM handling above, where AMINDS_KICKSTART_ROM is settled
+if(AMINDS_SMP_BARRIER AND NOT AMINDS_KICKSTART_ROM)
+    message(FATAL_ERROR "R0536: AMINDS_SMP_BARRIER=ON needs AMINDS_KICKSTART_ROM - the shadow barrier's hook is in the Kickstart stage's loop (a stale option must not silently do nothing).")
+endif()
 
 # R0374: the machine model, linked into kernel8.img for the first time.
 # src/machine is platform-independent by construction (ADR-0008), so it
@@ -657,6 +685,13 @@
     set_source_files_properties(smp_rpi4.c PROPERTIES COMPILE_OPTIONS "-fno-lto")
 endif()
 
+if(AMINDS_SMP_BARRIER)
+    # R0536 (ADR-0075 D1): core 0's side compiled WITHOUT LTO, as smp_rpi4.c is and for the same reason
+    # (tests/check_smp_barrier.sh reads the unit's object); smp_bar_worker.S is the workers' loop. Neither is in any OFF image.
+    target_sources(aminds_rpi4_boot PRIVATE smp_bar.c smp_bar_worker.S)
+    set_source_files_properties(smp_bar.c PROPERTIES COMPILE_OPTIONS "-fno-lto")
+endif()
+
 if(AMINDS_BOARD_HASH)
     # R0522 (ADR-0070 D2-D4): the buffer, and the shared record unit the host
     # tools link too; the build identity, regenerated on every build
```

The three new refusals' texts are the strings above; the fourth, the board hash, is R0535's own and fires through `AMINDS_SMP=ON` (the prototype configured it and it stopped with R0535's message). The Kickstart refusal sits after the ROM handling (`AMINDS_KICKSTART_ROM` is settled there), the others beside R0535's options. **With `AMINDS_SMP_BARRIER` OFF nothing in this file changes a compile definition, a source list or a flag**: the option is declared and one status message is printed (`R0536 barrier instrument: OFF`); the binaries, not the CMake log, are what §5.1 compares.

### 2.7 Other edits

- **`tools/check_rpi4_driver_syntax.sh`**: after R0535's three passes, `main.c` and `guest.c` with `-DAMINDS_KICKSTART=1 -DAMINDS_SMP=1 -DAMINDS_SMP_BARRIER=1`, and `smp_bar.c` with `-DAMINDS_SMP=1 -DAMINDS_SMP_BARRIER=1` (`guest.c` needs the Kickstart definition: `guest_run_kickstart` lives under it). Gate 3 confirms by running them that the three compile under the project's `-Wall -Wextra -Werror` flags.
- **Root `CMakeLists.txt`**: `add_test(NAME smp_barrier_check COMMAND bash ${CMAKE_SOURCE_DIR}/tests/check_smp_barrier.sh)`, `add_test(NAME smp_barrier_unit COMMAND bash ${CMAKE_SOURCE_DIR}/releases/R0536_Barrier_Instrument/tests/host/run_unit_tests.sh)`, and the two echo + run pairs in the `verify` tail, **with no parentheses or apostrophes in the echo text** (R0534's lesson, repeated at R0535).
- **`tests/check_smp_release.sh`** (R0535): **no edit.** Its header names `AMINDS_SMP` images; it passes on K-BAR objects as built. Gate 3 runs it on both build directories (§5.4).
- **Existing structural checks that read `guest.c` and `main.c` as text** (`check_component_observation.sh` R15, R17, R18; `check_kbd_reset.sh`; `check_input_boundary.sh`; `check_board_hash.sh`; `check_bus_discipline.sh`): **no edit**; Gate 3 runs them (§5.4). The prototype ran all of them: 0 failures with the hunks above; **one** (R15 (f), on a draft that named `pa_n` in `main.c`) failed and caused ADR D12.4.

---


## 3. The output

### 3.1 Grammar (K-BAR images only)

A boot is a **K-BAR boot** when its banner line (`=== Aminds IMAGE: <name> [<config>] ===`) has the token `smp-bar=on` in its configuration (` smp=on` is also there). The regular expressions below are the specification's; `releases/R0536_Barrier_Instrument/tests/host/check_log_grammar.sh` carries them **verbatim and includes R0535's G1-G5, ST, W1 and W2** (R0535's script is not edited; a K-BAR boot is also a K-SMP boot and must satisfy both). Prototype: the regexes below were run against the prototype's host output (one `B1`, eighteen `B2`, one `B5`, three status fields), all matched.

```python
N    = r"[0-9]+"
H16  = r"0x[0-9A-F]{16}"
VAR  = r"(?:rt|ping|star)-(?:mon|spin|dmb|sev)"
B1 = r"^\[BAR\] A id isar0=H16 ctr=H16 cntfrq=N cal_min=N cal_p50=N cal_max=N n=N$"
B2 = r"^\[BAR\] A VAR k=[123] w=[123]{1,3} n=N min=N p50=N p99=N max=N xd50=N xd99=N xdmax=N chk=(?:N|-) to=N$"
B3 = r"^\[BAR\] A VAR k=[123] w=[123]{1,3} void reason=(?:dead|timeout)$"
B4 = r"^\[BAR\] A void reason=(?:pmu|no-worker|ring)$"
B5 = r"^\[BAR\] B begin workers=0x[1-7] sched=AB13BA31 tmo_us=N cal=N$"
CPL  = r"(?:N|-)"
OFFF = r"N/CPL/N"                          # nf / cycles per line / lines
ONF  = r"N/CPL/N(?:/N){8}"                 # + nbv / xsv / x50 / x99 / xmax / lag / to / ms
TRI  = r"N/N/N"
BARF = r" bar: A=OFFF B=OFFF 1=ONF 3=ONF xd=TRI wt=TRI rl=N/N dead=0x[0-7]"
BARV = r" bar=void"
```
(`N`, `H16`, `VAR`, `CPL`, `OFFF`, `ONF`, `TRI` stand for their expansions above; the script spells them out.)

Per boot the checker requires:

- **A K-BAR boot**: R0535's rules for an ON boot; then **one contiguous run of `[BAR]` lines**, after the last `[SMP]` core line and before the first `[R0449 KS] t=` status line, which is either exactly one `B4` line, or one `B1` line, then variant lines (`B2` or `B3`, in the fixed order of §3.3, each `(name, w)` at most once), then one `B5` line; **every status line contains exactly one `BARF` or `BARV`, placed after its `ST` and after its `W1`s and `W2`s and before ` fifo_empty_drains=`**; `BARV` only in a boot whose run is a `B4` line; `B5`'s `workers` mask is a subset of the cores that arrived.
- **An OFF boot or a K-SMP boot** (no `smp-bar=on`): **no** `[BAR]` line and **no** ` bar:` / ` bar=` field. (R0535's own check of those boots stays.)
- A capture that ends before the first status line (a hang) passes if every line it has is in the grammar and in order; the verdict says so.

### 3.2 A shape example — NOT a prediction of values

The shape, produced by the prototype's host run (an Apple-core VM, 24 MHz counter, so the cycle figures are ticks; the values mean nothing for the Pi) and its formatter test:

```
[BAR] A id isar0=0x0021100110212120 ctr=0x000000009444C004 cntfrq=24000000 cal_min=0 cal_p50=0 cal_max=2 n=4096
[BAR] A rt-mon k=1 w=1 n=65536 min=3 p50=3 p99=8 max=2425 xd50=2 xd99=4 xdmax=887 chk=0 to=0
[BAR] A ping-spin k=1 w=1 n=65536 min=2 p50=2 p99=2 max=2126 xd50=2 xd99=2 xdmax=3 chk=- to=0
[BAR] A star-mon k=3 w=123 n=65536 min=4 p50=4 p99=16 max=6148 xd50=2 xd99=3 xdmax=2023 chk=0 to=0
[BAR] B begin workers=0x7 sched=AB13BA31 tmo_us=100 cal=0
... status line ... smp=3/3 wk=… bar: A=62/115000/19344 B=62/115010/19344 1=62/115020/19344/19344/7737600/408/416/416/1/0/3 3=62/115030/19344/19344/23212800/1216/1232/9000/2/0/4 xd=4/6/6 wt=44/48/48 rl=100000/9000 dead=0x0 fifo_empty_drains=…
```

(The last line's field is the formatter's output for hand-set counters, T8's golden.) On the board: 18 variant lines, `cal` in cycles, `tmo_us=100`, `workers=0x7`.

### 3.3 The boot after the lines

The order of lines in the `[BAR]` run is fixed: `id`; for each usable core `n` in ascending order, `rt-mon`, `rt-spin`, `rt-dmb`, `rt-sev` with `k=1 w=n`; then `ping-mon` and `ping-spin` with `w` = the lowest usable core; then, if cores 1 and 2 are usable, `star-mon` and `star-spin` with `k=2 w=12`; then, if all three are, `star-mon` and `star-spin` with `k=3 w=123`; then `B begin`. With all three workers there are **eighteen** variant lines. The run is printed while the machine does not exist yet; the Kickstart banner follows. The `t=` clock counts machine time, which starts after the run.

---

## 4. When something goes wrong; what Gate 1 built and measured

### 4.1 The failure table

| symptom | what it means | what the sitting does |
|---|---|---|
| a K-BAR boot with **no `[BAR]` line** | the stage never reached `smp_bar_part_a` (an earlier hang), or the option's code is not in the image | P6 fails; the last line printed names the position |
| `[BAR] A void reason=pmu` | `am_pmu_rpi4_begin()` returned 0 (the counters did not advance) | stop: the cycle counter is the instrument; a PMU defect is R0460's, not this release's |
| `… void reason=no-worker` | no usable worker: R0535's P1 has regressed | stop; R0535's record |
| `… void reason=ring` | `smp_bar_register_ring` was not called or its descriptor is invalid | a Gate 3 defect (B10) |
| a variant line `void reason=timeout` | a worker did not acknowledge within 2 ms before its first measured round, or a `MODE` switch failed; the worker is dead | **finding**: a lost or very late wake-up, or a worker defect; R-BAR-LOSTWAKE; `gate-deep-investigation` |
| `… void reason=dead` | an earlier variant killed the worker | follows from the line above it |
| `chk` ≠ 0 in any variant | **a stale or torn data cell was read after the sequence was acquired: the ordering failed, or the code is wrong** | **finding for the memory-model investigation**; stop; never "probably noise" |
| `to` ≠ 0 with n > 0 | some rounds timed out mid-variant | as for `void reason=timeout` |
| ` bar:` `to` ≠ 0, `dead` ≠ 0 | a worker missed the 100 µs bound in the shadow | P4 fails |
| `ms` above 1 % of `nbv` in a window | the worker found neither slot with the expected serial: the worker lags two lines, or `watch.serial − 1` is not the closed record's serial (ADR Context 6 is an inference from `bus_den_open`) | P4 fails; Gate 3's T7 and the live test check the inference on the host first |
| `rl=0/…` with rounds > 0 | the worker reads nothing | as above |
| `late` < `fields` in a window | the governor waited: the machine ran ahead of real time; the window is excluded | recorded (P5) |
| an R0535 `WARNING smp:` or a `[SMP] FATAL` | a fault on a worker or on core 0 | R0535's §4 table |
| a hang after `[BAR] B begin` (no further status line) | a defect in the hook, or a wait without its bound (J5) | stop; the last status line names the time |

### 4.2 What Gate 1 built and measured (all [prototype])

A scratch tree (`git archive 51f6b665`, two copies, base and edited) outside the repository; the edits are `docs/prototype/gate1_scratch.patch` plus the unified diffs of §2.5; the sources are the listings of §2.2-§2.4 byte for byte. **Nothing in the repository's `src/`, `tests/`, `tools/` or CMake files was edited.**

1. **OFF identity.** Built on both sides (`cmake -DCMAKE_TOOLCHAIN_FILE=… -DAMINDS_IMAGE_NAME=r0536-id`, `-j2`/`-j4`), `kernel8.img` **and** `aminds_rpi4_boot.elf` equal in every pair: **plain** 609,028 B (`9983fa9c419a71ac…`); **Kickstart bench** 891,956 B (`01ad4fa8a8586604…`); **K-SMP** 915,108 B (`697d1c3b7ea71133…`; with the *State of the Art* disk name 915,156 B, `65740a5dcd521b9c…`); **K-SMP-FAULT** 915,132 B (`358953eb44b926b2…`). The plain and Kickstart sizes equal R0535's Gate 3 figures (609,028 and 891,956). **The text-level proof, rule B11 (b), was also run on the five C and assembly files: each equals its base byte for byte once the gated blocks are deleted** (the script is in the scratch directory; Gate 3 writes it into `tests/check_smp_barrier.sh`). All six diffs have no removed line.
2. **K-BAR** (the §6.1 recipe): `kernel8.img` **941,156 bytes** (`dfbb7c3eb4db0d54…`), 26,000 more than K-SMP; `.text` +25.1 KB, `.bss` +14.5 KB (`aarch64-none-elf-size`); `smp_bar.c.obj`: `.text` 24,512 and `.bss` 14,432 bytes; `smp_bar_worker.S.obj`: `.text.smp_bar` 748 bytes. `nm -S`: `g_bar_ctl`, `g_bar_dat`, `g_bar_ack` 384 bytes each (`0x180`), `g_bar_ring` 128 (`0x80`), every one at a 128-aligned address (`g_bar_ctl` `0x6a4900`, `g_bar_ack` `0x6a4a80`, `g_bar_dat` `0x6a5c80`, `g_bar_ring` `0x6a6e80`).
3. **R0535's 30 rules, unedited** (`SMP_BUILD_DIR` = the K-SMP build, then the K-BAR build): **30 rules checked, 0 failed, no SKIP**, on both. The first prototype nested the barrier's `main.c` blocks inside R0535's `#ifdef AMINDS_SMP` ones and R7 failed; the three blocks were made separate.
4. **The boot-image check** (`tools/check_rpi4_boot_image.sh` on the K-BAR ELF and image): **40 PASS, 0 FAIL** (R0535's figure for its images).
5. **The other structural checks, unedited**: `check_pmu_confinement`, `check_component_observation` (all rows, including R15 (f) and R18), `check_kbd_reset`, `check_input_boundary`, `check_bus_discipline`, `check_board_hash`, `check_denise_process_structure`, `check_denise_structure`, `check_storage_confinement`, `check_uart_overrun`, `check_no_dynamic_allocation`, `check_input_integration`, `check_pointing_integration`, `check_fatfs_call_sites`, `check_hash_coverage`, `check_disk_sense_structure`, `check_blitter_structure`, `check_interlace_gating`, `check_display_window_spelling`, `check_disk_disclosure_spelling`, `check_drive_event_closure`, `check_fatfs_vendoring`, `check_vecmem_wraps`: **all exit 0** on the edited tree; `check_reference_frozen.sh` on the repository: "reference/ equals commit 8aa205e5 plus 2 correction(s)". The first prototype's `main.c` named Paula's `pa` and `pa_n` and **R15 (f) failed** (`pa@src/hal/rpi4/main.c:kernel_main occurs 1 time(s) and is not listed`): the finding behind ADR D12.4.
6. **The refusals fire** (scratch configures, `cmake -B … -S src/hal/rpi4`; line numbers are the scratch tree's): option without `AMINDS_SMP` (`CMakeLists.txt:254`); with `AMINDS_SMP` but without the ROM (`:561`); with the fault test (`:257`); with `AMINDS_BOARD_HASH` (R0535's own refusal, `:554`).
7. **The code runs.** The real `smp_bar.c` and the real `smp_bar_worker.S` (assembled with `-Dcntpct_el0=cntvct_el0`, the only change, because `CNTPCT_EL0` is not readable from user space there) over pthreads on this aarch64 host (4 vCPUs of a VM): Part A prints **18 variant lines, `chk=0` and `to=0` on all of them** with the timeouts relaxed to 10 ms and 50 ms (the VM preempts threads: in the one run made with the production 100 µs and 2 ms bounds a worker timed out in Part A and all three in Part B, which exercised the `dead` path and the `void reason=dead` lines), Part B runs 30,000 fake boundaries with `dead=0x0`, `ms=0`, `rl=206574/19908` (≈ 10.4 lines per round on the harness's fake record), `lag` ≤ 1 in the last run. This **is evidence for the protocol's logic and for the weak-memory ordering of O1-O3 on one real ARMv8 implementation (not this one)**, and none for any A72 figure. Its source is `docs/prototype/host_bar.c`.
8. **The formatter** (`smp_bar_status_field`) was run on hand-set counters (T8's three goldens, §5.3), and its output matches the §3.1 regexes.

---


## 5. Host-side validation (Gate 3 builds, Gate 4 runs)

### 5.1 J1 — the OFF images are byte-identical

`releases/R0536_Barrier_Instrument/tests/host/offbuild_identity.sh record|check` (the form of R0535's, `releases/R0535_Secondary_Release/tests/host/offbuild_identity.sh`): **records, before the first source edit of Gate 3 and on the base commit, the SHA-256 and size of `kernel8.img` and `aminds_rpi4_boot.elf` of four configurations built with `-DAMINDS_IMAGE_NAME=r0536-identity`** — plain (no waiver: R0535 resolved R-PLAIN-WERROR), Kickstart bench, **K-SMP** (`-DAMINDS_SMP=ON`) and **K-SMP-FAULT** (`-DAMINDS_SMP=ON -DAMINDS_SMP_FAULT_TEST=ON`), the Kickstart ones with the ROM — and, in `check`, rebuilds the four and compares. The base commit is the tree Gate 3 starts from (`base_commit.txt`), not `51f6b665` if anything lands before. **Gate 1's prototype did exactly this at `51f6b665` and all four pairs were equal** (§4.2 item 1); Gate 3 must show it again, because Gate 3's code is the Gate 3 author's, not the prototype's. Rule B11 is the second proof (by text).

### 5.2 The structural check, `tests/check_smp_barrier.sh` (new file): 17 rules, 49 mutants

Source-level rules read the files with comments stripped (the helper of `tests/check_smp_release.sh`, which Gate 3 may copy: new tests go in the release's own files, not appended to R0535's); **object-level rules read the real build's objects** — `SMP_BUILD_DIR` = a K-BAR build directory: `CMakeFiles/aminds_rpi4_boot.dir/smp_bar.c.obj`, `smp_bar_worker.S.obj`, `smp_entry.S.obj`, `aminds_rpi4_boot.elf` — and, without it, the cross toolchain compiles the units itself with the project's flags (`-c -O3 -mcpu=cortex-a72 -fno-lto -ffreestanding -fno-builtin -mgeneral-regs-only -std=gnu17`). **An object part that cannot run prints a separate `[SKIP]` line, never a silent pass, and Gate 4 accepts no SKIP** (ADR-0074 D12.1's discipline, R0535 C3). Rules that depend on `-O3` are written to survive it: the object rules look for **mnemonics and the symbol they sit in** (B2, B3, B5, B6, B7: an instruction set, a base register, a function that is `noinline`), never for "this load follows that one in a function the optimiser may inline or unroll"; the one ordering rule on compiled C (B6's source half) reads the *source* of `bar_publish`, and the object half checks only the one function the compiler is forbidden to inline (`bar_sev_publish`). A reordering the optimiser makes inside `bar_publish` is not a defect because every store in it is an `asm volatile` with a `"memory"` clobber, which the optimiser may not reorder (T4 shows the event order on the host seams).

| rule | kind | what it asserts | mutants (each must fail the rule) |
|---|---|---|---|
| **B1** includes | S | `smp_bar.c` includes exactly `<stdint.h>` `<stddef.h>` `"uart0.h"` `"smp_layout.h"` `"smp_rpi4.h"` `"smp_bar.h"`; `smp_bar.h` includes `"smp_layout.h"` and, under `#ifndef __ASSEMBLER__`, `<stdint.h>` `<stddef.h>`; `smp_bar_worker.S` includes `smp_layout.h` and `smp_bar.h`. No `aminds/` header anywhere in the three. | **M1** `#include "aminds/am_machine.h"` in `smp_bar.c`; **M2** `#include "aminds/am_denise.h"` in `smp_bar.h` |
| **B2** the worker's instruction set is closed | O | On the **real object** `smp_bar_worker.S.obj`: no `bl` `blr` `ret` `br` `svc` `hvc` `smc` `eret`; no `sev` `sevl`; no `dc` `ic` `tlbi`; no `stxr` `stlxr` `stxp` `ldxr` `ldxp` `ldadd` `cas` `swp`; **`mrs` only of `cntpct_el0`**, no `msr`. | **M3** a `bl` in the worker; **M4** a `sev` in the worker; **M5** `msr daifclr, #2` in the worker; **M6** `mrs x0, pmccntr_el0` in the worker; **M7** a `stxr` in the worker |
| **B3** the worker's stores are confined | O | On the same object: **every store** (`str` `stp` `stlr` `strh` `strb` and the others) **has base register `x10` (its acknowledgement cell) or `x26` (its own late record line)**; every `stlr` has base `x10`. The worker therefore cannot write the control cell, the data cell, the ring descriptor or any record (J6). | **M8** a store with base `x9` (the control cell); **M9** a store with base `x14` (the closed record); **M10** a store with base `x11` (the data cell) |
| **B4** the waiting disciplines have their shape | O | On the same object: exactly **one `ldaxr`**, followed by `cmp`, `b.ne`, `wfe`; exactly **two `wfe`**, each followed by the three-instruction wake count and a branch back; exactly **two `ldar`** (the spin and the `sev` loops); exactly **two `dmb ish`** (the `dmb` wait, after the sequence load; the `dmb` acknowledgement, before the store); **every branch to `bw_got` follows a `cmp x1, x27` whose load was an `ldar`, `ldaxr`, or a plain `ldr` followed on the taken path by `dmb ish`** (the acquire precedes every payload load). | **M11** `ldaxr` → `ldxr` (the monitor wait loses its Acquire); **M12** `ldar` → `ldr` in `bw_wait_spin`; **M13** the `dmb ish` of `bw_wait_dmb` deleted; **M14** the `wfe` of the monitor loop deleted |
| **B5** the acknowledgement is the last store | O | On the same object: in `bw_ack` the packed word's store is `stlr x0, [x10]` or (`dmb ish`, then) `str x0, [x10]`, and **every other store to `x10` precedes it**; no store follows it before `b bw_loop`. | **M15** the check word's `str x17, [x10, #BAR_A_CHK]` moved after the `stlr`; **M16** `stlr x0, [x10]` → `str x0, [x10]` in the monitor path |
| **B6** core 0's publish order, and the one SEV | S+O | Source (`smp_bar.c`, comments stripped): in `bar_publish` the stores of `CMD`, `A0` and `TPUB` **precede** the sequence store in every branch, which is `bar_stlr`, `bar_dmb_ish` then `bar_str`, or `bar_sev_publish`. Object (`smp_bar.c.obj`): **exactly one `sev` instruction in the file, inside the symbol `bar_sev_publish`, preceded in it by `stlr` then `dsb ish`**. | **M17** the sequence store before the payload stores; **M18** the `bar_dmb_ish()` deleted from the `dmb` branch; **M19** the `bar_dsb_ish()` deleted from `bar_sev_publish`; **M20** a second `sev` (an `asm` statement) in `smp_bar_boundary` |
| **B7** no read-modify-write | O | On `smp_bar.c.obj`: none of `ldxr` `ldaxr` `ldxp` `stxr` `stlxr` `stxp` `ldadd` `cas` `swp` (on this core the compiler lowers `__atomic` read-modify-writes to an exclusive loop). The worker's one `ldaxr` is B4's. | **M21** `__atomic_fetch_add(&g_bar.dead, 1, __ATOMIC_SEQ_CST)` in `smp_bar.c`; **M22** `__atomic_exchange_n(&g_bar.dead, 0u, __ATOMIC_SEQ_CST)` in `smp_bar.c` |
| **B8** PMU confinement | S | `smp_bar.c`, `smp_bar.h` and `smp_bar_worker.S` name no register of `check_pmu_confinement.sh`'s `PAT`; `am_pmu_rpi4_cycles_sync` is defined only inside an `#ifdef AMINDS_SMP_BARRIER` block of `am_pmu_rpi4.c`, and its `asm` string is `isb`, `mrs %0, pmccntr_el0`, `isb` in that order. The guard script and its allow-list are **not** edited and still pass. | **M23** `mrs pmccntr_el0` in `smp_bar.c`; **M24** one `isb` deleted from `am_pmu_rpi4_cycles_sync`; **M25** `am_pmu_rpi4_cycles_sync` moved outside its `#ifdef` |
| **B9** the hook's two sites | S | In `guest.c`: `smp_bar_boundary(` occurs **once**, inside `guest_run_kickstart`, inside the `AM_LINE_WATCH_LINE` block, **after `am_pmu_rpi4_poll();` and before the `AMINDS_BOARD_HASH` block**, under `#ifdef AMINDS_SMP_BARRIER`, with exactly the arguments `watch.serial, (b & AM_LINE_WATCH_FIELD) != 0u`; `smp_bar_part_a(pmu_ok)` occurs **once**, after `pmu_ok = am_pmu_rpi4_begin();` and before `am_machine_init(m)`; the include is once, under the same macro; no other `smp_bar_` name occurs in the file. | **M26** a second `smp_bar_boundary(` call; **M27** the first argument `watch.serial` → `m->timing.cck`; **M28** the hook before `am_pmu_rpi4_poll();`; **M29** `smp_bar_part_a(pmu_ok)` after `am_machine_init(m)` |
| **B10** `main.c`'s three blocks | S | In `main.c`: the include, the ring registration and `smp_bar_status_field()` are each **once**, each in its own `#ifdef AMINDS_SMP_BARRIER` block **not nested in any other `#ifdef`** (R0535's R7 reads the `AMINDS_SMP` ones); the registration follows `smp_rpi4_release_all();` in `kernel_main`; `smp_bar_status_field();` follows `smp_rpi4_status_field();` in `ks_on_status`; the ring initializer names `serial` `n` `n_words` `e` `words` and **none of `pa` `pa_n` `pa_digest`**. | **M30** the ring block nested inside `#ifdef AMINDS_SMP`; **M31** `offsetof(am_den_record_t, pa_n)` in the initializer; **M32** `smp_bar_status_field();` twice |
| **B11** OFF equivalence by text | S | For the six edited existing files (`smp_entry.S`, `smp_rpi4.c`, `am_pmu_rpi4.c`, `guest.c`, `main.c`, `src/hal/rpi4/CMakeLists.txt`): (a) **`git diff <base>` has no removed line**; (b) for the five C and assembly files, **deleting every `#ifdef AMINDS_SMP_BARRIER` block (keeping the `#else` branch where there is one, as in `smp_idle`) gives the base file byte for byte**; (c) for CMake, every added line is a comment, a blank, `option(AMINDS_SMP_BARRIER …)`, `message(STATUS "R0536 …")`, or lies inside an `if(… AMINDS_SMP_BARRIER …)` … `endif()` block (one nested in R0535's `if(AMINDS_SMP)` is allowed); (d) `AMINDS_SMP_BARRIER` occurs in no file outside these six and the three new ones (closed list). | **M33** an ungated statement added to `main.c`; **M34** an `#ifdef AMINDS_SMP_BARRIER` block in `boot.S`; **M35** the original body of `smp_idle` deleted from its `#else` branch |
| **B12** the untouched set and the model | S | Byte-identical to the base: `boot.S` `mmu.c` `mmu.h` `link.ld` `uart0.c` `uart0.h` `config.txt` `smp_layout.h` `smp_rpi4.h` `substrate_probe.*`, and `git diff --stat <base> -- src/machine include/aminds reference tests/check_smp_release.sh tests/check_pmu_confinement.sh tests/check_component_observation.sh` **empty**. | **M36** an edit to `smp_layout.h`; **M37** an edit to a file under `src/machine/` |
| **B13** the option and its refusals | S+fire | `option(AMINDS_SMP_BARRIER … OFF)`; the three new `FATAL_ERROR`s exist and **each fires in a scratch configure** (without `AMINDS_SMP`; without the ROM; with the fault test), and R0535's board-hash refusal fires with the option on; `smp_bar.c` is `-fno-lto`; the sources appear only inside `if(AMINDS_SMP_BARRIER)`; ` smp-bar=on` is appended to `_img_cfg` above the freeze. | **M38** default `ON`; **M39** the fault-test refusal deleted; **M40** `-fno-lto` deleted from `smp_bar.c`; **M41** `smp_bar.c` added unconditionally; **M42** the Kickstart refusal deleted |
| **B14** storage geometry | O | In the real K-BAR ELF (`nm -S`): `g_bar_ctl` `g_bar_dat` `g_bar_ack` are **384 bytes** each and `g_bar_ring` **128**, every address a multiple of 128, all in `.bss`; none of the four in a K-SMP ELF. | **M43** `aligned(64)` on `g_bar_ctl`; **M44** `g_bar_ack[SMP_NSEC + 1]` |
| **B15** ties of constants and text | S | `k_sched` and `k_sched_txt` agree (`A`=0 `B`=1 `1`=2 `3`=3); each of the four classes occurs twice, at one even and one odd index; `BAR_TAINT == BAR_PERIOD == 8`; the `_Static_assert`s of `smp_bar.h` and `smp_bar.c` are present; **`smp_bar_worker.S` contains no numeric offset into a cell** — every cell and ring offset is a `BAR_*` macro; each timeout divisor is defined once. | **M45** `k_sched` changed without `k_sched_txt`; **M46** `BAR_TAINT` 6; **M47** a literal `#0x40` in the worker in place of `BAR_C_CMD` |
| **B16** the console texts agree with the grammar | S | Every string literal `smp_bar.c` passes to `uart0_puts` or `bar_put_kv` is a literal piece of the grammar checker's token table (`check_log_grammar.sh`), so the C and the checker cannot drift. | **M48** ` bar: A=` → ` bar:A=` |
| **B17** no protected names | S | The three new files and `main.c`'s ring block name none of `pa` `pa_n` `pa_digest` `den_serial` `den_recs` `den_open` `bus` `fields_closed` (whole-word, comments stripped). | **M49** `den_serial` named in `smp_bar.c` |

Counts, from the table above and not from memory: **17 rules, 49 structural mutants.** R0535's own rules R1-R29 are **not** restated here (they pass unedited on K-BAR objects, §4.2 item 3), and the pre-existing checks of §5.4 are run, not copied.

### 5.3 The unit and live tests — `releases/R0536_Barrier_Instrument/tests/host/`

`test_smp_bar.c` includes `smp_bar.c` with `BAR_HOST_SEAM` defined and supplies, before the include, the seams (`bar_cyc` `bar_cnt` `bar_ldar` `bar_stlr` `bar_ldr` `bar_str` `bar_dmb_ish` `bar_dsb_ish` `bar_sev_insn` `bar_isar0` `bar_ctr` `bar_freq`) over a fake memory that backs the real `g_bar_*` symbols, a **fake clock that advances by a fixed number of ticks per call**, an **event log** (every seam call, with the cell and offset it touched), and a **scripted fake worker** (a function the fake `bar_ldar` of an acknowledgement word calls: it can acknowledge at once, after N polls, never, or with a wrong check word). `gen_golden.py` produces the goldens (event orders, the printed lines) independently of the C code. Every test runs under `timeout 20`.

| test | what it runs | expected |
|---|---|---|
| **T1** histograms | `hist_add` of 0, 7, 8, 4095, 4096, 100000 into a cycle histogram (512 buckets of 8) and of 0, 255, 256, 4095 into a tick histogram; `hist_pct` at 1/2 and 99/100; an empty histogram | counts per bucket; the overflow bucket holds 4096 and 100000 (cycles) and 256 and 4095 (ticks); `min`/`max` exact; the lower edge is held inside `[min, max]`; an empty histogram answers 0 |
| **T2** the schedule | `k_sched` over 8 fields | classes `A B 1 3 B A 3 1`; each twice; at one even and one odd index; equals `k_sched_txt` |
| **T3** `bar_wait` | acknowledged at once; after 5 polls; never, with a fake clock that returns 0, 1, 2, … on successive reads and a bound of 100: the return is 1 after exactly 64 × 101 = 6,464 polls (`t0` is the first read, each later check reads once, the 101st check sees an elapsed 101); the **32-bit wrap**: `want` = 2³², acknowledged word with sequence `0xFFFFFFFF` → not reached, with `0` → reached | return values and poll counts as stated; the `dmb` discipline adds one `dmb ish` after the load that succeeds |
| **T4** `bar_publish` | one call per discipline | event logs: `MON` — `str CMD`, `str A0`, `str TPUB`, `stlr SEQ`; `DMB` — the three `str`, `dmb ish`, `str SEQ`; `SEV` — the three `str`, `stlr SEQ`, `dsb ish`, `sev`; the sequence is always last and goes only to offset 0 of the control cell |
| **T5** a Part A variant | healthy scripted worker; a worker that returns a wrong check word in round 100; a worker that never acknowledges; a worker already in `dead` | a printed `B2` line with `n=65536` (256 warm-up rounds discarded), `chk=0`; `chk=1`; `void reason=timeout` and the `dead` bit set; `void reason=dead` and no seam call to that worker |
| **T6** `smp_bar_part_a` | `pmu_ok = 0`; `smp_rpi4_usable_mask` returning 0; the ring unregistered; all three usable | `B4` with `reason=pmu`, `no-worker`, `ring`; the full golden run of 1 + 18 + 1 lines in §3.3's order |
| **T7** `smp_bar_boundary` | 64 fields of 312 lines (a boundary per line, the last of each field flagged), the fake clock giving each class a distinct cost; the same with a status print after field 20; a serial that goes backwards; a worker that times out at boundary 5 | the shadow is published in classes `1` and `3` only, `1` to the lowest usable worker only, `3` to all; per-class `nf`, `cpl`, lines, `nbv`, `xsv` equal the goldens; **exactly 8 fields are voided behind a print**; a reset voids one field; the dead worker receives no later publish; `X` is the bracket minus `cal`, saturating at 0 |
| **T8** `smp_bar_status_field` | hand-set counters (the prototype's, §3.2); an empty window; `b_on` = 0 | the three golden strings of §5.3 below, byte for byte; the window is reset after the first; `bar=void` for the third |
| **T9** the grammar checker | the T5/T6/T8 goldens assembled into K-BAR, K-SMP and OFF boots; five malformed captures | accepted; rejected: lowercase hex in `isar0`; a `[BAR]` line after the first status line; ` bar:` before the `W1`s; ` bar:` in an OFF boot; a missing `dead=` |
| **T10** live (aarch64 hosts only) | `live_bar.c` (the prototype's `host_bar.c`, §4.2 item 7): the real worker over pthreads, the real `smp_bar.c`, timeouts relaxed, 20,000 fake boundaries on a real `am_den_record_t` ring | 18 variant lines, `chk=0`, `to=0`; `dead=0x0`, `ms=0`, `rl` rounds > 0; **prints `[SKIP]` on any other architecture, and Gate 4 does not accept a SKIP on the host that ran Gate 3** |

**T8's goldens** (verified on the prototype; `dead=0x0` is `bar_put_hex(g_bar.dead, 1)`):

```
 bar: A=62/115000/19344 B=62/115010/19344 1=62/115020/19344/19344/7737600/408/416/416/1/0/3 3=62/115030/19344/19344/23212800/1216/1232/9000/2/0/4 xd=4/6/6 wt=44/48/48 rl=100000/9000 dead=0x0
 bar: A=0/-/0 B=0/-/0 1=0/-/0/0/0/0/0/0/0/0/0 3=0/-/0/0/0/0/0/0/0/0/0 xd=0/0/0 wt=0/0/0 rl=0/0 dead=0x0
 bar=void
```

(inputs: `nf` 62 and 19,344 lines per class, `sumf` = lines × (115,000 + 10·class), `nbv` 19,344, `xsv` = 19,344 × 400 and × 1,200, 1,000 `X` samples in 400..416 and 1,200..1,232 plus one 9,000, ticks 3..6 and 40..48, `nls` 100,000 over 9,000 rounds; the second string is the same call after the reset.)

| mutant | the change | killed by |
|---|---|---|
| **U1** | the percentile's bucket index off by one | T1 |
| **U2** | the sequence compare done as a signed 64-bit difference instead of `(int32_t)` of the 32-bit one | T3 (the wrap case) |
| **U3** | `BAR_TAINT` 7 (one counted field too many after a print) | T7 |
| **U4** | class `1` publishes to every usable worker | T7 |
| **U5** | a dead worker is not excluded from later publishes | T5, T7 |
| **U6** | Part A compares the sequence but not the check word | T5 |
| **U7** | the status field omits `dead=` | T8, T9 |
| **U8** | a field that follows a status print is counted | T7 |
| **U9** | the histogram's overflow bucket indexed `nb + 1` | T1 |
| **U10** | `X` not calibrated (the bracket's `cal` not subtracted) | T7 |
| **U11** | the worker returns the XOR instead of the sum as its check word (needs an aarch64 host) | T10 |
| **U12** | the worker never stores its acknowledgement (needs an aarch64 host) | T10 |

Counts: **T1-T10, twelve unit/live mutants** (U1-U10 by seams; U11 and U12 only on an aarch64 host, and reported as SKIPPED, not killed, elsewhere). The mutation runner `mutate_smp_bar.sh` applies each structural mutant (M1-M49) and each unit mutant to a scratch copy, runs the rule or test it names, and requires it to fail; an unmutated copy passes first. **Total: 61 mutants (49 structural, 12 unit/live).**

### 5.4 The existing checks (run, not edited)

| check | expected on the K-BAR tree |
|---|---|
| `tests/check_smp_release.sh`, `SMP_BUILD_DIR` = the K-SMP build, then the K-BAR build | **30 rules, 0 failed, no SKIP**, both [prototype] |
| `tests/host/run_unit_tests.sh` of R0535 (T1-T18) | passes (it never defines `AMINDS_SMP_BARRIER`) |
| `tests/check_pmu_confinement.sh` | PASS, allow-list unchanged [prototype] |
| `tests/check_component_observation.sh` (all rows) | 0 FAIL [prototype] |
| the other `tests/check_*.sh` listed in §4.2 item 5 | all exit 0 [prototype] |
| `tests/check_reference_frozen.sh` | "reference/ equals commit 8aa205e5 plus 2 correction(s)" [read] |
| `tools/check_rpi4_boot_image.sh <elf> <img>` on the K-BAR build, on K-OFF and on K-SMP | 40 PASS, 0 FAIL on each [prototype for K-BAR] |
| `tools/check_rpi4_driver_syntax.sh` with the three new passes | passes |
| host `verify` (Release configuration) | rc 0; the Debug failure R-DEBUG-DENISE-MEMCMP is not this release's |
| the untouched-set intersection (`tests/host/untouched_set.sh`, base = Gate 3's) | empty (rule B12 is its structural half) |

### 5.5 No machine-visible change — shown, not asserted (Q3 (a))

| route by which a value could change | why it cannot | how it is shown |
|---|---|---|
| a worker writes machine memory | its stores are to its acknowledgement cell and its own late record line | B3, on the real object |
| a worker's read disturbs the machine | a read of Normal Write-Back memory changes cache state only; the values are discarded; a torn read changes only time | B3 (no store), B2 (no `dc`/`ic`/`tlbi`), ADR D12.3 |
| core 0's hook changes a model value | it has two arguments (the watch's serial, a flag), names no machine object, calls no model entry; its only branches are on its own counters | B9, B17, B10; R18 and R15 (f) run unedited |
| timing changes an input | live input is applied at the first step boundary at or after the line's start (§17.3); a hands-off sitting has none; the governor and presentation consume time, never feed the machine | the sitting is hands-off (§6) |
| the schedule depends on time | it is keyed to the field count | B15, T2, T7 |
| a shipped image changes | the option is OFF by default | §5.1, B11, B13 |
| the model or the Reference changes | no file under `src/machine/`, `include/aminds/`, `reference/` is edited | B12; `check_reference_frozen.sh` |

**The Oracle is not rerun** (no model file changes; R0535's precedent) and **no board hash part is made** (Q3 (a)); the host `verify` still runs. A model file edited later in the release would reopen this at once: B12 fails.

---


## 6. The board sitting (Francesco's; the Italian run sheet is written at Gate 4)

**Never attempted, simulated or reported by the session** (CLAUDE.md's named exception). Gate 1 specifies; Francesco sits.

### 6.1 The image, and the card

**One image: K-BAR** (Kickstart bench + `AMINDS_SMP` + `AMINDS_SMP_BARRIER`, the heaviest recorded workload on the card). Built from one clean commit, the Gate 3 commit, on the host (the recipe is R0532's `r0532-bench` K plus the two options; the cache of `build-r0532g3a2-bench` shows its flags):

```sh
cd /home/francesco/projects/Aminds
cmake -B build-r0536-k-bar-rpi4 -S src/hal/rpi4 \
      -DCMAKE_TOOLCHAIN_FILE="$(pwd)/tools/rpi4-baremetal.toolchain.cmake" \
      -DAMINDS_KICKSTART_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom \
      -DAMINDS_IMAGE_NAME=r0536-k-bar \
      -DAMINDS_DISK_IMAGE="State of the Art (Spaceballs).adf" \
      -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF \
      -DAMINDS_SMP=ON -DAMINDS_SMP_BARRIER=ON
cmake --build build-r0536-k-bar-rpi4 -j4
```

The banner's configuration must hold `kickstart=yes`, `smp=on`, `smp-bar=on` and `disk=State of the Art (Spaceballs).adf` (the capture is attributed by it; the Gate 4 notes record the image's size and SHA-256). **No other image is part of the rule** (no K-OFF, no K-SMP: no cross-image comparison, ADR Context 14); the session may offer the K-SMP image as an optional control for the layout lottery's size, and its numbers would be recorded, never used.

**The card**: `/aminds/disks/` holds exactly `State of the Art (Spaceballs).adf`, with exactly that name (the others in a folder, which the loader ignores: the arrangement of `NEXT_BENCH_SITTING.md` for R0532's sitting); the firmware files and `config.txt` unchanged since R0535's sitting (no `armstub*.bin`; the repository's `config.txt`).

### 6.2 Preconditions (gestures)

The capture open **before** power (picocom 115200 8N1, as R0535's captures; its header opens each file); **hands off**: no keyboard, no mouse, no joystick, nothing on the Pico; HDMI connected, nothing changed during the run; a cold start (power removed, then restored) for each boot; each capture stopped at **≤ 180 s from power-on** (R-UART-RX-DAMAGE: the RX damage began at 215-235 s in earlier captures).

### 6.3 Steps (per boot)

Power on; leave the machine alone; at about 175 s stop the capture; save as `logs/r0536_B<n>.log`. Two boots, same image, same card. Read the banner's configuration line in each capture before the next boot. Boot 1 and boot 2 differ only in power-on time and in the board's thermal state; the pair gives the **run-to-run spread** of every figure (part of the declared `δ`).

### 6.4 Before anything is committed (R0534's A9 rule)

`bash releases/R0536_Barrier_Instrument/tests/host/check_log_grammar.sh logs/r0536_B<n>.log` on each original **passes (P6)**; the committed copy keeps the provenance header of R0535's captures (image name, size, SHA-256, source commit, date, card state as reported, the saved name, NULs and CRs removed, nothing else), **without repeating the banner's configuration in the header** (R0535's lesson: ` smp=on` in a header reads as SMP output before a banner). Then `python3 -I -B releases/R0536_Barrier_Instrument/tests/host/bar_sitting_rule.py logs/r0536_B1.log logs/r0536_B2.log` prints P1-P6 and the recorded tables.

### 6.5 The pass rule — validity only, pre-declared, falsifiable

Steady state is **t = 65 … 120 s: 12 status windows per boot** (the status lines at `t=65s` … `t=120s`), the same `t=` in both boots. A window is **valid** (P5) when its `aw:` block has `late` equal to `fields` and its `throttled=0x00000000`.

| rule | holds when |
|---|---|
| **P1 release** | in both boots: `smp=3/3` on every status line; no `WARNING smp:`; no `[SMP] FATAL`; no `[SMP] core n: no arrival`; the three `[SMP]` core lines `arrived` |
| **P2 Part A complete** | in both boots: one `B1` line; **eighteen** `B2` lines in §3.3's order, each `n=65536`, `min ≤ p50 ≤ p99 ≤ max`, `xd50 ≤ xd99 ≤ xdmax`, `to=0`; then `B5` with `workers=0x7`; no `B3`, no `B4` |
| **P3 coherence** | in both boots: `chk=0` in every `B2` line that has a `chk` number (sixteen of the eighteen) |
| **P4 the shadow is sound** | in every valid window of both boots: `to=0` for both ON classes; `dead=0x0`; `ms` at most 1 % of `nbv` for each ON class; `nf` at least 40 for each of the four classes; `rl` rounds > 0 |
| **P5 windows** | in each boot at least **8 of the 12** windows are valid; P4 is evaluated over the valid ones |
| **P6 grammar** | `check_log_grammar.sh` passes on each original before anything is committed |

**Recorded, not judged** (the tables `bar_sitting_rule.py` prints): every Part A line (the round trips by discipline and core, the star's k-dependence, `ping`, `cal`, `x_d`), `isar0` and `ctr` decoded; per valid window and pooled: `cpl` per class, the **A/A difference** `cpl_A − cpl_B` (the declared `δ_C`), `C_1` and `C_3` by ADR D7.4's formula, `X`'s p50/p99/max per ON class, the mean `X` per boundary (`xsv/nbv`) and per line, `x_d`, `w_t`, `rl/rounds`, `lag`; the spread across windows and between the two boots. **No threshold on `C` or `X`, no attribution, no cross-image term**: R0532's pass rule grew to residuals and an attribution bill and needed six Gate 2 attempts; this one asks only whether the instrument measured soundly.

### 6.6 Predictions written down beforehand, and what each outcome means

Predictions (to be confirmed or falsified by the sitting; a falsified one is a **finding for Francesco**, not a failed release):

| # | prediction | source |
|---|---|---|
| Y1 | `ping-spin` and `rt-spin` (k = 1) p50 of **60-300 cycles** (40-200 ns at 1.507 GHz) | R0499 "40-200 ns per ROUND TRIP" [E] (`releases/R0499_Architecture_Decision/docs/architecture_decision.md:840-845`); Roadmap `:306` [I] |
| Y2 | every `rt-*`, `ping-*` and `star-*` p50 **under 1,507 cycles** (one microsecond) | Roadmap `:306`: "A barrier alone is expected to cost well under a microsecond on this cluster [I, unmeasured]" |
| Y3 | `rt-sev`'s `p99 − p50` exceeds `rt-mon`'s, and `rt-sev` p50 is not below `rt-mon`'s | S5 D1.7.1.5 (a recommendation, not a measurement) |
| Y4 | `star-mon k=3` p50 above `rt-mon k=1` p50 | Gate 1's expectation (more transfers); unsourced |
| Y5 | `isar0` bits [23:20] = 0 (no Atomic); `ctr` ERG = CWG = 4 | S1 §4.3.20 (RES0), Table 4-40 |
| Y6 | `X` per boundary with k = 1: p50 under 1,155 cycles (1 % of today's 115,500-cycle line) | Gate 1's expectation; unsourced |

| outcome | meaning |
|---|---|
| P1-P6 hold | the instrument is sound on this image; the numbers go to R0537 and R0538, which compute from them under Francesco's Q4 rule; **no go/no-go is made here** |
| P1 fails | R0535's release has regressed with the option on: stop; R0535's step markers diagnose |
| P2 fails with a `void` line | the line's reason names it (§4.1); `timeout` is the finding R-BAR-LOSTWAKE exists for |
| **P3 fails (`chk` ≠ 0)** | **a stale or torn data cell was read after the sequence was acquired**: the first observation of an ordering failure between cores on this A72, or a code defect; stop; `gate-deep-investigation` (Fable) for the one memory-model finding (G0 §7.2); never repeated until explained |
| P4 fails | `to`/`dead`: a lost or late wake-up (Fable); `ms`: the worker lags or the serial inference (Context 6) is wrong: T7 and the live test say which |
| P5 fails (fewer than 8 valid windows) | the governor waited or the board throttled: repeat the sitting; the cause (`late`, `throttled`) is in the capture |
| P6 fails | the capture is not committed; the grammar or the code is wrong |
| a falsified prediction | recorded with the number; a finding for Francesco |

## 7. How R0537 reuses the option; acceptance

### 7.1 R0537 on this option (Q5)

R0537, the line profile, keeps its own release, its own Gate 0 and its own ADR exception (E-PROF-style, inside `src/machine`, expiring); **its image is built on this option**: `-DAMINDS_SMP=ON -DAMINDS_SMP_BARRIER=ON` plus its own profile option, so that `X`, `x_d`, `C` and the per-process line costs are read **in one image** and R0538 decides from one sitting of it (ADR Context 14, R-LAYOUT-LOTTERY). What this release fixes for it: (a) the option name and its refusals (three new, the board hash's inherited); (b) the `[BAR]` run and the ` bar:` field are stable — R0537 may **add** a field after ` bar:` and boot lines of its own, and amends B16 and the grammar checker where they live if it does; (c) `smp_bar_boundary` is the shadow's hook and stays a core-0 function with no machine argument — R0537's per-line stamps (`B_N`, `D_{N−1}`, R-BAR-JOINT) are *its* design, taken where its ADR puts them; (d) the profile's own cost is in every class alike and cancels in `C`, but not in the absolute `cpl`; (e) R0537 is not covered by this release's determinism argument (it touches model files): its own B12-style rule replaces B12 for the files it names.

### 7.2 Acceptance (Gate 4)

- **A1** the blind Gate 2 passes and Francesco ratifies ADR-0075 (A-Q1, A-Q2 answered).
- **A2** `tests/check_smp_barrier.sh`: **17 rules, 0 failed, no SKIP**, on the real K-BAR build directory; `mutate_smp_bar.sh`: **61 of 61 killed** (U11 and U12 on an aarch64 host).
- **A3** the unit test T1-T9 passes; T10 passes on an aarch64 host.
- **A4** OFF identity: the four configurations equal the base (§5.1).
- **A5** R0535's 30 rules on the K-SMP and the K-BAR build; the existing checks of §5.4; the boot-image check on K-BAR.
- **A6** host `verify` rc 0 (Release); `check_reference_frozen.sh`; the untouched-set intersection empty.
- **A7** the Italian run sheet and the grammar tooling exist before the sitting; the image's size and SHA-256 are recorded.
- **A8** the sitting: P1-P6 hold on both boots; the two original captures are committed with provenance; the recorded tables are written; the predictions are marked confirmed or falsified.

## 8. R0535's review findings, and where this draft closes each

(From `releases/R0535_Secondary_Release/docs/gate2_blind_review_1.md`; a blind Gate 2 is asked to find what these did not.)

| finding | closed here by |
|---|---|
| **BL-1** a citation that does not carry its claim | every Arm quotation is in a committed excerpt and checked by `verify_quotes.sh`, including the **new** `ddi0487_md_hcr_el2_tid2_tid3.txt` for the one new claim (TID2/TID3 and the ID reads); where a rule is an *inference* from several excerpts (O2, O6, O7) it is graded [inferred] and K11 is marked supplementary |
| **BL-2** a ratified sentence changed without being named | the Amends list names ADR-0074 D7.4, D8.1, D8.3 and D10, ADR-0057 D2 and D6.0, R0460's interface block (and reads §7), ADR-0072 D9; each changed sentence is quoted and its annotation drafted |
| **BL-3** a ratification stated more broadly than given | Status line and the answers table: Francesco's six answers are decisions on G0's questions, **not** a ratification of this text; A-Q1 asks for that |
| **C1** copied constants without a checked tie | no layout constant is copied: the ring geometry is compiler-derived at run time (D12.2); the worker's offsets are macros shared with the C (B15); the field widths and the cell relations are `_Static_assert`ed; the schedule's text is tied to its table (B15); the console literals are tied to the grammar (B16) |
| **C2** counts that were not true; a rule with no mutant | the counts come from one table (§5.2: 17 rules, 49 mutants, each rule ≥ 1; §5.3: 12 more); the mutation runner requires each to fail |
| **C3** object rules fragile under `-O3` | §5.2's preamble: mnemonic-and-symbol rules only; the one function with a rule about order (`bar_sev_publish`) is `noinline`; the order inside `bar_publish` is made by `asm volatile` with `"memory"` clobbers; no SKIP at Gate 4 |
| **C4** a wrong statement in the text (the trap to EL1 vs EL2) | the one place a trap could occur (the ID reads) is argued from the excerpt, and the failure mode (no EL2 vector: a silent hang before the first line) is stated, not hidden |
| **C5** a rule's precondition not stated | B2.12.3's granule (4-512 words, "IMPLEMENTATION DEFINED") is quoted and correctness does not depend on it (ADR D5.3) |
| **C6** a prediction without its source | §6.6 gives each prediction its source or says "Gate 1's expectation; unsourced" |
| **C7** a wake source left out of a list | the barrier's wake sources are core 0's stores to the control line (the monitor), `SEV` (Part A), spurious events (tolerated); interrupts stay masked (R0535 D6.4), unchanged |
| **C8** the Release Document stale | updated in this Gate: the Gates table and the "Gate 1" section |
| **C9** comments the design contradicts | `am_pmu_rpi4.h`'s header ("every mrs/msr of the PMU is in this file and in boot.S") was already out of date after R0535; the new function is in this file; the header's comment is Gate 3's one-line fix inside the gated region of the file, or R-SMP-COMMENTS' owner's |
| **C10** an inferred claim stated as read | the lost-wake-up argument is [read] only as far as B2.12.6 and D1.7.1.1 go; the A72's behaviour is R-BAR-LOSTWAKE |
| **C11** a coupling to `mmu.c` not recorded | the barrier cells are `.bss`, Normal Write-Back Inner Shareable by `mmu.c`'s map exactly as R0535's stacks and late records are: **R-SMP-MAPCOUPLE (R0535) is extended in the ADR's Register** |
| **m5** a rule that cannot fail | every P-rule here can (§6.5); the predictions are named predictions |

## 9. Out of scope

Any machine work on a secondary; C on a secondary (Q1); the GIC and any interrupt unmasking (R0539, after a go); the per-process line profile and per-line pairs (R0537); the go/no-go computation and decision (R0538); the prefetch fields (R-SMP-PREFETCH); `L2ECTLR`/`L2ACTLR` (R-PROBE-L2CTL); lifting `-mgeneral-regs-only`; core 0's FP/SIMD (R-SMP-FP0); flipping `AMINDS_SMP` or `AMINDS_SMP_BARRIER` on by default (R-SMP-FLIP); a board hash part (Q3 (a)); any change to `reference/`, `src/machine/` or `include/aminds/`.
