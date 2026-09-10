# R0446 — Gate 4 (host) result

> **Dated pointer (2026-09-10):** the "spike (SHIPPED)" arm measured below is
> NO LONGER the shipped form. Under D5's failure branch Francesco chose
> option (b); ADR-0054 "D3 — Amendment A1" replaces the quiet run's
> per-period `den_emit` with `den_emit_run`. §§1–4 stand as the record of
> the superseded form; §5 is the re-attribution; Gate 4 is re-run in full
> on the amended form after ratification (`docs/gate4_amendment_a1_result.md`).

**Verdict: every exactness oracle PASSES; ADR-0054 D5's performance floor
does NOT.** busy_real gains **+1.05 %** against a floor of **+5 %**. D5's
failure branch applies verbatim — *"busy_real gain < 5 % with the helpers
→ recorded, and the choice between the prototype's own loop and not
shipping is Francesco's"* — and this Gate does not take that choice. The
shortfall is measured, attributed to a single named helper, and reported
with the one caveat that bears on the decision.

**Every figure below is `MEASURED ON QEMU/M1`** — a virtualised aarch64
host, not the A72 reference target. No figure here is a target figure.
The A72 has read the PROTOTYPE (+6.81 %, the first D5 reading, capture
`tests/target/02-*`); it has NOT read the shipped form. D5's second
reading, after this Gate and before ship, is what would.

---

## 1. Exactness — every oracle bit-identical

| oracle | result |
|---|---|
| `cmake --build build --target verify` (Debug) | **green**, exit 0, all suites |
| the 24 `denise_state_*` goldens (`test_denise_quiescence`) | **NOT regenerated**; all 24 reproduce byte for byte with the harness syncing |
| `test_denise_trace` — busy_real | 46,176 records reproduce the frozen golden byte for byte |
| `test_denise_trace` — busy | 46,176 records reproduce |
| `test_denise_trace` — rulez | 46,126 records reproduce |
| `busy68k` | **134,784,170** CCK, 26,885,971 steps — unchanged |
| `busyreal68k` | **134,784,170** CCK, 26,885,971 steps — unchanged |
| `timed68k` | **134,782,603** CCK, 26,916,013 steps — "unchanged since R0425" |
| `rulez68k` | ALL CHECKS PASSED, 134,782,603 CCK |
| `test_denise_hoists` (R0445's preserved reference) | PASS, Debug and Release `-O3 -flto` |
| cross-instance memcmps (4 full-struct, 2 prefix) | hold — sprites, playfield, collisions, master clock |
| `bash tests/check_denise_structure.sh` | **18/18**, exit 0 (19 PASS lines: check 15 emits one per flag) |
| `bash tests/check_no_dynamic_allocation.sh` | PASS |
| `bash tests/check_blitter_structure.sh` | untouched, still green (check 2 asserts it) |

The trace goldens were generated from **main before the change**, in
their own commit (`e7d50dbf`), and the test passed on the unmodified
engine before a line of the model moved. Their pre-declared
non-degeneracy floors and the actual figures:

| guest | lines (≥ 40,000) | samples (≥ 2,000) | distinct line hashes (≥ 312) | cck |
|---|---|---|---|---|
| busy_real | **44,169** | **2,006** | **377** | 10,026,364 |
| busy | **44,169** | **2,006** | **474** | 10,026,364 |
| rulez | **44,119** | **2,006** | **313** | 10,015,197 |

(The research's 8,000,000-step figures scaled predicted 44,169 lines,
2,006 samples and rulez's 313 exactly.) The compare path is
negative-controlled: one hex digit flipped in
`denise_trace_rulez.golden` is reported as "record 30001 differs" with
both records printed.

### `sizeof`, the compiler's figure

`sizeof(am_chipset_t)` **8,376 → 9,216** (+840: four scalars plus
`den_defer_load_idx[64]` and `den_defer_load_dat[64][6]`).
`sizeof(am_machine_t)` **1,319,336 → 1,320,176**. Measured, not
predicted; asserted at all three sites (`main.c`'s `_Static_assert`,
`main.c`'s prose, `mmu.h`'s prose) and confirmed by the aarch64
freestanding build, whose `_Static_assert` compiles.

### Builds

| build | result |
|---|---|
| host Debug (`verify`) | clean |
| host Release `-O3 -flto`, `-Wall -Wextra -Werror` | clean; **no new warning** (the single `-Wstringop-overflow=` in `test_cpu_dispatch_index.c` at LTO time is present on main's baseline too — pre-existing, verified by building it) |
| cross `src/hal/rpi4`, default | compiles; **warning set byte-identical to main's**; `kernel8.img` 522,472 → 523,624 B |
| cross `src/hal/rpi4`, `-DAMINDS_ENGINE_PROFILE=ON` | compiles; **warning set byte-identical to main's**; `kernel8.img` 527,516 → 528,948 B |

---

## 2. Performance — the D5 floor, and why it is missed

### Method

`cmake -B <dir> -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_FLAGS=-flto
-DCMAKE_EXE_LINKER_FLAGS=-flto`, then
`am68k_timed_check <guest.bin> "Amind Busy!!"` timed with
`time.perf_counter()`, arms **interleaved within each pass** (base,
spike, proto, diag — one after another, same guest, then the next guest),
**15 passes**, median of the 15. Identical guest workload in every arm:
the same frozen guest binaries, and every run reports the same
`colour clocks` line and `ALL CHECKS PASSED`. The Amiga-speed multiple is
38.001 s / wall (38.000 s for rulez).

The four arms:

- **base** — `main` (`b9758e98`; its `src/`, `include/`, `tests/` and
  `CMakeLists.txt` are byte-identical to the branch's merge point
  `a7de9639`), built fresh in its own worktree.
- **spike** — **the SHIPPED form**, this branch at `c86a2b94`.
- **proto** — the research prototype, `research/denise-s2-defer` at
  `06a666ec`, built with `-DAM_RESEARCH_DENISE_DEFER`. The arm the A72
  read.
- **diag** — **the attribution arm**: the shipped tree with `den_emit`
  swapped for the prototype's own loop inside `den_quiet_run`, and
  **nothing else changed**. Never committed; built from a detached
  worktree.

### The recorded run (15 passes, interleaved, four arms)

| guest | arm | median wall | Amiga speed | vs base |
|---|---|---|---|---|
| busy_real | base | 4.9555 s | 7.6684× | — |
| busy_real | **spike (SHIPPED)** | **4.9034 s** | **7.7499×** | **+1.05 %** |
| busy_real | proto | 4.7086 s | 8.0705× | +4.98 % |
| busy_real | diag | 4.7201 s | 8.0509× | +4.75 % |
| busy | base | 4.9015 s | 7.7529× | — |
| busy | **spike (SHIPPED)** | **4.7942 s** | **7.9265×** | **+2.19 %** |
| busy | proto | 4.5872 s | 8.2842× | +6.41 % |
| busy | diag | 4.5748 s | 8.3065× | +6.66 % |
| rulez | base | 3.1361 s | 12.1169× | — |
| rulez | **spike (SHIPPED)** | **2.4040 s** | **15.8067×** | **+23.34 %** |
| rulez | proto | 1.8410 s | 20.6415× | +41.30 % |
| rulez | diag | 1.8461 s | 20.5834× | +41.13 % |

Raw samples for every arm are in
`tests/host/gate4_timing_raw.txt`, committed with this document.

**busy is not a regression** (+2.19 %), which is D5's other host
condition, and it is met.

### Reproducibility across runs

Six independent interleaved runs were taken (N = 4, 9, 9, 9, 15, 15).
The shipped form's busy_real gain: **+4.26 %** (N = 4 — the shortest and
noisiest), then **+0.51 %, +0.43 %, +1.39 %, +0.46 %, +1.05 %** at
N ≥ 9. The prototype's busy_real gain over the same runs: **+4.53 %,
+5.38 %, +4.52 %, +4.29 %, +4.98 %**. The conclusion does not depend on
which run is read: the shipped form is around **+1 %**, the own-loop form
around **+5 %**, and the gap between them is around **4 points**.

### Attribution — it is `den_emit`, and only `den_emit`

The **diag** arm differs from **spike** by one thing: the four-line
`den_emit` loop in `den_quiet_run` replaced by the prototype's hoisted
loop. It recovers essentially the whole gap and lands within noise of the
prototype (+4.75 % vs +4.98 % on busy_real; +6.66 % vs +6.41 % on busy;
+41.13 % vs +41.30 % on rulez). So:

- **`den_window`, `den_load_words`, `am_chipset_denise_sync`, the
  landing log, the eighteen checks and the test syncs cost nothing
  measurable.** The whole D3/D4 apparatus except one helper is free.
- **`den_emit` costs ~3.7 points on busy_real and ~4.3 on busy.** The
  mechanism is the one ADR-0054 D3 named in advance: per period it
  re-introduces the `den_units` bound test and three stores reached
  through `chipset` into the loop the quiet run exists to collapse. The
  compiler cannot hoist `den_units`/`den_cur` out of that loop because
  the buffer stores (`uint16_t`, `uint8_t`) may alias them — they are the
  same types — so type-based alias analysis does not help, and the
  counter is reloaded and re-stored every period.

### The caveat that bears on the decision

**This host does not reproduce the research host's +7.0 % for the
prototype either.** ADR-0054's Context records the prototype at busy_real
+7.0 %, busy +8.1 %, rulez +43 % (`MEASURED ON QEMU/M1`). On this host
the prototype measures busy_real **+4.3…+5.4 %**, busy **+6.3…+6.6 %**,
rulez **+41.1…+41.8 %**. rulez and busy are close; busy_real is not.

The **+5 % floor was derived from the +7.0 %** ("the prototype's +7.0 %
less an allowance for `den_emit`'s per-period bound test and stores"). It
is therefore being applied on a host that does not show +7.0 % for the
arm the allowance was subtracted from — the prototype itself only just
clears its own floor here. That does not rescue the shipped form, which
is nowhere near +5 % on any run; it does mean the *size* of the allowance
was calibrated on a measurement this host does not reproduce, and that is
stated rather than left for someone to discover.

Two further facts for the decision:

1. **The A72 read the prototype, not the shipped form.** The first D5
   reading (+6.81 %, spike median `wall_ms` 28,023.5 vs base 30,071.0)
   was taken on `kernel8-S2-spike.img`, built from `c5449e66` — the
   **own-loop** form. The A72 has never run `den_emit`. The host says the
   two forms differ by ~4 points on busy_real; whether the A72 agrees is
   unknown and is exactly what D5's second reading would establish.
2. **The idle-display case survives the helper.** rulez, whose display is
   overwhelmingly idle, still gains **+23.3 %** with `den_emit`. The
   helper costs a fixed amount per emitted period, so it eats a larger
   fraction of the gain the more of the run is already cheap. Historical
   Boot's real software (Kickstart 1.3's blank border, Workbench's
   vertical blank) is the rulez-shaped population, not the busy_real one.

---

## 3. What this Gate did NOT do

- **No Bare-Metal Target Validation.** Every figure above is host. D5's
  second A72 reading (two images from the `--no-ff` merge commit and its
  first parent, default configuration, busy_real swap, six `none` runs
  each, median `wall_ms`) is Francesco's alone and has not been
  attempted, simulated or approximated.
- **No ADR amendment.** Taking the prototype's own loop would require
  amending ADR-0054 to re-decide checks 8 and 11 explicitly and to
  re-write check 8 so it sees the aliased stores — an evaded check being
  worse than an amended one (D5's own words). That is a ratification, and
  ratification is Francesco's.
- **The release is not frozen.** Gate 5 is a separate, explicit step.

## 4. The decision that is Francesco's, stated plainly

ADR-0054 D5 reserves exactly one choice for him, and the measurement puts
it in front of him now:

- **(a) Ship the shipped form as it stands** (+1.05 % busy_real,
  +2.19 % busy, +23.3 % rulez on the host; every invariant intact; every
  oracle exact), and let D5's second A72 reading decide — noting that the
  reading's own bar is ≥ 3.5 % on the target, which the host says this
  form is unlikely to clear on the busy guests.
- **(b) Amend ADR-0054 to adopt the prototype's own loop**, which the
  diag arm shows recovers the full gain, and pay its structural price
  explicitly: `den_hold` written at a second site (check 11 re-decided),
  the three buffers stored through pointer aliases (check 8 **re-written**
  to see them, not merely re-decided). The ADR names this branch and its
  price; taking it is a ratification.
- **(c) Do not ship**, and record the S2′ lever as not transferring
  through the invariant-preserving form — the R0439 precedent.

This Gate's own reading of the evidence, offered and not acted on: the
gain is real and large where the display is idle (rulez +23 %), and the
+5 % floor was written against a busy_real number this host does not
reproduce for either form. Option (a) with the second A72 reading as the
real gate is the least-committing of the three, and it is the one that
costs one boot rather than an ADR amendment.

## 5. Addendum (2026-09-09, after Francesco chose (b)) — the attribution re-checked from the other side

Before Amendment A1 was written, the main session re-checked §2's
attribution by moving regions of the PROTOTYPE file into the release tree
and vice versa (busy_real, interleaved, `-O3 -flto`, `MEASURED ON
QEMU/M1`; raw samples in `tests/host/amendment_a1_timing_raw.txt`):

| variant | busy_real vs base |
|---|---|
| release tree (shipped) | +0.4 … +1.2 % |
| prototype | +4.2 … +5.4 % |
| V5 — prototype `am_chipset.c` wholesale in the release tree | +4.7 % |
| V6 — prototype file with the release's den region (`den_window`/`den_emit`/`den_tick`/`den_quiet_run`) | +0.2 % |
| V7 — release without `am_chipset_denise_sync` | +0.85 % |
| V7b — release with the prototype's `den_flush` | +0.80 % |
| V8 — release with the prototype's reset/init | +0.61 % |
| V10 — release with the prototype's `den_quiet_run` verbatim | +4.4 % |
| V12 — release with `den_emit_run` (pointer stores) | +4.6 … +4.9 % |
| V13 — release with `den_emit_run` (indexed stores, Amendment A1's form) | +4.8 % |

The attribution stands, from both sides: the quiet run's per-period
`den_emit` call is the whole shortfall, and nothing else in the release
costs anything measurable. The linked `den_flush` is 708 bytes in every
slow build and 1,688–1,840 bytes in every fast one (`nm -S`): with the
run fill the compiler vectorises the three stores; with the per-period
call it does not.

One process defect is recorded here because it was recorded in the state
file first: the session's first round of "attribution variants" (an index
form, a pointer form, two inlining variants) had NOT actually changed the
quiet-run loop — their edit scripts had not applied — and the session
briefly recorded that the attribution "does not reproduce". The variants
above were verified by reading the built source before timing (`grep` of
the loop body in each worktree), and the state file entry was corrected
the same evening.
