# R0560 - the bitplane fetch's cost: recovering what R0556 added to `bpl_tick`

**Status: Gate 0 (research), 2026-11-15. Nothing ratified. No `src/`, `reference/` or test change on this branch.**

**Milestone.** *SIMD Paths* (`SIMD_PATHS_MILESTONE_STATE.md`), ledger row R0560, a release for **R-SPEED-SPOOKY**, core 0's share. It runs beside R0559 (the lazy audio countdown; branch `r0559-gate0`, in Gate 3) and R0561 (the lazy CIA; Gate 0), and beside the idle-skip research track. Integration is serialized: **R0559 merges first and R0560 rebases on it**; then R0561.

**Model.** Gate 0 ran on Sonnet 5.5, the Gate Model Policy default. The escalation verdict is in `docs/research/r0560_bpl_cost/gate0_findings.md`, section 11: none; Gates 0-5 on Sonnet.

## What opens it

His goal, verbatim, 2026-11-09: *"ok l'obiettivo è spooky a ratio=100 su ogni frame"*, read by rule L (restated 2026-11-14, *"R0558: L1 c0, L2 5, A3 a"*): in every 5 s window `lead_min_us >= -5000`, `ratio=100`, `throttled=0`, and his ear. On the board core 0 (the bus process) is the limit (R0558's S1 map: core 0 never waits, its own work up to 103.8 % of the line at t = 40 and about 101 % in the credits). His Q6 sì of 2026-11-14 put "where R0556's +4.5 % went" into the first release that opens `am_chipset.c`; R0558's profile (`docs/research/r0558_core0/evidence/r0556_where_the_4_5_percent_went.md`) answered the where: not the remap's work, a whole-function code-generation effect. This release is the cure, if there is one that is exact, small and measurable.

## Scope

1. **The lores BPU = 7 remap's form in `bpl_tick` and `am_ep_bpl_class`** (`src/machine/am_chipset.c`): the same rule (ADR-0026 Amendment A2, RATIFIED 2026-11-08), written so that the compiler no longer re-plans the whole of `am_chipset_tick` around it. The recommended form (Gate 0, section 4): **a 16-entry `static const` table indexed by `(bplcon0 >> 12) & 15`, read at the two sites**. No new state, no header change, no language extension.
2. **Its proof:** exactness as R0559's (the Oracle at epsilon = 0 on the four titles, the per-line barrier hash, end-state and stream digests identical; the R0556 mutants re-homed onto the table), and its cost read on the board by R0558's S1 instrument in the stacked-image sitting.

## Out of scope

- The Frozen Reference (the rule is unchanged; the Reference's `bpl_tick` keeps its remap; the Reference guard is untouched).
- Any change of what the machine computes (ADR-0026 A2.2's rules are re-expressed, not re-decided).
- `noinline` or any compiler attribute in `src/machine/` (section 4 of the findings).
- The audio code (`aud_tick` and its callers: R0559), the CIA (R0561), Denise.

## What Gate 0 found (one paragraph)

The mechanism is real on the host and absent in the board's generated code. On the host (gcc 14 `-O3`) the remap makes `am_chipset_tick` 26 instructions larger (the compiler re-plans the 6.8 KB function around a value of two inputs); the table form, `k_bpl_bpu_eff[(bplcon0 >> 12) & 15]` at the two sites, returns the exact remap-free instruction stream and measures, locked and interleaved at load 5-15, **-2.3 % (*Capricorn One*), -1.4 % (*State of the Art*), -0.9 % (*Spooky Town*, first 6,000 fields), 0 (*Workbench 1.3*) of the whole serial machine**, about -1.5 to -4 % of core 0 (derived), stable under `-flto` and at two other alignments. It is exact (65,536-value enumeration; digests; the Oracle). On the board's toolchain (gcc 15, `-O3 -mcpu=cortex-a72 -flto`) the function is 2,636 instructions with the remap and 2,640 without: **no growth**, so the board gain is **not established, estimated 0-2 % of core 0**. `noinline` is not C17 and read no faster; a cached field adds state next to R0559's header edits. Recommendation: open the release for the table alone, as a cheap exact experiment, kept only if the board's S1 reading shows it. No ADR.

## Dependency analysis

- **R0559** (Gate 3, `am_chipset.c` and `am_chipset.h` in the audio code and the audio state): **no textual conflict** with the table form (it touches `bpl_tick`'s neighbourhood at lines about 4120-4140 and `am_ep_bpl_class` at about 7690; R0559's hunks are at lines 634-700 (reset), 1319-2510 (the register read and write cases for audio), 5326-6000 (`aud_*`) and the header's audio state); **a performance interaction**: both change the code generation of `am_chipset_tick`, so **the gain is not additive and must be re-measured on R0559's tree** (Gate 3, before the freeze). The variant that adds a field to `am_chipset_t` (candidate C) would add a header hunk next to R0559's and is not recommended.
- **R0561** (lazy CIA): the CIA code and `am_cia_*`; no overlap with the bitplane path; the same re-measure rule applies after R0559 and R0561 land.
- **R0556's mutants** (`releases/R0556_Spooky_Missing_Pictures/tests/host/mutate_spooky_pictures.sh`, MA1 and MA3) edit the remap's text; with the table the text is gone. They are **re-homed** at Gate 3 (R0560's own `tests/host/`, mutating the table's cells and the two read sites), and R0556's script is annotated, not edited (an older release's assertions change only where a ratified rule changes; here the rule does not).
- **`tests/machine/test_bitplane_dma.c`'s model** (a copy of the predicate, line 362) is a model of the rule, not the source; it stays.

## The Gates

| Gate | what | model |
|---|---|---|
| 0 | this record | Sonnet (done) |
| 1 | the table form specified (`specs/`): the 16 cells with their derivation from ADR-0026 A2.2; the two sites; no amendment (findings section 9) | Sonnet |
| 2 | architecture review, **not blind-Opus**: the change is code motion with a proof; the session model reviews it against the Gate 0 record. (Not run at Gate 0.) | Sonnet |
| 3 | tests first (the 16-cell test through the chipset's public interface, the re-homed mutants, the structure check that `bpl_tick` and `am_ep_bpl_class` read the one table); then the change; the A/B on R0559's tree; the Oracle at epsilon = 0 and the digests | Sonnet |
| 4 | host evidence (Oracle, per-line hash, cores schedule); images for the stacked-image sitting | Sonnet |
| 5 | freeze, after his board reading | Sonnet |

## The board

One visit with stacked images (R0559; R0559 + R0560; R0559 + R0560 + R0561), each read with R0558's S1 instrument (`tests/target/build_r0558_images.sh` is the recipe). **His standing rule** (*"quando sul PC le immagini sono identiche saltiamo il test sulla board"*, then *"a"*: pictures and sound, not kernels) applies to the fidelity rows: the pictures are identical on the host by the Oracle, so there is no picture row. What the board is for here is **speed**, which the host cannot show (findings section 8). **A sitting is his alone** (Bare-Metal Target Validation); none was run or simulated here.

## Questions for Francesco

In Italian, short, in `docs/domande_ratifica.md`.

## Documents

- `docs/research/r0560_bpl_cost/gate0_findings.md` - the Gate 0 record.
- `docs/research/r0560_bpl_cost/evidence/` - prototypes, runs, tools.
- `docs/domande_ratifica.md` - the questions.
- `specs/`, `tests/host/`, `tests/target/`, `src/` - empty until Gate 1 and Gate 3 (Manifest 30.2); each holds a README.
