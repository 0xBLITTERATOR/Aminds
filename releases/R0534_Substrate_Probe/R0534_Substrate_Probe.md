# R0534 - Substrate Probe: a read-only look at the firmware's state on core 0 (revision 2)

**Model in force: Sonnet** (Gate Model Policy default; R0533 recommended it; confirmed in
`docs/gate0_research.md` section 8, with two disclosed firsts: C executing at EL2, and a second,
conditional path in `boot.S` that sets its own SP and clears `.bss`, both in an OFF-by-default
diagnostic build). **FROZEN 2026-10-09 (Gates 0-5 complete; see the Gates table and "Result" below).** Gates 0 and 1 DONE 2026-10-08, revision 2 written 2026-10-08 after the
blind Gate 2 attempt 1** (`docs/gate2_blind_review_1.md`: PASS WITH CONDITIONS; BL-1 to BL-3, C1-C9).
Documents only: no `src/`, `tests/`, `tools/`, ADR, Manifest or Roadmap edit; `reference/`
untouched; nothing run on the board. Revision 1 of the three documents is committed (`a6776405`,
Gates 0-1) with the review (`f561d086`); **revision 2 is not committed**. Second release of
*SMP Substrate* (`SMP_SUBSTRATE_MILESTONE_STATE.md`), after R0533. Evidence:
`docs/gate0_research.md` (cited G0 section n), `specs/substrate_probe.md`, `docs/sources/`
(`verify_quotes.sh`: 133 checks, ALL QUOTATIONS PRESENT; `verify_stub_fragments.sh`: 35 checks,
STUB PIN AND FRAGMENTS VERIFIED). **No `src/` code is written before Francesco answers Q2.**

## Revision 2 - what changed, per finding

| finding | what changed | where |
|---|---|---|
| **BL-1** stub bytes in a committed log; scope | The probe prints raw only the words `0xD8`-`0xFF` (R0533's approved range) and a digest (FNV-1a 64) per window of the rest; the comparison computes the same digests over locally built open-stub variants; the committed log holds no stub or firmware byte beyond the approved words. **Q4** added; **Q3** widened to acquire, store, decode. | objective, Excluded, Q3, Q4; spec section 1 I7, 2.3, 3, 5, 6; G0 section 6 |
| **BL-2** R9 under LTO; R3b; the fragment; I2 | Probe unit built `-fno-lto`; R9 on the object, with a vacuity guard; shown by a scratch build with the project's flags (passes with `-fno-lto`, fails under LTO); R3b's false claim dropped, plain-pointer rule and mutant added; fragment content checked, five mutants; I2 restated truthfully. | Decision 8; spec section 1 I2, 2.4, 6.2, 6.6 |
| **BL-3** Q2 | Reposed with the four points and a recommendation; the fragment's lifecycle is a register row. | Q2, Decision 5, Register |
| **C1** | R0533's "both texts agree it is readable" added to the corrections. | Decision 6 |
| **C2** | DDI 0487 Issue M.d read (pdfminer, outside the tree) for the points listed; short excerpts with pages in `docs/sources/`; "no PDF tool is installed" corrected. **Result: V6 `CPTR_EL2` and V8 `CPACR_EL1` are no longer Class A** (the architecture's `CPTR_EL3.TCPAC` is wider than the TRM's): new Class B3. Unreadable points are register rows. | Decision 3 and 7, Register |
| **C3** | Rows: R-PROBE-FRAGMENT, R-PROBE-TCPAC, R-PROBE-ABORT; R-PROBE-FWREV's trigger made concrete. | Register |
| **C4** | Order B2, B3, B1; `CBAR_EL1` in B1 with its own marker; Class A step markers; "flushed" reworded; "a lost sitting". | Decision 3; spec 2.3, 4 |
| **C5** | Q1 and A1 qualified. | Q1; spec 6.1, 8 |
| **C6**, **C7**, **C8** | Per-build windows and "expected"; V16/V10/V5 rows and the stub-hypothesis table; read-order mutant and the other test gaps. | spec 3.4, 5, 5.1, 6 |
| **C9** | "No new ADR" to be recorded in the milestone state at the freeze. | Gates, Gate 5 |
| minor notes | "nothing committed" corrected (above); CMake line references re-read (`:257-260`, `:261`); `sweep.py` stated as not in the tree; R9's parenthesis rewritten; the prefetch-field reading is a state reading. | above; G0 section 13; spec 2.4, 6.2, 5 |

## Release definition (Manifest 28.3)

- **Objective:** convert R0533's hypotheses about the firmware's state into observations,
  before R0535 writes any: on core 0, at EL2, at boot, read and print `SCTLR_EL2`, `HCR_EL2`,
  `CPTR_EL2`, `ACTLR_EL2`, `CPACR_EL1`, `CLIDR_EL1`/`CCSIDR_EL1` (L1D, L1I, L2), `CBAR_EL1`,
  `CPUECTLR_EL1`, `CPUACTLR_EL1`, `L2CTLR_EL1`, `MIDR`/`MPIDR`, the spin-table words
  (`0xD8`-`0xFF`, raw), a digest per window of the stub's low 512 bytes (never the bytes), and
  six GIC-400 ID and control words.
- **Expected outcome:** a capture from one sitting that settles R-SMP-GICREV, R-SMP-L2,
  R-SMP-PREFETCH (the state), evidence for R-SMP-LOADADDR, and core 0's half of R-SMP-STUB (which
  stub runs: the digests against the pinned source, and the stub-hypothesis outcome of
  spec 5.1).
- **Affected subsystems:** the board layer only: a new `src/hal/rpi4/substrate_probe.c/.h`, a
  conditional `boot.S` fragment, the board `CMakeLists.txt`, one structural check. Nothing the
  machine computes.
- **Excluded:** releasing a core; any write to system state (one cache selector, restored);
  vectors, stacks for other cores, FP/SIMD enable (R0535); the interrupt controller beyond six
  read-only words (R0539); the firmware revision; **printing, storing or decoding the raw low
  memory beyond `0xD8`-`0xFF`** (Q3, Q4); a benchmark; an ADR.
- **Machine configuration baseline:** unchanged (Amiga 500 OCS PAL; the machine is not touched).
- **Validation expectations:** spec section 6 (identity of the OFF images by hash, the Kickstart
  bench configuration required; structural check R1-R10 with twenty-three mutants; a host unit
  test T1-T12 driving the same file through seams; the existing boot-image, syntax and
  PMU-confinement checks; host `verify`) and the board sitting of section 7, whose capture must pass
  a grammar check before it is committed.

## Decisions taken at Gate 0

1. **The image:** a build option `AMINDS_SUBSTRATE_PROBE`, OFF by default, shipping nothing in
   any normal image (ADR-0057 D6.0 puts any permanent change to what every image prints to
   Francesco; his 2026-09-24 "riduci al minimo le evidenze di boot"; precedent `AMINDS_VSYNC_PROBE`;
   Manifest 15.7/23.3). The probe image is the plain image (no ROM, no disk) built with it ON.
2. **Where it runs:** `kernel_main` runs at EL1, after `boot.S` has dropped from EL2, so the
   EL2 registers (and `CPUECTLR_EL1` through them) are unreachable there. The probe is a C
   function called from `boot.S` on the EL2 path before the first EL2 write.
3. **Safety (revision 2):** Class A is what the sources read show to be ungated (the ID
   registers, EL2's own `SCTLR_EL2`/`HCR_EL2`/`ACTLR_EL2`, `CNTFRQ_EL0`/`CNTPCT_EL0` at EL2 [read in
   DDI 0487], the cache registers); each group is preceded by a `step` marker. Three groups
   cannot be proved untrappable and are contained, each with a marker line, a flush into the
   UART FIFO and a build-time skip token, run in this order so that a hang costs the least:
   **B2** the GIC window (six words), **B3** `CPTR_EL2` and `CPACR_EL1` (`CPTR_EL3.TCPAC`
   traps EL2 accesses to both, DDI 0487 D24.2.38 [read]; the TRM says "from EL1" only), **B1**
   `CBAR_EL1`, `CPUECTLR_EL1`, `CPUACTLR_EL1`, `L2CTLR_EL1` (implementation-defined; neither the TRM
   nor the DDI settles whether a read is gated). A hang is **a lost sitting** (power-cycle), and
   names itself.
4. **Mapping:** the GIC window is already mapped Device by `mmu.c` (block `0xFF800000`); no mapping
   change, and the probe reads before `mmu_enable` anyway.
5. **Model and ADR:** Sonnet confirmed; **no new ADR, on the condition that Francesco answers
   Q2 with an explicit yes** (ADR-0008 location, D6.0 not engaged, R0510-B precedent, D2.5
   shipped in every image and this ships in none). The milestone's own sentence
   (`SMP_SUBSTRATE_MILESTONE_STATE.md:84-86`) calls "a new boot path" architecture needing an ADR;
   the release's defence is a reading of it, and Q2 puts the reading to Francesco. The fragment is
   deleted or stays OFF when R0535's ADR lands (R-PROBE-FRAGMENT).
6. **Corrections to the brief, and to a frozen record:** (a) `L2CTLR_EL1` holds no L2 size (it
   comes from `CCSIDR_EL1`); (b) `kernel_main` cannot read EL2 registers; (c) **R0533's record
   (`docs/gate0_research.md:666-667`) says of `CPUECTLR_EL1` that "the probe reads it at EL2, where
   both texts agree it is readable". They do not agree** (the access table speaks of write access,
   the `ACTLR_EL3`/`ACTLR_EL2` bits of "not accessible"); R0534's record (section 4 B1) says so, and
   R0533, frozen and read by Francesco, is annotated here and not edited; (d) revision 1's own
   errors, found by the review: `CPTR_EL2`/`CPACR_EL1` were called Class A; "no PDF tool is
   installed" (pdfminer is); the quotation count was 99, not 104; I2 and the "flushed to the wire"
   wording overstated what the code does.
7. **H2 and H1 are answered:** no `armstub*.bin`, `start4.elf` 2026-06-18, so the built-in stub is
   in effect [read] and its identity is what the digests test; DDI 0487 Issue M.d was consulted in
   revision 2 for the points of G0 section 9 (and for those only).
8. **The probe unit is compiled `-fno-lto`** (spec 2.4): under the project's `-flto` the link
   inlines the UART driver into it and the object of an LTO build holds no machine code, so
   invariant I2 would be uncheckable; the unit's stores are then its stack frame's alone (R9c).

## Gates

| Gate | state | model | evidence |
|---|---|---|---|
| **0** - research | **DONE 2026-10-08; revision 2 2026-10-08** | Sonnet | `docs/gate0_research.md`, `docs/sources/` |
| **1** - specification | **DONE 2026-10-08; revision 2 2026-10-08** (draft for Gate 3) | Sonnet | `specs/substrate_probe.md` |
| 2 - architecture review | blind attempt 1 **PASS WITH CONDITIONS** (Sonnet 5.5; BL-1 to BL-3, C1-C9); revision 2 applies every finding; BL-3 closes with Francesco's answer to Q2; a blind attempt 2 on revision 2 may be ordered | Sonnet | `docs/gate2_blind_review_1.md` |
| 3 - implementation | **DONE 2026-10-09** (`5fc74ce9`, notes `1b6a2b01`): OFF builds byte-identical, structural check 19/0, unit tests 273/0, 24/24 mutants killed, `verify` 31,232/0, boot check 40/0 on the probe image | Sonnet | `docs/gate3_implementation_notes.md` |
| 4 - validation | **DONE 2026-10-09** (`b90b4872`): Francesco's sitting; grammar check PASS; comparison **NO MATCH**; stub hypothesis **MIXED**; S1, S2, S3 met; A1-A9 met | Sonnet | `docs/gate4_board_sitting.md`, `tests/target/01-probe.log` |
| 5 - freeze | **FROZEN 2026-10-09**; **no new ADR** (Francesco's Q2: yes, with a note to ADR-0008, applied at this freeze); register rows updated in `SMP_SUBSTRATE_MILESTONE_STATE.md` (C9) | Sonnet | this document; `docs/adr/0008-bare-metal-bootstrap-hal-boundary.md` (annotation) |

## Questions for Francesco

- **Q1** The milestone says every step needs "a board benchmark before it ships". R0534 ships an
  OFF option, so the shipped bytes are identical by hash (plain and Kickstart bench configurations,
  the ROM required; the other configurations by checks of `boot.S` and the generated build files)
  and the probe image is not a benchmark image. The identity holds for the same image name
  against HEAD; Gate 4 names the sitting that benchmarked a tree equal to HEAD's source.
  Recommendation: accept the hash plus the probe sitting as the board evidence.
- **Q2** (Manifest 6.3; the milestone's sentence at `SMP_SUBSTRATE_MILESTONE_STATE.md:84-86`) Four
  points. (1) This is the project's first C at EL2, with its own SP and `.bss` clear, in a conditional
  `boot.S` fragment under an OFF option, plus a new HAL file. (2) The milestone calls "a new boot
  path" an ADR matter; the release's defence (OFF, diagnostic, ships in no image) is a reading of
  that sentence, and the reading is yours. (3) If yes: the cheap honest record is a one-paragraph
  annotation of ADR-0008 (diagnostic EL2 fragments under OFF options are permitted), as ADR-0057
  D2.5 annotated it; the release does not ask for it unless you want it. (4) The fragment is deleted
  or stays OFF when R0535's ADR lands. Recommendation: yes, proceed without a new ADR and annotate
  ADR-0008 in one paragraph at the freeze, leaving the real EL2 path to R0535's ADR. If no, R0534
  stops at Gate 1 and an ADR is drafted first.
- **Q3** Only if the digests match no open-source build: may the session acquire, store (outside the
  tree) and decode the firmware's own bytes (ADR-0073 S5, closed binaries)? Recommendation: decide
  only if it happens.
- **Q4** May the probe print, and the session keep outside the tree, the raw low-memory bytes
  (`0x000`-`0x0D7`, `0x100`-`0x1FF`) - only if the digests match no open build? (The committed log
  never holds them.) Recommendation: no for now; ask only if it arises.

## Register

Settled at the sitting: R-SMP-GICREV, R-SMP-L2, R-SMP-PREFETCH (the state); evidence for
R-SMP-LOADADDR; core 0's half of R-SMP-STUB. New: R-PROBE-TRAP, R-PROBE-DISASM, R-PROBE-FWREV
(trigger: any NO MATCH, any unexpected V4 or V13, or a changed `start4.elf` date),
R-PROBE-L2CTL, and in revision 2 R-PROBE-TCPAC, R-PROBE-ABORT (both owned by R0535's Gate 0) and
R-PROBE-FRAGMENT (owner R0535's Gate 2) (record section 11).

## Francesco's answers (2026-10-08, evening)

His words: *"R0534: Q1 sì, Q2 sì con nota ad ADR-0008, Q3 se succede, Q4 no per ora"*.

- **Q1, yes.** The board evidence for R0534 is two things together: the OFF builds are identical to HEAD by hash, and the probe has its own sitting.
- **Q2, yes, with a note to ADR-0008.** No new ADR. At the freeze, ADR-0008 gets a one-paragraph annotation, as ADR-0057 D2.5 did, recording that diagnostic EL2 fragments under OFF-default build options are permitted. The real EL2 path is R0535's ADR.
- **Q3, only if it happens.** If the digests match no open build, the session asks again before acquiring, storing or decoding the firmware's own bytes.
- **Q4, no for now.** No raw low-memory bytes, outside the spin words, are printed or kept.

Gate 2 is accepted on these answers and attempt 1's findings, applied as revision 2 (`51b94769`). **Gate 3 next.**

## Result (Gate 4, 2026-10-09; `docs/gate4_board_sitting.md`)

The probe sitting completed: all 22 values read, no hang, the boot after the probe reached `*** R0374 PASS`. The capture passed `check_log_grammar.sh` and is committed as `tests/target/01-probe.log`.

- **Settled:** R-SMP-GICREV (GIC-400 r0p1), R-SMP-L2 (1 MiB, 16-way; L1D 32 KiB, L1I 48 KiB), the state of R-SMP-PREFETCH (`CPUECTLR_EL1` = `0x40`: SMPEN set, prefetch fields zero), R-SMP-LOADADDR evidence (the firmware's entry word is `0x80000`), R-PROBE-TRAP and R-PROBE-TCPAC for reads on core 0, R-PROBE-ABORT not triggered.
- **The stub hypothesis is MIXED:** the comparison with the pinned `armstub8.S` is **NO MATCH** (10 of 15 windows equal the `-DGIC -DBCM2711` build, six of them padding; the five that differ are `0x20`-`0xBF`), while `SCTLR_EL2` = `0x30C50830`, `CPUECTLR_EL1` bit 6 with a zero prefetch field and `L2CTLR_EL1` [5], [2:0] = `1`, `010` are all present. R-PROBE-DISASM and R-PROBE-FWREV fire; R0535's Gate 0 treats every stub fact it has not itself observed as unknown. Q3/Q4 were not exercised; the options are put to Francesco in `docs/gate4_board_sitting.md` section 8.
- **Predictions that missed (graded B):** `GICD_TYPER` = `0x0000FC67` (256 IDs, not 224), `CBAR_EL1` = `0xFF840000` (low peripheral mode), `L2CTLR_EL1` = `0x03002422` (read-only slice bits).
- **A1:** the last benchmark sitting on a tree whose `src`/`include` equal HEAD's (apart from this release's OFF-gated files) is R0532's A2 sitting, commit `16ffce03`, 2026-10-08.
- **No new ADR** (C9, A8). ADR-0008 carries a one-paragraph annotation (Q2). Open at this freeze, owned elsewhere: ADR-0073's "Park-and-release protocol confirmed on silicon" (R0535), R-PROBE-FRAGMENT (R0535's Gate 2), R-PROBE-FWREV (R0535's Gate 0), R-PROBE-DISASM (Francesco).

## Francesco's decision on the NO MATCH (2026-10-09)

His words: *"b), with (a) if it finds no match."*

**Option (b) chosen:** the capture's 15 digests are compared against builds of **other revisions of the same open source** (`raspberrypi/tools` `armstubs/`), those nearest the board's `start4.elf` date (2026-06-18). No closed-firmware bytes are used.
- **If a revision matches every window:** that revision is pinned in place of `439b6198`, under ADR-0073 S3/S4's terms (quote, never copy; hypothesis-grade).
- **If none matches:** option (a). Nothing more is done, and R0535 treats every stub fact it has not observed on the board as unknown.

The comparison is not part of R0534, which stays frozen; it is recorded in the SMP register (R-PROBE-FWREV).
