# R0452 — Gate 4 result (2026-09-10)

Run by the `gate-new-mechanism-implementation` subagent (Opus 5)
immediately after its own Gate 3. The release document assigns Gate 4 to
the main session; see §7. The branch is `release/r0452-disk-sense-lines`
at `29ab5136`. Its model code is `1156b47c`; nothing after that commit
touches `src/` or `include/`.

**Baseline:** `origin/main` `01249ee5`, the branch's base, built from a
private detached worktree pinned at that commit. Both RPi4 images built
from it reproduce R0448's recorded hashes (`44c24df8…`, `b8fdb463…`).
`origin/main` has since moved to `f727d5a5` (R0450 and R0453 merged);
§6 is a trial merge onto it, reported for information.

**Every pre-declared oracle is exact. There is no oracle difference to
report.**

## 1. Acceptance 1: `verify`, goldens, frozen guests, `sizeof`

| oracle | reading | verdict |
|---|---|---|
| `verify`, default configuration | exit 0; **28,801** `[PASS]`, 0 `[FAIL]`, 132 suite RESULT lines ALL PASSED | PASS |
| `verify`, `CMAKE_BUILD_TYPE=Release` | exit 0; **28,801** `[PASS]`, 0 `[FAIL]`, 132 RESULT lines ALL PASSED | PASS |
| `verify` on the base `01249ee5` | exit 0; 28,694 `[PASS]`, 131 RESULT lines | reference |
| PASS-set delta, branch vs base | **+107 exactly**: the 103 `test_disk_sense` checks plus the 4 structural clauses. `comm` shows **no base PASS line missing** | PASS |
| the new suite and check inside `verify` | "Running Historical Boot - the disk sense lines…" → `103 checks in 11 cases`, ALL PASSED; "Running R0452 disk sense structural check…" → 4/4 PASS, in both configurations | PASS |
| host builds | 0 warnings under `-Wall -Wextra -Werror`, default and Release | PASS |
| goldens under `tests/machine/frozen/` and `tests/execution/` | **none regenerated or touched** (`git diff 01249ee5..HEAD` lists no golden). Every suite that compares against them passes in both configurations: the 15 audio, 23 Denise and 18 serial state goldens, the audio output golden, and the three `denise_trace_*` guests | PASS |
| `timed68k` (rulez) | **134,782,603** CCK, **26,916,013** steps, "unchanged since R0425", in both configurations | PASS |
| `busy68k` | **134,784,170** CCK, **26,885,971** steps, in both | PASS |
| `busyreal68k` | **134,784,170** CCK, **26,885,971** steps, in both | PASS |
| guest `.golden` records (`tests/execution/frozen/{rulez,busy,busyreal}68k.golden`) | all 20 per-line records of each run identical to the golden's, in both configurations | PASS |
| `execution68k` | "both guests matched their golden output" (`golden_smoke.txt`, `golden_suite.txt`), in both | PASS |
| guest binaries | the rebuilt `rulez68k.bin`, `busy68k.bin` and `busyreal68k.bin` are byte-identical to the frozen ones | PASS |
| `sizeof(am_machine_t)` | **1,320,176** before and after (also `am_chipset_t` 9,216, `am_cia_t` 52, `am_memory_t` 1,310,760; `offsetof(am_cia_t, port_a_input)` 48), at `-O0` and `-O2` | PASS |
| the two frozen single-TU harnesses (`test_collision_lut`, `test_denise_hoists`) | PASS in `verify`, both configurations, and the trapping link stubs were never reached (`gate3_notes.md` G3-1) | PASS |

## 2. Acceptance 2: ADR-0055 D6, the unmodified readiness instrument

- **Instrument:** `research/Historical_Boot_Readiness/tools/ks_dryrun.c`,
  git blob `56718b95`, identical to `01249ee5`'s. No forced bit.
- **Build:** `gcc -O2 -I include -o ks_dryrun research/Historical_Boot_Readiness/tools/ks_dryrun.c <build>/libaminds_machine.a -lm`,
  on this branch's default-configuration library.
- **ROM:** `/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom`,
  read in place (262,144 bytes, sha256 `ee05862d8102a084…`). Never copied.
- **Run:** 500 PAL frames, 4.0 s of host time.

**GO.** Frame 500:

```
[frame 500] cck=35412000 pc=FCC1E8 sr=0000 stopped=0 ovl=0 ciaA pra=FC ddra=03 ciaB prb=FF | dmacon=02D0 intena=602C intreq=00E0 adkcon=1100 bplcon0=0302 diwstrt=0581 ddfstrt=0038 cop1lc=000420 cop_pc=000422 color0=FFF color1=FFF | dsk_pt=000000 dsk_len=4000 dsk_sync=0000 dsk_lencnt=0000 | frames=500 nonblack_lines=150205 distinct_colours~1
```

`stopped=0 dsk_len=4000 bplcon0=0302 diwstrt=0581 pra=FC`, and the PC is
`$FCC1E8`, not the `$FC0F94` park. Every pre-declared GO term holds.

- **The implementation reproduces the measured design exactly.** All 113
  output lines (22 status lines, the step counts, the PC histogram, the
  last-4096-PC list, the copper list) are **identical** to
  `research/Historical_Boot_Readiness/runs/ks13_gated_500.log`, the
  pre-ratification run with the derivation emulated
  (`tools/ks_gated.c`). The only difference is the ppm-path line, since
  no ppm was requested.
- **Contrast (the same unmodified instrument on the base library):**
  `stopped=1 pc=FC0F94 dsk_len=9CBE bplcon0=0000`. That is D6's named
  NO-GO, the pre-ADR behaviour, and its frame-500 line is identical to
  `runs/ks13_18s.log`'s. The base also ends with `pra=FC`. D6's
  "ungated run ends at `F8`" refers to the unconditional-PA2 run
  (`runs/ks13_nodisk_10s.log`: `pra=F8`, alternative (A)), not to the
  no-drive base. So `pra=FC` distinguishes gated from *unconditional*
  PA2; it is the conjunction of the terms that distinguishes GO from the
  base. That reading is consistent with D6's text, and is recorded here
  so it is not re-derived.
- **Committed log:** `../tests/host/ks13_r0452_500.log`, with a
  provenance header. It holds register values, PC addresses and counts,
  and the copper list the ROM built in CHIP RAM at `$420`. That list is
  runtime pointers, and the same line is already committed in the
  research log. It holds no ROM bytes and no instruction words
  (milestone rule 1).

## 3. Acceptance 3: the C-4 evidence that no existing target stage's guest drives PB3 low

The reasoned claim, in the four parts R0449 Gate 2 attempt 3 C-4 (a)
names:

1. **ADR-0055's derivation changes a CIA-A PRA read only while CIA-B
   PB3's pin is 0.** With PB3 at 1 the derivation writes `$3C` under mask
   `$3C` over a field whose bits 2–5 are otherwise always `$3C`, so
   nothing changes. `test_disk_sense` cases 1 and 11 assert this.
2. **`verify`'s goldens and frozen guests, which include the target
   stages' guests, are bit-identical** (§1).
3. **The guests' sources contain no CIA-B access.** First grep, over
   `tests/execution/{busy.c,busy_real.c,rulez.c,scale.c,runtime68k.c,crt0.s,smoke.s,cpu_test_suite.c,link.ld}`:
   `grep -niE "bfd[0-9a-f]{3}|ciab|cia_b|0xbfd|\$bfd"` → **no hit**.
   Widened to any `$BFxxxx` address or CIA base,
   `grep -niE "0x0*bf[0-9a-f]|\$0*bf[0-9a-f]|bfe[0-9a-f]{3}|cia"` → one
   hit, a **comment** in `rulez.c:17`. No guest touches either CIA
   window.
4. **Host runs of each guest with a PB3 watch:**
   `../tests/host/pb3_watch.c`, log `../tests/host/pb3_watch.log`. The
   instrument loads each guest exactly as `am68k_timed_check` does and
   samples after every instruction: PB3's pin (through
   `am_cia_port_b_pin`), CIA-B DDRB/PRB, and CIA-A `port_a_input & $3C`.
   The last of these becomes `$38` only when a guest *read* of PRA ran
   the derivation with DF0 selected, so it directly measures whether the
   change reached a guest-visible value.

| guest (sha256) | target stage | end | PB3 low | DF0-selected PRA reads | CIA-B DDRB/PRB ever changed |
|---|---|---|---|---|---|
| `rulez68k.bin` (`b9137c74…`) | yes (`guest_image.h`) | STOP at 134,782,603 CCK, 26,916,013 instr. (the golden's figures) | **0** | **0** | no |
| `busy68k.bin` (`da85ec84…`) | yes (`guest_image_busy.h`) | STOP at 134,784,170 CCK, 26,885,971 instr. | **0** | **0** | no |
| `busyreal68k.bin` (`abe15d52…`) | frozen guest of `verify`'s trace oracle | STOP at 134,784,170 CCK, 26,885,971 instr. | **0** | **0** | no |
| `scale68k.bin` (`70c0f61a…`, rebuilt, equal to `guest_image_scale.h`'s sha) | yes | cap at 50,000,003 CCK (≈ 14 s, three and a half passes of its 4 s scale; the guest loops forever), 9,985,339 instr. | **0** | **0** | no |

**Conclusion (a reasoned claim, as C-4 (a) asks):** no existing target
stage's guest drives PB3 low or reads CIA-A PRA with DF0 selected, so
ADR-0055 changes nothing any of them can observe. This host evidence
stands in for adding the WITHOUT image to R0449's target session
(C-4 (b), not needed).

## 4. Acceptance 4: both cross builds

`cmake -B <dir> -S src/hal/rpi4 -DCMAKE_TOOLCHAIN_FILE=<repo>/tools/rpi4-baremetal.toolchain.cmake`,
for the base and the branch, default and `-DAMINDS_ENGINE_PROFILE=ON`:

| build | exit | `kernel8.img` | sha256 | warnings | RWX note |
|---|---|---|---|---|---|
| base, default | 0 | 528,152 B | `44c24df8d6390bb4…` (= R0448's) | 4 × `freestanding.c:113 -Wstringop-overflow=` + the lto-wrapper serial note | none |
| **branch, default** | **0** | **528,392 B** | `7e4107a0cedd36ac…` | **identical set** | none |
| base, profile | 0 | 531,356 B | `b8fdb4639f9c35c4…` (= R0448's) | same 4 + lto note | none |
| **branch, profile** | **0** | **531,612 B** | `57a9d791bc6158de…` | **identical set** | none |

**The difference is named** (`aarch64-none-elf-nm -S`, base vs branch):

- Under LTO none of the three new entries survives as a symbol. They are
  inlined into `timed_byte_read` (0x3C0 → 0x474, +180 B) and into the
  CPU handlers that inline the byte-read path: default
  `handle_addx_b_pd`/`handle_subx_b_pd` +20/+24 B; profile
  `handle_eori_b_ix`/`handle_eori_w_pd` +52/−4 B.
- One compiler-generated switch table is renumbered
  (`CSWTCH.177` → `.179`, `CSWTCH.211` → `.213`) at the same size.
- **No other symbol is added, removed or resized.** The image differs
  from the base only through ADR-0055's model change.

## 5. Diff scope (§6.5)

`git diff --stat 01249ee5..HEAD`:

- **Model:** `src/machine/am_cia.c` (+51), `include/aminds/am_cia.h`
  (+43), `src/machine/am_chipset.c` (+51), `include/aminds/am_chipset.h`
  (+34/−2; the declaration and G3-2's two bracketed annotations),
  `src/machine/am_memory.c` (+19).
- **Tests and build:** `tests/machine/test_disk_sense.c`,
  `tests/check_disk_sense_structure.sh`,
  `tests/machine/single_tu_link_stubs.c`, and `CMakeLists.txt` (+31/−1:
  the suite, the check, and G3-1's two stub lines).
- **This release's folder.**

No golden, no frozen file, no other model file, and nothing of R0450's
(`blt_start`, `blt_line_pixel`).

## 6. For the orchestrator's serialized integration (information, not an oracle)

A scratch trial merge of `29ab5136` onto the current `origin/main`
`f727d5a5` (R0450 and R0453 merged) was made in a throwaway worktree.
Nothing from it was committed or pushed.

- **One conflict, in `CMakeLists.txt`'s `verify` DEPENDS list.** R0450
  added `test_blitter_line_kickstart` on the same lines. The union
  resolves it:

  ```
              test_disk_dma test_disk_sense
              test_blitter test_blitter_line_kickstart
              test_denise_playfield test_denise_sprites
  ```
- **Auto-merged cleanly:** `am_chipset.c`, `am_chipset.h`, and every
  other file.
- **On the merged tree:** build with 0 warnings; `verify` exit 0,
  **28,868** `[PASS]`, 0 `[FAIL]`; `test_disk_sense` 103/103;
  structural check 4/4.
- **The unmodified instrument on the merged library, 500 frames:** GO
  again (`stopped=0 dsk_len=4000 bplcon0=0302 diwstrt=0581 pra=FC`),
  now with `dmacon=03D0 color1=000`. That is the hand-screen state D6
  records for the LINE-corrected library. This is R0450's acceptance,
  not this release's; it is noted because D6's GO terms still hold after
  R0450.

## 7. Deviations and process findings (recorded, not smoothed over)

- **Gate 4 was run by the Gate 3 subagent,** as the brief asked. The
  release document assigns Gate 4 to the main session. The results
  above are reproducible from the commands given; the orchestrating
  session may re-run any of them.
- **A contaminated first baseline, discarded.** My first "main" baseline
  was built out of tree from `…/scratchpad/wt-main`, another session's
  live worktree. It advanced during the run (`440be73d` at build time,
  `f727d5a5` now, with R0450/R0453 merged), so that baseline was not the
  branch's base. It showed two extra PASS lines, R0450's blitter
  clauses (7) and (8), and that is how it was caught. Nothing was
  written into `wt-main` (out-of-tree build). The baseline was redone
  from a private detached worktree pinned at `01249ee5`, and every base
  figure in this document comes from that one.
- **G3-1 (frozen single-TU harnesses) and G3-2 (two header
  annotations)** extend the change slightly beyond ADR-0055's listed
  surface. Both are recorded in `gate3_notes.md` §4.
- **Performance measurement: not run, and not part of R0452's
  pre-declared acceptance.** The reasons, recorded here rather than left
  as a silent omission (the 2026-09-04 real-time ruling):
  - the release adds no per-CCK work (E2 was rejected on exactly that
    ground);
  - the refresh runs only inside a guest read of CIA-A PRA;
  - the target stages' guests contain no CIA access at all (§3), so on
    them the added work is zero;
  - the images grow by 240/256 B of code.

  Whether a frozen-R0375-method measurement is owed for a Historical Boot
  release is the orchestrating session's or Francesco's call. It would
  run inside R0449's target session, since this release has none.
- **No Bare-Metal Target Validation was performed or simulated.** The
  release is host-only by its own document.
