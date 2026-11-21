# R0563: Gate 1 revision 3, the specification delta for Gate 3 (ADR-0023 Amendment A3)

**Revision 4** (2026-11-21) applies Gate 2 attempt 1's conditions C-1..C-8 and notes N-1..N-9 (`docs/gate2_a3_blind_review_1.md`). The map is `gate2_response_a3_1.md`; changed places carry `[G2 C-n]` or `[G2 N-n]`.

**What this is.** A **delta** against `docs/gate1/spec_rev2.md`, the ratified A2 specification. Everything there stands unless a section below replaces it. The bounds are `amendment_draft.md` (A3, PROPOSED) and `analysis.md`.

**The tree.** The new machine only: `src/` and `include/`. `reference/` is not touched (D-A3.7, Q2 a).

**Line numbers** are those of `d55e59aa` (`origin/r0563-gate3`).

**The board is Francesco's alone.**

---

## 1. Names

| name | meaning |
|---|---|
| **sentinel** | `am_chipset_t.ipl_hold_until`. A window is open exactly when it is non-zero (D-A3.1). |
| **`ipl_clock_src`** | `const struct am_timing *`, wiring: the machine's `timing`. It is set by `am_chipset_attach_clock` at `am_machine_init` and is NULL for a standalone chipset (D-A3.3). |
| **I1** | `ipl_hold_until == 0 || ipl_hold_until > ipl_poll_cck`, A2's state, asserted in the Reference build (D-A3.2). |
| **N-3** | A2's `ipl_clock == timing.cck` at every step end (T14), asserted in the Reference build. |
| **ME** | Mask equivalence: `(ipl_wr_req_mask | ipl_wr_ena_mask) != 0` exactly when `ipl_hold_until != 0`, in both builds. |
| **fast path** | The poll with `ipl_hold_until == 0`. **slow path**: the poll with a window open. |

---

## 2. The change, function by function (new machine)

### 2.1 `include/aminds/am_chipset.h`

- `:2952` `uint64_t ipl_clock;` becomes `const struct am_timing *ipl_clock_src;`, in the same place.
- `:2954` `uint64_t ipl_poll_cck;` is deleted.
- `:2953` and `:2955-2958` are unchanged.
- The order stays: `clx_merged`, then the window, then R0559's two fields last (`am_chipset.c:5937`'s assertion).
- The block comment `:2920-2951` is rewritten for A3. The contracts `:3320-3375` are rewritten: `am_chipset_ipl_polled` "retires, stores nothing else".
- `am_chipset_attach_clock` is declared with the contract "wiring; once, by `am_machine_init`; survives reset".

### 2.2 `src/machine/am_chipset.c`

1. **`am_chipset_attach_clock(chipset, timing)`**, new. It refuses NULL arguments, like `am_memory_attach_timing` (`src/machine/am_memory.c:968-977`), and stores the pointer.
2. **`ipl_note_write`** (`:269-292`):
   - `:278`'s `ipl_hold_until <= ipl_poll_cck` becomes **`ipl_hold_until == 0u`**;
   - `:291` becomes `ipl_hold_until = now + AM_CHIPSET_IPL_WRITE_LATENCY_CCK`, with `now = (ipl_clock_src != NULL) ? ipl_clock_src->cck : 0u`.

   Nothing else in the body changes.
3. **`am_chipset_ipl_at`** (`:1069-1091`): **unchanged**. Its text stays equal to the Reference's.
4. **`am_chipset_ipl_polled`** (`:1094-1112`): `:1102` (`ipl_poll_cck = poll_cck`) is deleted. The retire `:1103-1110` stays.
5. **`am_chipset_reset`** (`:441-450`): the `ipl_clock` and `ipl_poll_cck` lines are deleted. The comment is reworded. `ipl_clock_src` is not touched.
6. **`am_chipset_tick`**: `:8088-8091` (the comment and the store) are deleted.

### 2.3 `src/machine/am_machine.c`

1. **`am_machine_init`**: `am_chipset_attach_clock(&machine->chipset, &machine->timing)` is called beside `am_memory_attach_timing` (`:114`), with its status checked.
2. **The poll** (`:465-484`) takes A3.3 D-A3.4's shape:
   - fast path: `level = machine->chipset.ipl`;
   - slow path: A2's sample, `am_chipset_ipl_at`, then `am_chipset_ipl_polled`, each status checked;
   - **`sample` is computed inside the slow path**;
   - the comment is rewritten.

   **Q1 b only:** the fast path calls `am_chipset_ipl()` (`am_chipset.c:1056-1066`) instead of reading `ipl`.
3. **`line_barrier`** (`:1307`): `LH(cs->ipl_clock); LH(cs->ipl_hold_until); LH(cs->ipl_poll_cck);` becomes `LH(cs->ipl_hold_until);`. `:1308` and group 1 (`:1296`) are unchanged.
4. **HASH-EXCLUSIONS** (`:1146-1230`) gains `*   am_chipset_t.ipl_clock_src - host pointer (wiring)`.
5. **`am_chipset_state_equal`** (`:1625-1645`): the range `[r1, t0)` becomes `[r1, k0)` and `[k1, t0)`, with `k0 = offsetof(am_chipset_t, ipl_clock_src)` and `k1 = k0 + sizeof(a->ipl_clock_src)`, `den_rec`'s own form (`:1630`) and the prototype's [G2 N-3]. The comment names the pointer beside `den_rec`.

### 2.4 Not changed

`am_bus.c`, `am_bus.h`, `am_memory.c`, the HAL (except its size pins, 4.3), and **all of `reference/`**.

---

## 3. Tests (written first; in R0563's own `tests/host/`)

### 3.1 `test_ipl_write_latency.c`, still ONE SOURCE BUILT TWICE

The accessor block (`:80-108`) gains the A3 branch for the new tree:
- `f_clock` reads `m->timing.cck`;
- `f_poll` does not exist.

**T7** (`:545-566`) names the five window fields, and, in the new tree, `ipl_clock_src == &g_m.timing`.

**T14 has two forms.** The Reference keeps N-3. The new tree checks:
- `ipl_clock_src == &timing` after `am_machine_init`, after `am_machine_reset`, and after the RESET instruction;
- that the tick changes no window byte while the window is closed. This is T-EQ's purity check widened from three reads to one tick.

### 3.2 T-EQUIV (new; ctest `ipl_write_latency_equiv`)

1. **I1, N-3 and ME after every step** of every trace program, in the Reference build. A violation prints `I1BAD`, `N3BAD` or `MASKBAD` and fails.
2. **ME after every step**, in the new build.
3. **Machine-level equality.** For each trace program, the new build's `machine_state_equal` against a second machine run in lockstep. The window fields compare by value and `ipl_clock_src` is skipped: two machines, two pointers. This tests 2.3 item 5.
4. **The corner** (`amendment_draft.md` A3.4): a bare `am_chipset_reset`, then a direct INTREQ write, then a poll. The new build asserts `ipl_hold_until == timing.cck + 3`. The case is recorded as A3's value; it is not compared with the Reference, where A2 stamps 0.

### 3.3 T-DIFF widened (`run_ipl_diff.sh`)

- The trace line (`:355-366`) prints `until=`, the four masks/olds, `req=`, `end=`, `intreq=` and `intena=`, which both trees carry. **`poll=` is removed from both trees.**
- **New programs:**
  - **RND4**: the CPU STOPs with every level masked off but one, while a Copper list writes INTREQ and INTENA. These are slow-path polls of a stopped CPU, D-A2.6, which the acceptance set never exercises.
  - **RND5**: random caller actions between steps: `am_bus_elapse(k)`, the untimed `chip_write` (`:263-266`) of INTREQ and INTENA, and an `am_machine_reset`.
- **Non-vacuity**, printed and asserted:
  - polls that took the slow path while stopped (RND4 > 0);
  - steps preceded by a caller elapse with a window open (RND5 > 0);
  - RND1's existing two counts.

### 3.4 `check_ipl_text.sh`, rewritten

The structural guard of A2's "same functions" (Gate 3 record section 3) becomes:
- `ipl_level_of` and `am_chipset_ipl_at` have **equal bodies** in both trees.
- `ipl_note_write` and `am_chipset_ipl_polled` are **equal except the declared lines**, given exactly in the script:
  - the merge test;
  - the clock read;
  - the deleted store.
- **Identifiers.** In the new tree's `src/` and `include/`, comment-blind, there is no `ipl_clock` and no `ipl_poll_cck` identifier. In the Reference both stay.
- **Wiring.** Exactly one call of `am_chipset_attach_clock` in `src/`, inside `am_machine_init`.
- **The pointer's scope** [G2 C-1]. In `src/` and `include/`, comment-blind, `ipl_clock_src` appears only:
  - in its declaration (`am_chipset.h`);
  - in `am_chipset_attach_clock`;
  - in `ipl_note_write`, where it is read once, for `->cck` only;
  - in `am_chipset_state_equal`'s `offsetof` and `sizeof`;
  - in the HASH-EXCLUSIONS comment line (read from the raw text, as `check_hash_coverage.sh` reads the table).

  No other member of `struct am_timing` is read through it. ADR-0033's START/VPOSR reasoning, that the chipset sees `timing->standard` only in the tick and `am_chipset_beam_read`, stays true.
- **The tick.** `am_chipset_tick` assigns no `ipl_` field.
- **The poll.** Its first statement after `cpu_word_cycles = 0u` tests `ipl_hold_until == 0u`. The slow path holds A2's sample, then the read, then the retire, in that order (M14).
- **A2's other checks** are unchanged: the constant, the three note sites, the stamp before each return, the one `am_bus_elapse`.
> **[Annotated by D-A3.8 (A3.3), the addendum to ADR-0023 Amendment A3 (R0563), RATIFIED by Francesco 2026-11-21 ("a: ratifico (Recommended)"); 2026-11-21.]** *D-A3.8 extends what this check holds: its item (7), the fourth declared exception. The Reference's `derive_ipl` is A2's wrapper exactly; the new machine's `derive_ipl` is `ipl_level_of`'s body with the five whole-statement substitutions S1-S5 (the signature, the INTEN gate, the store of 0 and return, the pending mask, the store of the level), each exactly once, everything else equal character for character; and its signature once. The mutants A3-7 (A3's wrapper restored) and A3-8 (the loop bound 14u -> 13u) must be killed by it.*

### 3.5 Mutants (`mutate_ipl_write_latency.sh`)

**M0-M15 run in both trees.** Where a mutant names a field the new tree no longer has, its new-tree form is:
- **M12:** the read stores into `ipl_hold_until`;
- **M13:** the retire compares `ipl_clock_src->cck`;
- **M15:** `ipl_clock_src` is not attached.

**New mutants, new tree only:**

| mutant | the edit | expected killer |
|---|---|---|
| A3-1 | the fast path ignores the sentinel (always `ipl`) | T1, T2, T3, T10, T13 |
| A3-2 | the fast-path test is `ipl_hold_until <= timing.cck`, which skips a read the sample still needs | T1, T2 (`cpu_req_cck < hold <= cck`) |
| A3-3 | the slow path without its retire | T13, RND1 trace, T-EQUIV 1 |
| A3-4 | the merge test `!= 0` | T4, T13 |
| A3-5 | `am_chipset_state_equal` without the pointer skip | T-EQUIV 3 |
| A3-6 | the clock read is `cck + 1` | T1, T3 |

Every mutant must be killed. A survivor stops the Gate. The killers listed are predictions; the measured killers are recorded.

### 3.6 Existing tests

Gate 3 runs the whole ctest, both libraries' targets included. **Expected to change:**
- the barrier pins (section 4);
- `check_hash_coverage.sh`, which must PASS with the new exclusion row;
- `check_audio_lazy_structure.sh` (a), the state-equal ranges: `aud_lazy_debt` is still named once, as the last range's end. Gate 3 confirms;
- (d), if it lists `am_chipset_state_equal`'s memcmp sites;
- R0563's text check (3.4);
- **every `machine_wiring_is_sound`** [G2 C-2]. Each file defining it gains `&& m->chipset.ipl_clock_src == &m->timing`. This is pointer IDENTITY, ADR-0025 Consequences' form (`docs/adr/0025-agnus-skeleton.md:362-375`, `:388-392`; the pattern at `tests/machine/test_machine_interrupts.c:250-264`). Gate 3 derives the list by `grep -rln "static int machine_wiring_is_sound" tests releases/*/tests`: 13 files at `d55e59aa` (`tests/machine/test_{timing_master_clock,machine_interrupts,machine_cia,machine_timed_bus,machine_boundary_poll,esync_access,agnus_skeleton,copper,disk_dma,audio_dma,sprite_dma,bitplane_dma,machine_skeleton}.c`). It fixes any stale count it touches. The predicate is what excludes the NULL state (D-A3.3); T14's new form (3.1) stays in addition.

**Expected NOT to change:** `test_machine_interrupts.c`'s amended 9, `test_copper.c:1571`, `test_agnus_skeleton.c:910`, R0530's three, and R0559's `test_audio_lazy_diff` and `test_audio_lazy_equal`.

**The reason for R0559's two tests, and for the bench in `test_audio_dma.c:1995`** [G2 C-3]. They tick a chipset with a private clock (`test_audio_lazy_diff.c:294-295` `g_clk`; `test_audio_lazy_equal.c:60` a caller's `t`; `test_audio_dma.c:1995` `&clock`, on a standalone bench). So A3 stamps a window at the attached clock, or at 0, where A2 stamped the tick's. None of them polls, so no sample reads a window, and they hash or compare only the eager `ipl` and the audio state (`test_audio_lazy_diff.c:185`). Their outputs cannot move (amendment A3.4, the precondition). Gate 3 re-greps `am_chipset_tick(` for a clock other than `bus->timing` and adds any other harness to this list with its reason.

**Watch item:** `releases/R0562_Core0_HAL/tests/host/test_digest_skip.c:238` copies a chipset with `memcpy`. A copy carries the pointer, which is harmless as long as nothing steps the copy. Gate 3 reads that test.

---

## 4. Expected hash, pin and size changes (exact)

### 4.1 The barrier hash

**Group 3 changes at every barrier, and so does the chained barrier hash.** Groups 0, 1, 2 and 4-7 are unchanged.

**Measured** on the prototype's AMBAR2 for R0522's T7(b) script: 18,720 barrier records. Every record differs in group 3 and in the hash. **No record differs in any other group** or in frame, vpos or line index (`ev/` in section 6).

If Gate 3 sees any other group move, it stops.

**alpha(A2) equality, the measured form of A3.4's induction** [G2 C-7]. Before the re-pins of 4.2, Gate 3 builds alpha(A2): `d55e59aa`'s tree with only `line_barrier`'s group 3 edited to drop `LH(cs->ipl_clock)` and `LH(cs->ipl_poll_cck)`. It then requires:
- **its complete AMBAR2 barrier stream to be byte-identical to the real A3 implementation's**, on R0522's T7(b) script and on the full lengths of the five titles (*Spooky Town* 18,500, *Eon* 5,700, *Workbench 1.3* 6,000, *Capricorn One* 12,000, *State of the Art* 12,800), serial schedule;
- the same on the cores schedule (`refexport_cores`), if its run is cheap; Gate 3 records which;
- F lines and END equal.

The reviewer's scratch run (`/home/francesco/aminds-build/r0563-g2a3-review/out/alpha_titles.txt`) gave:

| run | barrier stream sha256 |
|---|---|
| T7(b) | `227aa4b7…` |
| *Spooky Town* | `f420020d…` |
| *Eon* | `cefbcb1d…` |
| *Workbench 1.3* | `9d98b8a4…` |
| *Capricorn One* | `30c8ad5e…` |
| *State of the Art* | `fa49574a…` |

Every value is equal between alpha(A2) and the A3 prototype. A difference on the real implementation stops the Gate.

### 4.2 Pins re-pinned, only after the Oracle at epsilon = 0 passes

1. **`releases/R0522_Board_Hash/tests/host/test_board_hash.c:268`.** AMBAR2 sha256 `04f939eba5cb9b09516846cab6995dea6c971ed251b7bf8af24aefc713c1899f` -> **`227aa4b7fc38cdd1cb8417ab4141d79e0baf442a4229edebd7b00311b5a378eb`** (the prototype's value; the measured Gate 3 build reproduces `04f939eb...`). The manifest `ef63c0d6...` is **unchanged** (measured).
2. **`releases/R0559_Lazy_Audio/tests/host/r0559_copper_barriers.golden`.** The D and A lines. Counting the nine values after the `D`/`A` label: **value 1** (the barrier hash) and **value 5** (group 3: `17cf45f4038d216a` on D, `ab255632d6890b7c` on A) move. Values 2-4 and 6-9 (groups 0-2 and 4-7) are unchanged.
3. **`releases/R0562_Core0_HAL/tests/host/r0562_barrier_chain.golden`.** The columns are title, fields, barriers, chain digest and F-line digest. On all seven lines **the chain digest** (the fourth column) moves. The fields, the barrier counts and **the F-line digest are unchanged**.
4. **`releases/R0526_Denise_Record/tests/host/ref/reentry_r0563.txt`.** The `bars=` tokens of lines A, B and Z move. Every `rows=`, `n=`, `nb=` and `frames=` token is unchanged. R0563's own pin file is amended where it lives. An `_a3` suffix is not needed.

**No other committed artefact holds a barrier hash** (Gate 3 re-runs `grep -rln "\.golden\|barrier" --include=*.sh --include=CMakeLists.txt`, as spec_rev2 3.1 asks).

The board-hash H rows compare board with host computed by the same code, so **they hold no constant**.

The reviewer's grep [G2 N-9] confirms each pin value occurs in exactly one committed file: `a323270a…`, `e5a37eb0…`, `10cdb15a…`, `04f939eb…`, `17cf45f4…`. Nothing else holds a barrier constant:
- the board's frame hash folds rows only (`src/hal/rpi4/am_fb_rpi4.c:905`);
- the exporter dumps no chipset struct.

### 4.3 Sizes (host gcc 14.2, measured on the prototype; the board compiler's by the image build's own assertions)

| | A2 (Gate 3) | A3 |
|---|---|---|
| `am_chipset_t` | 600 | **592** (`ipl_clock_src` @560, `ipl_hold_until` @568, masks @576, `aud_lazy_debt` @584) |
| `am_machine_t` OFF | 1,486,096 | **1,486,080 (-16)** |
| `am_machine_t` AM_CORES | 5,060,736 | **5,060,736 (unchanged)** |
| `am_bus_t` OFF / CORES | 216 / 544 | 216 / 544 (unchanged) |

**Pins to move** (the OFF figure only; the CORES figure is re-checked by build, not assumed):
- `src/hal/rpi4/main.c:252` and its history paragraph `:239`;
- `src/hal/rpi4/mmu.h`'s annotation;
- `tests/machine/test_disk_drive.c`'s OFF pins;
- `tests/check_cores_default.sh` CD4;
- `tools/check_rpi4_boot_image.sh`'s BSS bound;
- `releases/R0543_Cores_Default_Flip/tests/host/mutate_default_flip.sh`;
- `releases/R0532_Window_Copy/tests/host/mutate_tier_check.sh`;
- the frozen view's R0563 layer, `tests/r0542_frozen_view.py`, with `tests/host/declared/src__hal__rpi4__{main.c,mmu.h}.patch` re-cut;
- CS7's declared hunks for the machine files, `declared/src__machine__{am_chipset.c,am_machine.c}.patch` and `declared/include__aminds__am_chipset.h.patch`, re-cut by the same edit script;
- B12 (`tests/check_smp_barrier.sh`): the machine's `am_chipset.c` and `am_chipset.h` sha256 re-pinned, the previous value on its line. The Reference's pins are unchanged.

The list is complete: `grep -rln 1486096` finds exactly these files [G2 N-9].

**Layout note** [G2 N-6]. On AM_CORES `sizeof(am_machine_t)` does not move. The members after the chipset (`bus`, `drive`, `denise`, `cores`) move by -8 bytes against A2, which is +24 against the shipped machine. The shared atomics are `_Alignas(128)` (`include/aminds/am_cores.h:71`; `am_denise.h:156-171`), so false sharing is unchanged; rule L arbitrates any other effect.

### 4.4 Unchanged, and checked as unchanged (a change in any one stops the Gate)

- every F line, S line and END of the regenerated three titles, against `golden/`:
  - `afad6b6db3edfa06`;
  - `c2ef45e269d68d29`;
  - `6bbc51705a9f06ba`;
- *Spooky Town*'s END `3b92cdefa8e8d178`;
- *Eon*'s F lines and END `51e1dc482773c21e` (5,700 fields);
- `golden/` itself, which is **not** regenerated (the Reference did not change);
- `reference/`:
  - the patch sha256 `6411b260...`;
  - `MANIFEST.sha256`;
  - `check_reference_frozen.sh` "plus 7 correction(s)";
  - T-REFGUARD;
  - R0540's `reference_identity.out`;
- the cores Oracle's barrier prefix equality (serial against cores: both are the new machine).

---

## 5. Performance acceptance (per PHASE, not per title)

**The error being fixed.** Gate 3's "about 0 % on *Spooky Town*" was a whole-title mean (record section 13). The failing phase is the stopped-CPU fields. Every criterion below is read on that phase, and the whole-title figure is reported only for context.

### 5.1 Static, on the board compiler's image (the acceptance criterion)
> **[Annotated by D-A3.8 (A3.3), the addendum to ADR-0023 Amendment A3 (R0563), RATIFIED by Francesco 2026-11-21 ("a: ratifico (Recommended)"); 2026-11-21.]** *From D-A3.8 the acceptance criterion for the board compiler's output is the STRUCTURE, `check_cck_structure.sh` (SC1 `enter_one_cck.part.0`, SC2 the hot functions), against a base pinned in the script (R0564's sat F *Spooky Town* image); by his Q2 b it is report-only in verify, and a DIFFERS obliges a *Spooky Town* rule-L row. The counts below are kept as context: they passed on A3 as sat, whose layout failed rule L.*

**The images of record** [G2 C-6]. The criterion is read on **every F image delivered to the sitting**: the single R0563 F image and, if stacked, the stack F image.
1. For each, Gate 3 rebuilds the image with `-g` by the investigation's recipe (`build_g.sh`). **That rebuild's `kernel8.img` sha256 must equal the delivered image's** (`identity.txt`'s method). A rebuild that differs is not evidence, and the row fails until it matches.
2. Each count is compared with **the same recipe built from Gate 3's base commit without A3**: the commit the A3 change is applied to, with the delivered image's configuration. It is not compared with the literals below. A release merged first (R0561's pending rebase, R0564 in the stack) then moves the base and not the criterion.
   > **[Annotated by D-A3.8 (A3.3), the addendum to ADR-0023 Amendment A3 (R0563), RATIFIED by Francesco 2026-11-21 ("a: ratifico (Recommended)"); 2026-11-21.]** *The structural check's base is not this one: it is pinned in `check_cck_structure.sh` (BASE_COMMIT `821139e1`, BASE_IMG `357b3311...`, BASE_ELF `fdeaf99e...`, the compiler line) and moves only in a release's freeze commit, by the rule of D-A3.8 item 4: to that release's own F *Spooky Town* image, when the check read PASS for it, or read DIFFERS and its sitting carried the *Spooky Town* rule-L row and rule L held. A merge alone does not move it.*
3. **The counts are taken by DWARF attribution**: the investigation's `attrib.py` (instructions per containing symbol, source file and source function, innermost decoded line). They are not taken by address range, because the scheduler interleaves the step's `cpu_word_cycles` zeroing into the poll (prototype: `8d9ac strh` between `ldr` and `cbnz`).

**The criteria (A3 against its base without A3):**
1. **The poll.** The instructions attributed to the poll's lines, `am_machine.c`'s fast-path test and `ipl` read plus anything attributed to `am_chipset_ipl*` on the fast path, are **equal in number to the base's** shipped-poll attribution (`am_chipset_ipl` plus its `machine_step` lines). That is 3 on the prototype and on the shipped image (Q1 a); **Q1 b:** base + 2.
2. **`enter_one_cck.part.0`**: **equal in instruction count to the base's**, with **no store to a window field**. On the prototype and the shipped image: 2,796.
   > **[Annotated by D-A3.8 (A3.3), the addendum to ADR-0023 Amendment A3 (R0563), RATIFIED by Francesco 2026-11-21 ("a: ratifico (Recommended)"); 2026-11-21.]** *An equal count is necessary and not sufficient: A3 as sat met it (2,796) with a different layout (456 instructions in changed regions) and failed rule L. D-A3.8 adds the structure, `check_cck_structure.sh` SC1.*
3. **`am_bus_cpu_cycle`**: equal to the base's (208 in all four images measured).
4. **R0559's `r0559_audio_loop_split`** passes (no audio split).
5. **Budget, stated as acceptance:**
   - **+0 instructions per stopped step and +0 per colour clock** on the no-window path;
   - per executed step, **at most +1 store** (the end stamp, D-A3.5);
   - per CPU bus cycle, **at most +1 store** (the request stamp).

   A miss on items 1 or 2 stops the Gate.

### 5.2 Host A/B per phase

The instrument is the investigation's `field_time.c` (`evidence/field_time.c`), run with:
- `taskset -c 3`;
- interleaved runs, at least 5 per variant;
- the minimum ns per field over the runs;
- base = the shipped machine (`main`, whose `src/` and `include/` equal `a2b1e900`'s), A2 = `d55e59aa`, A3 = the implementation.

**The phases are on *Spooky Town* (6,100 fields):**
- fields with steps >= 69,000 (the 68000 stopped all field);
- the period-1 fields 314-392 and their stopped subset;
- the t = 10 window (251-500);
- the t = 120 window (5751-6000).

The whole title is reported for context. *Workbench 1.3* (2,000 fields) is the instruction-heavy check for D-A3.5's residual.

**REPORT-ONLY, not a criterion** [G2 C-5, option (a)]. Revision 3 proposed "+1.0 % of base" on these phases. The reviewer showed it is below the instrument's resolution: within one regime (the 68000 stopped all field) A3 against base reads +0.65 % on 39 fields and -4.05 % on the other 72. That 4.7-point spread is code layout, and taking the minimum over runs does not remove layout bias.

**Why (a) and not (b).** Option (b) calibrates a threshold against a base-against-base layout perturbation. It would measure the layout spread of one perturbation, not of the change under test, and it still certifies nothing about the board. (a) is no weaker: the acceptance criterion is 5.1's static count on the delivered images against their base, and the reading is the board's rule L (5.3).

**So:** Gate 3 runs this A/B (at least 10 runs) and reports every phase beside A2's. A figure far outside the prototype's range (the stopped or period-1 sets above +3 %, A2's order) is a finding, recorded and explained. It is not a pass/fail line.

**The prototype already reads above +1.0 % on the period-1 set (+1.13 %)**; the stopped-all-field set reads +0.65 %. `domande.md` says so.

### 5.3 The board (Francesco's sitting: outlined, never done by the session)

- ***Spooky Town*'s rule L:**
  - `lead_min_us >= -5000` in every window, read by R0558's `rule_l_reader.py`;
  - `throttled` 0.

  This is the row's PASS.
- **For the record:**
  - the PMU instruction delta per step against the F1 boot at t = 10 and t = 120 (the investigation's method, `board_inst_delta_vs_steps.txt`). An **estimate, not a criterion** [G2 N-5], derived:
    - the t = 10 window has 10,667,684 steps, 8,907,664 of them stopped (the reviewer's count), so 1,760,020 executed, 16.5 %;
    - each executed step carries the end stamp (+1) plus the request stamp once per CPU bus cycle, taken as 2-4 bus cycles per instruction (not measured on this title), so +3 to +5;
    - that gives about **0.5-0.8 per step**;
    - the slow path adds 1,284 polls of about 50 instructions, under 0.01 per step.

    Expected about 0.5-0.8, against A2's 11.55 and 11.56. t = 120 is expected to be of the same order;
  - t = 10's `lead_min_us` beside the shipped reading's -1,810 us.
- **The image.** The sitting is read on the single-release image (R0563 alone), and on the stack image if he stacks it with R0564. R0564's own layout share was not excluded by the host investigation (the sitting notes, "R0564 alone").
- **The other rows** follow his standing skip rule (no row for a title whose PC pictures and sound equal a version already passed on the board):
  - *Eon* passed at boot 1 of 2026-11-21 on the stack image, so it is skipped if the Oracle shows A3's PC output equal to the stack's R0563 output. The prototype: F lines and END equal.
  - *State of the Art*, *Capricorn One* and *Workbench 1.3* follow R0563's run sheet as their own state stands.

### 5.4 Slow-path counts (a Gate 3 obligation) [G2 C-4]

Gate 3 instruments a scratch copy of the real implementation. The counters are never committed, and the F lines must equal the uninstrumented build's. On *Spooky Town*'s full 18,500 fields and *Eon*'s 5,700, it counts:
- level-changing notes;
- Copper notes;
- slow-path polls;
- slow-path polls while stopped.

Each is reported for the whole run and for each phase of 5.2 (t = 10, t = 120, period-1, stopped-all-field).

**The prediction**, from the reviewer's count on the prototype (6,100 fields, `/home/francesco/aminds-build/r0563-g2a3-review/out/count.spooky.txt`):
- 46,554 slow-path polls, equal to the notes;
- **0 while stopped**;
- 0 Copper notes;
- 1,284 in the t = 10 window and 1,305 in the t = 120 window.

**A non-zero "while stopped" count** is a finding for Francesco. It means the stopped path is not always the shipped path on that title. The amendment's A3.5 then cites the measured count.

---

## 6. The prototype's measurements (scratch, `/home/francesco/aminds-build/r0563-rev3-proto/`, never committed)

The prototype is a `git archive` of `d55e59aa` with **only** `src/machine/am_chipset.c`, `am_machine.c` and `include/aminds/am_chipset.h` edited as section 2. It has two simplifications:
- the pointer is assigned directly at the wiring site, not through an attach function;
- `test_ipl_write_latency.c` and the CMake definitions are adapted as in `analysis.md` section 6.

Its results, in `ev/`:
1. **`test_ipl_write_latency`**: 101 checks, 0 failures, in each tree (`t_new.txt`, `t_ref.txt`). The outputs are identical except the title line and T7's wording.
2. **`run_ipl_diff.sh`** (`ipl_diff.txt`): **R0563 IPL DIFF: PASS**.
   - T1, T2, T3, T6, T8, T13 (93,191 steps) and RND1-3 (150,000 each): **byte-identical** between the A3 new machine and the A2 Reference.
   - RND1 is not vacuous (425 open-window steps, 103 handler entries).
   - **0 `I1BAD`, 0 `N3BAD`, 0 `MASKBAD`** in the Reference build's traces of RND1-3 and T13.
3. **The five titles** (`titles.txt`; `refexport_new` A3 against Gate 3's `refexport_new`, F and END lines):

   | title | fields | result | END |
   |---|---:|---|---|
   | *State of the Art* | 12,800 | equal; equal to `golden/` | `6bbc51705a9f06ba` |
   | *Capricorn One* | 12,000 | equal; equal to `golden/` | `c2ef45e269d68d29` |
   | *Workbench 1.3* | 6,000 | equal; equal to `golden/` | `afad6b6db3edfa06` |
   | *Spooky Town* | 18,500 | equal | `3b92cdefa8e8d178` |
   | *Eon* disk A | 5,700 | equal, every frame's hash, so the wolf part's frames included | `51e1dc482773c21e` |
4. **AMBAR2** (R0522's T7(b) command; `t7b.*`):
   - Gate 3's build gives `04f939eb...`, its pin;
   - A3 gives `227aa4b7...`;
   - the manifest is `ef63c0d6...` in both;
   - only group 3 and the hash differ, in all 18,720 records.
5. **Sizes** (section 4.3): OFF 1,486,080; CORES 5,060,736; `am_chipset_t` 592.
6. **The board compiler's image** (`bg-rev3.dis`; GCC 15.2 `aarch64-none-elf`, F *Spooky Town* defaults, `-g`). It was NOT compared with a build without `-g`. The investigation's `identity.txt` shows `-g` leaves these trees' images byte-identical, and Gate 3's 5.1 makes that comparison part of the criterion.
   - **The poll's fast path is 3 instructions** (`8d9a8 ldr x1,[x19,#736]`, `8d9b0 cbnz x1`, `8d9b4 ldrb w0,[x19,#172]`; the `strh wzr,[x19,#784]` between them is the shipped `cpu_word_cycles` zeroing). The shipped image has `ldr w0,[x19,#168]`, `cbz`, `ldrb w0,[x19,#172]` (`evidence/shipped_poll_disasm.txt`).
   - **`enter_one_cck.part.0` is 2,796 instructions**, the shipped image's count (A2: 2,800), with no store to the window.
   - **`am_bus_cpu_cycle` is 208.**
   - `guest_run_kickstart.constprop.0` is 1,920 statically (shipped 1,848; A2 1,908): the out-of-line slow path, which runs only with a window open.
7. **The host A/B per phase** (`evidence/prototype_host_ab_per_phase.txt`). Base is the shipped machine; A2 and A3 are against it. The host was nearly idle (load 0.44-1.08).

   | phase (*Spooky Town*, 6,100 fields, 5 runs) | A2 | **A3** |
   |---|---:|---:|
   | fields where the 68000 is stopped all field, in the period-1 range (39) | +5.58 % | **+0.65 %** |
   | every field with steps >= 69,000 (111) | +4.60 % | **-1.86 %** |
   | period-1 fields 314-392 (79) | +4.32 % | **+1.13 %** |
   | the t = 10 window (251-500) | +2.09 % | **-1.14 %** |
   | the t = 120 window (5751-6000) | +1.25 % | **-1.43 %** |
   | whole title (context only) | +0.21 % | -1.37 % |
   | *Workbench 1.3*, 2,000 fields, 7 runs (the executed-step residual) | +1.26 % | **-2.29 %** |

   **Read.**
   - A2's figures reproduce the investigation's (+4.53 %, +3.28 %, +0.21 %; `host_field_time_ab.txt`) within about 1 point.
   - A3 is within host noise of the shipped machine in every phase. The noise is visible in A3 reading *faster* than base where both do the same work (fields under 20,000 steps: -1.35 %; *Workbench 1.3* -2.29 %), which is code layout, not the rule.
   - **Against revision 3's proposed +1.0 %:** the stopped-all-field set reads +0.65 %. **The period-1 set reads +1.13 %, above it.** Its non-stopped half reads +1.55 %, where the executed-step residual (D-A3.5) runs.
   - **Revision 4 makes the host A/B report-only** (5.2) on the reviewer's finding that a 1 % threshold is inside the layout spread (C-5). This is recorded so that the change of criterion is not read as a criterion relaxed to fit the prototype: the prototype's figure was known and is stated to Francesco (`domande.md`).

---

## 7. Order of work at Gate 3 (after his ratification)

**Integration** [G2 N-7]. R0561 (held, needs a rebase) and R0564 (in the stack) share the declared-hunk chains: CS7, the frozen view's layers and B12. Whichever merges second re-cuts them, under the protocol's serialized integration (`docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`). Section 5.1's base-commit comparison keeps the static criterion valid whatever the order.


1. The ratification's document edits: A3 appended to ADR-0023, and A3.6's annotations.
2. Tests first (section 3), with their fail-first evidence on the A2 tree.
3. The change (section 2).
4. The structural checks.
5. The mutants.
6. The Oracle on the five titles, serial and cores, against the unchanged corrected Reference.
7. Then, and only then, the pins (4.2) and the sizes (4.3).
8. alpha(A2) equality (4.1) before step 7's pins; the static budget (5.1) on the delivered F images against their base; the slow-path counts (5.4); the host A/B (5.2, report-only).
9. `verify` on a clean clone.
10. The run sheet for his sitting (5.3).
