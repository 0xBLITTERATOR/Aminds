# R0446 — Gate 4 (host) result, re-run on ADR-0054 D3 Amendment A1

Supersedes `docs/gate4_result.md` §§1–4 as the record of the **shipped**
form. That document's "spike (SHIPPED)" arm is the superseded per-period
`den_emit` form; it keeps its dated pointer here and stands as the record
of what was measured before the amendment.

Tree measured: `release/r0446-denise-deferred-quiet-run` at **`6639b26d`**
(= `d2c6e640` + `02afc81d` the model change + `6639b26d` the three
checks). Ratified authority: ADR-0054 "D3 — Amendment A1", RATIFIED by
Francesco 2026-09-10, including the one-time re-basing of D5's host floor.

**Every figure in this document is `MEASURED ON QEMU/M1`** — a virtualised
aarch64 host with 4 CPUs, not the A72 reference target. No figure here is
a target figure, and no Bare-Metal Target Validation was attempted,
simulated or approximated. D5's second A72 reading remains Francesco's.

---

## Verdict in three lines

- **Exactness: every oracle bit-identical.** Seventeen of the eighteen
  rows below read exactly what the amendment requires.
- **Performance under the RATIFIED re-based criterion: PASS.** busy_real
  **+4.63 %** against the prototype's **+4.60 %** in the same interleaved
  9-round run — 0.03 points apart, far inside either arm's own spread.
- **One row DIFFERS from "before" and is reported rather than waved
  through** (§4): the default cross build emits one linker diagnostic the
  pre-amendment default build did not. It is a segment-layout warning
  about an ELF the target never loads, it changes no modelled value, and
  under D5's *"any oracle difference → not shipped"* it is **Francesco's
  to read, not this Gate's to dismiss.** This Gate does not declare the
  release shippable and does not freeze anything.

---

## 1. Exactness — the full D5 oracle set on the amended tree

| # | oracle | reading | result |
|---|---|---|---|
| 1 | `cmake --build build --target verify` (default configuration, Debug) | exit **0**; 28,694 `[PASS]` lines, **zero `[FAIL]` lines** in 41,291 lines of output | **green** |
| 2 | the 24 `denise_state_*` goldens (`test_denise_quiescence`, harness syncing) | **24** distinct golden names, all 24 "reproduces BYTE FOR BYTE"; **NOT regenerated** | **exact** |
| 3 | `test_denise_trace` — busy_real | steps 2,000,000 · cck 10,026,364 · lines 44,169 · samples 2,006 · distinct 377 · **46,176 records** reproduce the frozen golden byte for byte | **exact** |
| 4 | `test_denise_trace` — busy | lines 44,169 · samples 2,006 · distinct 474 · **46,176 records** reproduce | **exact** |
| 5 | `test_denise_trace` — rulez | cck 10,015,197 · lines 44,119 · samples 2,006 · distinct 313 · **46,126 records** reproduce | **exact** |
| 6 | the pre-declared non-degeneracy floors (≥ 40,000 lines, ≥ 2,000 samples, ≥ 312 distinct) | 44,169 / 44,169 / 44,119 lines; 2,006 samples each; 377 / 474 / 313 distinct | **met, and identical to the pre-amendment figures** |
| 7 | `busy68k` | 20 lines, 26,885,971 steps, **134,784,170** colour clocks, ALL CHECKS PASSED | **unchanged** |
| 8 | `busyreal68k` | 20 lines, 26,885,971 steps, **134,784,170** colour clocks, ALL CHECKS PASSED | **unchanged** |
| 9 | `timed68k` (rulez, with R0365's identity assertion) | 20 lines, 26,916,013 steps, **134,782,603** colour clocks; the `grep -qF` identity assertion passes | **unchanged since R0425** |
| 10 | the cross-instance memcmps (4 full-struct + 2 prefix) | carried by `verify`; sprites, playfield, collisions and master clock all green, no `[FAIL]` anywhere | **hold** |
| 11 | `test_denise_hoists` (R0445's preserved reference) | Debug (inside `verify`) **PASS**; Release `-O3 -flto` **PASS** — D1 2,506,752 colour clocks, D2 all 65,536 `bplcon0` + 50,331,648 end-to-end cases | **PASS** |
| 12 | `bash tests/check_denise_structure.sh` | **18/18**, exit 0, 19 PASS lines (check 15 emits one per flag), with **8, 11 and 17 in their re-written form** | **PASS** |
| 13 | checks 8, 11 and 17 mutation-verified | **9 of 9** mutations detected, each by exactly the check named for it, one FAIL line each (`docs/gate3_amendment_a1_notes.md` §3) | **PASS** |
| 14 | `bash tests/check_no_dynamic_allocation.sh` | no `malloc`/`calloc`/`realloc`/`free` in `src/machine/` or `src/hal/` | **PASS** |
| 15 | `sizeof(am_machine_t)` | **1,320,176** (and `sizeof(am_chipset_t)` **9,216**), measured by compiling against `include/`; asserted at all three sites — `main.c`'s `_Static_assert(… == 1320176u)`, `main.c`'s prose, `mmu.h`'s prose — and the `_Static_assert` compiles in **both** freestanding cross builds | **held; no header change** |
| 16 | cross build, `src/hal/rpi4`, default | compiles, exit 0; `kernel8.img` **525,736 B** (pre-amendment branch tip 523,624 B) | **compiles**; warning set **differs by one linker diagnostic** — §4 |
| 17 | cross build, `src/hal/rpi4`, `-DAMINDS_ENGINE_PROFILE=ON` | compiles, exit 0; `kernel8.img` **529,828 B** (pre-amendment 528,948 B); warning set **byte-identical** to the pre-amendment tree's | **PASS** |
| 18 | Release `-O3 -flto -Wall -Wextra -Werror` build of `aminds_machine` | exit 0, **zero** warnings or errors | **clean** |

Rows 1–15, 17 and 18 are exact. Row 16 is the one difference, and §4 is
its full reading.

### How each was run

```
cmake -B build -S .                       # default configuration
cmake --build build --target verify
cmake --build build --target busy68k      # and busyreal68k, timed68k
bash tests/check_denise_structure.sh
bash tests/check_no_dynamic_allocation.sh
cmake -B <rel> -S . -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_C_FLAGS=-flto -DCMAKE_EXE_LINKER_FLAGS=-flto
cmake -B <werr> -S . -DCMAKE_BUILD_TYPE=Release \
      "-DCMAKE_C_FLAGS=-O3 -flto -Wall -Wextra -Werror" \
      -DCMAKE_EXE_LINKER_FLAGS=-flto
cmake -B <x> -S src/hal/rpi4 \
      -DCMAKE_TOOLCHAIN_FILE=tools/rpi4-baremetal.toolchain.cmake \
      [-DAMINDS_ENGINE_PROFILE=ON]
```

No golden was regenerated. `git status` on the branch shows exactly the
three files this Gate's two commits touch plus this release folder's own
new documents.

---

## 2. Performance — the RATIFIED re-based criterion

### The criterion, quoted

ADR-0054 A1, *"D5's host floor — stated plainly, and disposed of in
Francesco's hand"*, RATIFIED 2026-09-10:

> *D5's host floor is re-based for this amendment, as a one-time recorded
> exception with the motivation above, to its structural intent — the
> shipped form must read within noise of the prototype's own reading in
> the same interleaved run.*

The literal `+5 %` is the number that was re-based; the `+3.5 %` A72
threshold of D5's two readings is untouched and remains the ship gate.

### Method

Three arms **interleaved within each round** (base, a1, proto, then the
next round), **9 rounds**, guest `build/busyreal68k.bin` with the expected
output `"Amind Busy!!"`, wall clock by `time.perf_counter()` around the
whole process. Nothing else heavy was running (load average 0.52 at the
start; 4 CPUs, one process at a time). Raw samples:
`tests/host/gate4_amendment_a1_timing_raw.txt`.

- **base** — `…/scratchpad/b-base/am68k_timed_check`, main's merge base,
  Release + `-flto`.
- **a1** — this tree at `6639b26d`, built Release + `-flto` with the same
  flags. Its linked `den_flush` is **1,688 bytes** (`nm -S`, `0x698`) —
  the exact size the amendment records for V13, which is how this binary
  is known to be the measured form and not a re-typed cousin of it.
- **proto** — `…/scratchpad/b-s2-on/am68k_timed_check`, the research
  prototype, `-DAM_RESEARCH_DENISE_DEFER`. The arm the A72 read. Its
  `den_flush` is **1,840 bytes**, also the recorded figure.

**Identical workload, checked and not assumed:** every one of the 27 runs
reported `steps = 26,885,971` and `cck = 134,784,170` and
`ALL CHECKS PASSED`.

**Convention, stated because the record carries two.** "vs base" below is
`base_median / arm_median − 1`, a SPEED increase — the same convention as
`tests/host/amendment_a1_timing_raw.txt`, which is where the criterion's
`+4.77 %` and `+4.49 %` come from. `docs/gate4_result.md`'s own table uses
the other one (`1 − arm/base`, a wall-time reduction); the two are
indistinguishable near 1 % and differ a lot at rulez, so both are given
where it matters.

### The recorded run — busy_real, 9 rounds, medians

| arm | median wall | Amiga speed | vs base (speed) | vs base (reduction) |
|---|---|---|---|---|
| base | 4.8961 s | 7.7615× | — | — |
| **a1 (the shipped form)** | **4.6793 s** | **8.1210×** | **+4.63 %** | 4.43 % |
| proto | 4.6810 s | 8.1181× | +4.60 % | 4.39 % |

### All samples

```
base   4.9120 4.8913 4.8959 4.8907 5.0272 4.8976 4.8961 4.9042 4.8904
a1     4.6793 4.6792 4.6893 4.6786 4.7381 4.6779 4.6888 4.6986 4.6775
proto  4.6810 4.6749 4.6960 4.8159 4.6854 4.6748 4.6729 4.6715 4.6962
```

### The verdict

**PASS.** The amended tree reads **+4.63 %** and the prototype **+4.60 %**
in the same interleaved run: 0.03 points apart, against a spread inside
each arm of ~1.3 points (a1 4.6775…4.7381; proto 4.6715…4.8159). "Within
noise of the prototype's own reading in the same interleaved run" is
satisfied by a wide margin — the two arms' medians are closer to each
other than any single sample of either arm is to its own median's
neighbours.

Two facts stated plainly rather than left to be noticed:

1. **Neither arm clears the literal +5 %** on this host in this run (a1
   +4.63 %, proto +4.60 %). That is exactly the situation the disposition
   was written on — the floor's number was derived from a research host
   reading of +7.0 % that this host reproduces for neither arm — and it is
   why Francesco re-based the floor rather than waiving it.
2. **The superseded per-period form is a different population**, which is
   what makes the re-based criterion meaningful rather than a formality:
   `gate4_result.md` measured it at +0.43…+1.39 % across five runs of
   N ≥ 9, four points below both run-fill arms.

### The two secondary guests, one run each, for the record

| guest | arm | wall | vs base (speed) | vs base (reduction) |
|---|---|---|---|---|
| busy | base | 4.8627 s | — | — |
| busy | **a1** | **4.5525 s** | **+6.81 %** | 6.38 % |
| busy | proto | 4.5426 s | +7.05 % | 6.59 % |
| rulez | base | 3.1137 s | — | — |
| rulez | **a1** | **1.8498 s** | **+68.32 %** | 40.59 % |
| rulez | proto | 1.8475 s | +68.54 % | 40.66 % |

**busy is not a regression** — D5's other host condition, met with room.
rulez, the overwhelmingly idle display, is where the quiet run pays most,
and the amended form is now within a quarter of a point of the prototype
there too (the superseded form read 23.34 % reduction against the
prototype's 41.30 %).

---

## 3. What this Gate did NOT do

- **No Bare-Metal Target Validation.** Every figure above is host. D5's
  second A72 reading — two images from the `--no-ff` merge commit and its
  first parent, default configuration, busy_real swap, six `none` runs
  each, the median of six `wall_ms`, spike ≤ 96.5 % of base, the ±1-unit
  flatness and `throttled = 0x0` validity gates, identical `steps`/`cck`,
  the RAW UART capture as the evidence — is Francesco's alone and was not
  attempted, simulated or approximated.
- **No golden regenerated**, no merge, no push.
- **The release is not frozen.** Gate 5 is a separate, explicit step, and
  the finding in §4 is an input to it.

---

## 4. The one oracle row that DIFFERS, read in full

### What was compared

"Warning sets identical to before" was checked by building **both** cross
configurations from **two** trees — this one and the pre-amendment branch
tip `d2c6e640` in a throwaway worktree — with the same toolchain, the same
CMake invocation and no cache reuse, and diffing the warning lines with
the tree path normalised away.

| configuration | pre-amendment (`d2c6e640`) | amended (`6639b26d`) |
|---|---|---|
| `-DAMINDS_ENGINE_PROFILE=ON` | 4 × `-Wstringop-overflow=` in `freestanding.c:113` + 1 × `ld: … LOAD segment with RWX permissions` | **identical** |
| default | 4 × `-Wstringop-overflow=` in `freestanding.c:113`, **no linker warning** | 4 × the same, **plus 1 × `ld: aminds_rpi4_boot.elf has a LOAD segment with RWX permissions`** |

The four `-Wstringop-overflow=` warnings are pre-existing and unchanged in
both configurations. The single new line is a **linker** diagnostic, and
it appears only in the default configuration. It reproduces: the
pre-amendment default build was rebuilt from scratch a second time and
emitted no linker warning again.

### Why it appears — mechanism, not inference

From `readelf -lW` on the two `aminds_rpi4_boot.elf` files, with
`src/hal/rpi4/link.ld` in hand:

| tree / config | `.rodata` ends at | `.bss` starts at | program headers |
|---|---|---|---|
| pre-amendment, default | `0x0FFD68` | `0x100000` | **two** `PT_LOAD`: `R E` then `RW` |
| amended, default | `0x1005A8` | `0x101000` | **one** `PT_LOAD`, `RWE` |
| pre-amendment, profile | past `0x100000` | — | one, `RWE` (so it already warned) |
| amended, profile | past `0x100000` | — | one, `RWE` |

The image loads at `0x80000`. The pre-amendment default text + rodata came
to 523,624 bytes, ending at `0x0FFD68` — **664 bytes** short of `0x100000`,
where `link.ld`'s `ALIGN(4096)` then put `.bss` exactly on a 64 KiB
boundary, which is what let `ld` give it its own properly-aligned
`PT_LOAD` with `RW` permissions. The amendment adds **2,112 bytes** of
text, and it is not diffuse: in the same two cross builds
`den_flush.lto_priv.0` grows from **716 to 2,820 bytes** (`nm -S`,
`0x2cc → 0xb04`) — **2,104 of the 2,112**, the run fill widened and
unrolled into it, the rest alignment. So `.rodata` now ends at `0x1005A8`, `.bss`
lands at `0x101000`, that is not 64 KiB-aligned, and `ld` merges the two
into one segment — which is then `RWX` and draws the warning.

### Why it is not a defect, stated with its evidence

- **No overlap and no correctness change.** `__bss_start` / `__bss_end`
  move together; `boot.S`'s `bss_clear_loop` reads both symbols and is
  address-agnostic; `_stack_top` follows `.bss` in the script.
- **The target never loads this ELF.** The boot artifact is the flat
  `objcopy -O binary` image, and `.bss` is `(NOLOAD)`, so `kernel8.img` is
  exactly text + rodata: `0x1005A8 − 0x80000 = 525,736` bytes, which is
  the file size on disk. No zero padding was pulled into the image.
- **`PT_LOAD` permission flags are inert here.** The RPi4 HAL configures
  memory attributes itself in `mmu.c` (1 GiB Normal-memory blocks over
  `0x0`–`0xBFFFFFFF`); nothing consults the ELF segment flags.
- **No image-size budget exists to be broken.** No assertion, ADR or state
  entry constrains `kernel8.img`'s size; the profile image has been over
  1 MiB and warning-emitting for some time.

### Why it is reported anyway

D5's rule is *"any oracle difference → not shipped (a defect)"*, and the
brief for this Gate names "warning sets identical to before" among the
oracles. The rule exists so that a difference is read by Francesco rather
than classified away by the Gate that found it. This Gate's own reading,
offered and not acted on: this is a diagnostic about an incidental 664
bytes of headroom in the pre-amendment layout, not a difference in
anything the amendment models, and the natural dispositions are (a) accept
it, recording that the default RPi4 image has crossed 1 MiB, or (b) accept
it and add `-z separate-code`/an explicit `. = ALIGN(0x10000);` before
`.bss` in `link.ld` as a separate, non-R0446 change. **Neither was done
here**; the specification was not adjusted to make the row pass.

One consequence the target session should carry: the amended default
`kernel8.img` is **525,736 bytes** (pre-amendment 523,624; main 522,472).

---

## 5. Instrumental symmetry of D5's second A72 reading — unaffected

The amendment adds no header change, no struct field, no HAL surface and
no instrumentation. `sizeof(am_machine_t)` holds at 1,320,176 at all three
sites, so the `_Static_assert` and the two prose statements are untouched.
Both arms of the second reading are built the same way from the merge
commit and its first parent, so the `RWX` diagnostic of §4 — a property of
the amended tree in both arms of a *within-tree* comparison — introduces
no asymmetry between them.

And the argument the amendment makes for itself holds after measurement:
the first A72 reading (+6.81 %) was taken on a run-fill form, the
superseded D3 form was a different population four points away on the
host, and this form reads within 0.03 points of the prototype. The
shipping code is back in the population that passed the first reading.

---

*Gate 4 (host) re-run for ADR-0054 D3 Amendment A1, 2026-09-10, by the
`gate-new-mechanism-implementation` subagent (Opus). Host testing layer
only: no Bare-Metal Target Validation, and no freeze — Gate 5 remains a
separate, explicit step.*
