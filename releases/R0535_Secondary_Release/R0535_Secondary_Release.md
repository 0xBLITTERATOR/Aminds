# R0535 — Secondary Release: cores 1–3 released, per-core stacks and vectors, FP/SIMD on every core

**Model in force for this step: Opus (Opus 5.5)** — a recorded rule-14 deviation from the Gate Model
Policy's Sonnet default (`docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`, rules 11, 13, 14; rule 13 keeps
Gate 0 on Sonnet): R0533's Gate 0 classified R0535 as genuinely new architecture and new CPU state, and
this Gate 0 is the research that confirms it (`docs/gate0_research.md` §8.2). **OPENED 2026-10-09 at
Gate 0**, third release of *SMP Substrate* (`SMP_SUBSTRATE_MILESTONE_STATE.md`; R0533's sequence,
`releases/R0533_SMP_Substrate_Gate0/docs/gate0_research.md` §4.1). Research only: no `src/`,
`include/`, `tests/`, `tools/` change; no ADR text; `reference/` untouched; nothing committed; nothing
run on the board. Evidence: `docs/gate0_research.md` (cited §n), `docs/sources/`.

The firmware stub is cited at **`raspberrypi/tools` `fc0e73c1`** (ADR-0073 Addendum A2, `05d0aaff`,
landed during this Gate 0), hypothesis-grade until a released core is observed.

## Release definition (Manifest §28.3)

- **Objective:** release cores 1–3 from the firmware's spin table into project code; give each its own
  stack, EL2 and EL1 exception vectors with fault policy (a) (R0533 Q6), its own EL2 configuration,
  the coherency join on core 0's translation tables, and FP/SIMD enabled (R0533 Q3, the flag kept);
  leave each in an idle `wfe` loop doing no machine work; report every core's state through per-core
  records that core 0 prints.
- **Expected outcome:** ADR-0074 ratified; an implementation behind an OFF-default option (if Q1 is
  answered (A)); a board sitting that confirms the park-and-release protocol on silicon (ADR-0073's
  register row) and observes cores 1–3's state for the first time, plus a recorded fault test.
- **Affected subsystems:** the board layer only: new `src/hal/rpi4/smp_rpi4.c/.h` and `smp_entry.S`
  (no `aminds/` header), `boot.S` and `mmu.h` (**Gate 1: no diff in either, see "Gate 1" below**), `main.c` (one call, the status-line field, R-PLAIN-WERROR's guard), the board
  `CMakeLists.txt`, `tools/check_rpi4_boot_image.sh`'s FP-scan comment. Nothing the machine computes.
- **Excluded:** any machine work on a secondary; the GIC and any interrupt unmasking (R0539, after a
  go); the barrier and its measurement (R0536); the line profile (R0537); the prefetch fields (Q7,
  "misurare prima"); lifting `-mgeneral-regs-only` (*SIMD Paths*); any change to `reference/`.
- **Machine configuration baseline:** unchanged (Amiga 500 OCS PAL).
- **Validation expectations:** §7 of the record — a structural check (12 rules) with mutants, host unit
  tests of the release/poll/report logic through seams, the OFF identity of the shipped images, the
  existing boot-image check, `verify`, `check_reference_frozen.sh`, the Oracle unchanged; the board
  sitting of §7.3 with the pass rule of §7.4.

## Gates

| Gate | state | model | evidence |
|---|---|---|---|
| **0** — research | **DONE 2026-10-09** (awaiting Francesco's answers Q1–Q6) | Opus (deviation, recorded above) | `docs/gate0_research.md`; `docs/sources/` (`verify_quotes.sh`: 98 checks, ALL QUOTATIONS PRESENT; `verify_stub_fc0e73c_r0535.sh`: R0535 STUB FRAGMENTS VERIFIED on a copy fetched at `fc0e73c1`) |
| 1 — specification + ADR-0074 draft | **DONE 2026-10-09** (revision 1; ADR-0074 is a **PROPOSED** release-local draft, not ratified; awaiting the blind Gate 2) | Sonnet (rule 13) | `specs/secondary_release.md`; `docs/adr_0074.md`; `docs/sources/` (`verify_quotes.sh`: 127 checks, ALL QUOTATIONS PRESENT) |
| 2 — architecture review (blind) | — | **Opus** (rule 13) | — |
| 3 — implementation | — | **Opus** (rule 13) | — |
| 4 — validation (Francesco's sitting) | — | **Opus** (rule 13); Fable for one finding only | — |
| 5 — freeze | — | Sonnet | — |

## Result of Gate 0 (one line each; grades in the record)

1. **Release** (§3): per core, sequentially: pre-check the word is 0, store the entry address at
   `0xD8 + 8·n`, `dc cvac`, `dsb sy`, `sev`, wait ≤ 10 ms for a store-release arrival flag. The clean is
   required because the waiter reads with its MMU off (Device-nGnRnE) and core 0 writes Write-Back
   (DDI 0487 B2.11, D8.2.12.1, D7.5.9.5, B2.6.9, D1.7.1.5 [read]); the waiter's side is [hypothesis: S3,
   `fc0e73c1`], checked by the sitting; a wrong hypothesis is a reported non-arrival with a step marker,
   never a hang of core 0.
2. **Secondary entry** (§4): assembly until the MMU join (Device accesses, B2.8.2 [read]); `VBAR_EL2`
   first; record the EL2 state; SMPEN written only if clear (OR, never `0x40`); `HCR_EL2` written whole
   (`RW`); EVNTEN cleared; `MDCR_EL2` per core; `CPTR_EL2.TFP` cleared; drop to EL1 like core 0;
   `VBAR_EL1`; FPEN `0b11` with an `mrs fpcr` proof; join core 0's tables (no rebuild, no set/way, local
   TLBI/IC); 16 KiB `.bss` stacks; early/late record lines with one writer each; idle `wfe` loop with a
   wake counter.
3. **Core 0's side** (§5): secondaries never print, never touch PMU globals, never clear `.bss`; release
   only after `mmu_enable`, which must never run again (DDI 0487 D7.5.9.16.1 [read]); idle secondaries'
   L2 footprint a few KiB [inferred]; the status-line WARNING fires R-PLAIN-WERROR.
4. **Probe fragment** (§6): keep OFF, unchanged (the instrument for a firmware change) — Q5.
5. **Verification** (§7): host structural check, unit tests, 16 mutants; a three-boot sitting (K-OFF,
   K-SMP, K-SMP-FAULT); P1 = every secondary arrives at EL2 and joins (confirms the stub on silicon);
   the cost of idle cores is recorded with the `pmu:` field and a wake counter, bounded across images,
   measured in-image by R0536.
6. **ADR-0074** (§8.1), amending/annotating ADR-0008 (+ R-0008-D25's missing D2.5 note), ADR-0057 D2.5
   and D6.0; **model**: Gate 1 Sonnet, Gates 2–4 Opus, Gate 5 Sonnet (§8.2).

## Questions for Francesco (verbatim in `docs/gate0_research.md` §9)

Q1 ship behind an OFF option until the go/no-go (rec. (A)) · Q2 vectors on core 0 too (rec. yes, in ON
images) · Q3 what ON images print (rec. `[SMP]` boot lines + a short status field + Q6's WARNING) · Q4 a
deliberate fault test in the sitting (rec. yes) · Q5 the probe fragment (rec. keep OFF) · Q6 SMPEN set by
OR only if clear (rec. yes).

## Hands (Francesco alone)

The §7.3 sitting after Gates 1–3 (three boots, about 15 minutes); before it, confirm the card's firmware
is unchanged.

## Register (record §10)

R-SMP-DDI0487 answered for R0535's rules (open for R0536's ordering); R-SMP-STUB and ADR-0073's
"Park-and-release protocol confirmed on silicon" close at Gate 4 if P1 holds; R-PROBE-TRAP (writes) and
R-PROBE-TCPAC (cores 1–3) close at Gate 4; R-PROBE-ABORT closed as a design input; R-PROBE-FRAGMENT
decided at Gate 2; R-0008-D25 and R-PLAIN-WERROR handled by this release; proposed new rows
R-SMP-ASYNC and R-SMP-STACKSIZE.

## Francesco's answers (2026-10-09)

His words: *"R0535: Q1 A (solo kernel speciali, FPU solo sui core rilasciati), Q2 sì, Q3 sì,4 sì, Q5 tieni, Q6 sì"*.

- **Q1 (A).** An OFF-default option, `AMINDS_SMP`, in special kernels only; shipped images stay byte-identical. **FP/SIMD is enabled only on the released cores.** This states precisely his R0533 Q3 "sì" ("FP on every core") as "on every core R0535 releases, in ON images".
- **Q2, yes.** Core 0 gets exception vectors too, in ON images: one `FATAL` line (ESR, ELR, FAR), then the board halts.
- **Q3, yes.** ON images print:
  - one `[SMP]` line per core at boot;
  - ` smp=3/3 wk=a/b/c` on every Kickstart status line;
  - after a secondary's fault, ` WARNING smp: core n fault … benchmark=void` on every line.
- **Q4, yes.** The sitting includes the deliberate-fault image (core 2: a bad memory access; core 3: `hvc`; core 1 idle).
- **Q5, keep.** The R0534 probe fragment stays OFF and unchanged (R-PROBE-FRAGMENT).
- **Q6, yes.** On cores 1–3, SMPEN is set only if it is clear, by that one bit; the prefetch fields are left as found.

**Next: Gate 1** (done: see "Gate 1" below).

## Gate 1 (2026-10-09, Sonnet): the specification and ADR-0074 (proposed)

Written: `docs/adr_0074.md` (**ADR-0074 "Secondary-core release and the per-core substrate on the Pi 4", PROPOSED**, D1-D12, with an Amends/Annotates list, a Register and two questions; Francesco's answers of 2026-10-09 are its recorded basis, **not** a ratification) and `specs/secondary_release.md` (revision 1: the code change with the normative `smp_entry.S` and `smp_layout.h` listings, the output grammar, the failure table, the host validation - 25 structural rules, 18 unit tests, 37 mutants - and the board sitting with the pass rule P1-P7). New excerpts in `docs/sources/` (`ddi0487_md_cpacr_el1_msr.txt`, `ddi0487_md_esr_ec_rows.txt`); `verify_quotes.sh` now has 127 checks. The assembly listing was assembled and disassembled with the cross toolchain for this Gate (scratch only, nothing in the tree).

**Revisions to this document's Gate 0 definition** (SPEC section 0 has the table and the reasons):

- **`boot.S` and `mmu.h` have no diff, and neither do `mmu.c`, `link.ld`, `uart0.*`.** Core 0's FP is not enabled (Q1: "FPU solo sui core rilasciati"); the secondaries take `TTBR0/MAIR/TCR` from core 0's live registers through a parameter line instead of a shared header.
- `CPACR_EL1.FPEN` is written on the secondary **at EL2**, not at EL1 (an EL1 write is gated by the unobserved `CPTR_EL2.TCPAC`).
- The secondary path is **assembly from entry to idle**; no C runs on a secondary in this release.
- New: a stack proof and a per-core wake counter (the `stk=` and `wk=` fields), and one **finding**: `tests/check_pmu_confinement.sh` fails on `smp_entry.S` (it names `MDCR_EL2`); its allow-list gains the file (ADR-0074 A-Q1).
- Affected subsystems, as revised: new `src/hal/rpi4/smp_layout.h`, `smp_rpi4.h/.c`, `smp_entry.S`; `main.c` (five small edits, one of them R-PLAIN-WERROR's attribute); the board `CMakeLists.txt`; the root `CMakeLists.txt` (registrations); `tests/check_pmu_confinement.sh` (one word); `tools/check_rpi4_driver_syntax.sh` (three passes); `tools/check_rpi4_boot_image.sh` (comment only).

**Open for Francesco** (ADR-0074, "Questions"): A-Q1 the guard script's allow-list (recommended yes); A-Q2 the ratification itself, after Gate 2. Nothing else is asked: Q1-Q6 of Gate 0 are answered above and not re-asked. **Gate 3 does not start before the ratification.**

**Hands (Francesco alone), unchanged in kind:** the three-boot sitting of SPEC section 6 after Gates 1-3, about 15 minutes; before it, confirm the card's firmware is unchanged (`start4.elf` 2026-06-18, no `armstub*.bin`).

## Francesco's answer to ADR-0074's A-Q1 (2026-10-09)

His words: *"A-Q1: sì, aggiungi smp_entry.S alla whitelist"*.

`src/hal/rpi4/smp_entry.S` is added to `tests/check_pmu_confinement.sh`'s `ALLOWED` list. That file names `MDCR_EL2` because each released core mirrors core 0's `MDCR_EL2` clear (ADR-0057 D2.5). The change is applied at Gate 3, when the file exists. This answer covers A-Q1 only. It was given while blind Gate 2 attempt 1 was running, and ADR-0074 as a whole is still PROPOSED (A-Q2).
