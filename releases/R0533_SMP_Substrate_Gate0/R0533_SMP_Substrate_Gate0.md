# R0533 — SMP Substrate, Gate 0: the pins, the audit, the order

**Model in force for this step: Opus (Opus 5.5)** — a recorded rule-14 deviation
from the Gate Model Policy's Sonnet default (`docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`,
rules 11, 13, 14; rule 13 keeps Gate 0 on Sonnet): the orchestrator's instruction,
because this Gate 0 opens a milestone of genuinely new architecture with primary
sources to acquire and pin. **OPENED 2026-10-08 at Gate 0**, the first release of
*SMP Substrate* (Roadmap v2.1 §9B, `Aminds_Strategic_Roadmap_v2.1.md:300-306`;
`SMP_SUBSTRATE_MILESTONE_STATE.md`, "Gate 0 — to do"), under the source ruling
`docs/adr/0073-smp-substrate-sources.md` (RATIFIED 2026-10-08). Research only: no
`src/`, `include/`, `tests/`, `tools/`, ADR, Manifest or Roadmap edit; `reference/`
untouched; nothing committed; nothing run on the board. Full evidence:
`docs/gate0_research.md` (cited **§1–§8**); excerpts and checks: `docs/sources/`.

## Release definition (Manifest §28.3)

- **Objective:** pin the milestone's sources; answer its questions from them
  (parking and release, SMPEN, coherency, FP/SIMD, signalling, the GIC-400's
  requirements, the go/no-go protocol); audit what the platform layer assumes about
  a single core; propose the milestone's order, risks and models.
- **Expected outcome:** a frozen research record and a release sequence Francesco
  can approve, with his questions and hand-offs named.
- **Affected subsystems:** none (documents only).
- **Excluded:** any code; any ADR (each architectural step of the sequence carries
  its own); any board work; the placement of components on cores (*Components on
  Cores*); the earlier multi-core design document (not an input, Roadmap line 304).
- **Validation expectations:** `docs/sources/verify_quotes.sh` passes (130 checks);
  `docs/sources/verify_stub_pin.sh` passes on a copy fetched at the pin; the record
  satisfies `docs/guides/GATE0_RESEARCH_PROTOCOL.md` (§7 of the record shows it).

## Gates

| Gate | state | model | evidence |
|---|---|---|---|
| **0** — research | **DONE 2026-10-08** (this document; awaiting Francesco's reading of §5) | Opus (deviation, recorded above) | `docs/gate0_research.md`; `docs/sources/` (`verify_quotes.sh`: ALL QUOTATIONS PRESENT; `verify_stub_pin.sh`: STUB PIN AND QUOTATIONS VERIFIED) |
| 1 — specification | not applicable: a research release; the sequence's releases carry their own | — | — |
| 2 — architecture review | not applicable (no ADR); a blind review of this record may be ordered | — | — |
| 3 — implementation | not applicable | — | — |
| 4 — validation | not applicable | — | — |
| 5 — freeze | **FROZEN 2026-10-08** after Francesco's answers to Q1–Q7 (below) | Opus (session) | this document |

## Result

1. **Pins.** S1 Cortex-A72 TRM **ARM 100095_0003_06_en, r0p3** — and the silicon
   **is r0p3**: every board boot prints `midr=0x410FD083`, which S1 decodes as part
   `0xD08`, r0p3, and gives as the reset value (§1). S2a GIC-400 TRM **ARM DDI 0471B,
   r0p1** (the silicon's GIC revision unread: `GICD_IIDR`, owed). S2b GIC architecture
   specification **ARM IHI 0048B.b**. S3 the stub `raspberrypi/tools` **`439b6198…`
   `armstubs/armstub8.S`**, sha256 `a8b323ec…c09a`, BSD-3-clause, hypothesis-grade,
   cited never copied. S4 BCM2711 datasheet, sha256 `d6e16ea0…dc78` (R0440's pin).
   **DDI 0487 could not be obtained** (hand-off H1).
2. **The stub in effect:** the built-in one (no `armstub=` in `config.txt`) [read];
   that it is `armstub8.S` built with `GIC` at this pin is a hypothesis, convergent
   with two board observations (entry at EL2, `CNTFRQ_EL0` = 54 MHz) (§1).
3. **Parking and release** [hypothesis: S3]: secondaries spin at EL2 with MMU and
   caches off on `wfe` + the words at `0xd8`/`0xe0`/`0xe8`/`0xf0`; release = store the
   entry address, **clean it to the PoC**, `dsb`, `sev`; entry at EL2, DAIF masked,
   no stack. `boot.S`'s own park loop is never reached and has no release path (§2.1).
4. **SMPEN** gates broadcast I-cache/TLB maintenance, must precede caches and MMU, is
   writable at EL2 only if EL3 set `ACTLR_EL3` bit 1 and at EL1 only if EL2 also set
   `ACTLR_EL2` bit 1 (never done here) [read: S1]; the stub sets both `ACTLR_EL3` and
   SMPEN on every core [hypothesis] (§2.2).
5. **Coherency:** all RAM is already Inner Shareable Write-Back, the condition S1
   §6.4.2 states [read + inferred]; a secondary must join core 0's tables, never call
   `mmu_enable` (table rebuild, set/way on the shared L2), and use no exclusive before
   its caches are on (§2.3).
6. **FP/SIMD:** reset traps to EL3; the stub clears that [hypothesis]; enabling per
   core is `CPACR_EL1.FPEN` = `0b11` (+ `CPTR_EL2.TFP` explicit); keeping
   `-mgeneral-regs-only` leaves the image's instructions unchanged (§2.4, Q3).
7. **Signalling:** shared line + `SEV`/`WFE` (S1, DDI 0487), GIC-400 SGIs (S2a/S2b;
   Group 1 configurable only by the Secure stub), ARM_LOCAL mailboxes (S4 ch. 13).
   **The per-line barrier needs no interrupt** (§2.5–§2.6, Q5).
8. **Go/no-go:** `G = S / (max(B, D, P + R + H) + X + C)` measured on the board in one
   image (per-process histograms; barrier `X` and contention `C` in situ); a real-time
   line is ≈ 96,000 A72 cycles; the threshold is Q4 (§2.7).
9. **Audit:** `main.c`, `am_fb_rpi4.h`, `am_pmu_rpi4.c` and `link.ld`'s pins are bound
   to the machine; the substrate must live in files with no `aminds/` header; one
   stack, no vectors, a single-producer UART ring and global PMU bookkeeping are the
   single-core assumptions that break first (§3).
10. **Sequence:** R0534 Substrate Probe (read-only, board) → R0535 Secondary Release
    (+ vectors, FPEN; ADR; Opus) → R0536 Barrier Instrument (ADR; Opus) → R0537 Line
    Profile (Sonnet) → R0538 Go/No-Go (Sonnet) → R0539 GIC (ADR; Opus; placement Q5)
    (§4).

## Questions for Francesco (verbatim in `docs/gate0_research.md` §5)

Q1 admit the Raspberry Pi `config.txt` documentation, hypothesis-grade (rec.: yes) ·
Q2 download DDI 0487 (rec.: yes, before R0535's Gate 1) · Q3 enable FP/SIMD now, keep
`-mgeneral-regs-only` until *SIMD Paths* (rec.: yes) · Q4 the go/no-go number (rec.:
`G ≥ 100 / r` on the heaviest phase, with `G > 1 + δ` as floor) · Q5 the GIC after the
go/no-go (rec.: after) · Q6 a secondary's fault: halt, report, void the benchmark,
machine continues (rec.) · Q7 the stub's cleared prefetch fields: measure first (rec.).

## Francesco's answers (2026-10-08)

His words: *"Q1 sì, Q2 sì, Q3 sì, Q4 b con a come minimo, Q5 dopo, Q6 a, Q7 misurare prima"*.

- **Q1, yes.** The Raspberry Pi `config.txt` documentation is admitted as a **hypothesis-grade** source for firmware settings. It is pinned by commit, on the stub's terms (quoted, never copied). It covers which stub the firmware selects, `enable_gic`'s default, and what `armstub=` means. It is recorded in ADR-0073 as Addendum A1.
- **Q2, yes.** Francesco downloads DDI 0487 (H1) before R0535's Gate 1.
- **Q3, yes.** FP/SIMD is enabled on every core in R0535 (`CPACR_EL1.FPEN`, `CPTR_EL2.TFP`). `-mgeneral-regs-only` stays until *SIMD Paths*.
- **Q4, (b) with (a) as the floor.** The go/no-go is a "go" when the measured gain G is at least 100 / r, where r is the heaviest phase's `ratio` at its reading (about 1.05 at the last reading, 95), **and** G exceeds 1 + δ, its measurement uncertainty.
  > **[Annotated by ADR-0077 (R0538), DECIDED by Francesco 2026-10-10 ("Go per SMP Substrate"; method ratified with "A-Q1: sì").]** Run by R0538 as `G - delta >= 100/r` **and** `G - delta > 1` (`delta` on both conditions, ADR-0077 D1.6), with `r` re-read in the go/no-go image from the OFF classes net of `kappa` (R0536 Q4): the bar `100/r` is 1.3057, not the literal 1.3333 of the status line's `ratio` 75 (ADR-0077 D1.4). The narrowing of the ratified sentence is named, not a withdrawal; on the heaviest phase `G` 1.6477, `delta` 0.14907, `G - delta` 1.4986: GO. Q4 as received (`delta` on the second condition only) also says GO.
- **Q5, after.** R0539 (the GIC) opens only on a "go".
  > **[Annotated by ADR-0077 (R0538), DECIDED by Francesco 2026-10-10 ("Go per SMP Substrate"; method ratified with "A-Q1: sì").]** On the go, **R0539 is R-SMP-FLIP**, not the GIC; the GIC, if Francesco wants R0510-B's timer before *Components on Cores*, is **R0540** (identifiers are sequential and permanent, Manifest 10.1; ADR-0077 D5). Otherwise the GIC is deferred to *Components on Cores*, R0510-B being its only consumer. The go does not say which; that stays his.
- **Q6, (a).** On a fault, a secondary core records `ESR`/`ELR`/`FAR` and halts. Core 0 prints a `WARNING` on every status line, the run's benchmark is void, and the machine continues.
- **Q7, measure first.** The probe reads `CPUECTLR_EL1`. Nothing is changed now.

## Hand-offs

H1 DDI 0487 to download and place outside the repository; H2 the R0534 probe sitting,
and before it a listing of the SD card's boot partition (any `armstub*.bin`, the date
of `start4.elf`) (§6).

## Hand-offs answered (2026-10-08)

Francesco's words: *"ddi0487 è disponibile nella directory indicate, non c'è nessun file armstub..bin e start4.elf è del 18/06/2026."*

- **H1, done.** The manual is at `/home/francesco/aminds-sources/ddi0487/DDI0487M_d_a-profile_architecture_reference_manual.pdf`: 129,014,701 bytes, sha256 `80d589a4645feba6bdb9d77edfaf04d4394d5d5444a4c41f97cf4fdd20eee3d5`. It is outside the repository and not committed. The file name says Issue **M.d**. The title page has not been read: no PDF tool is installed on the host. R0535's Gate 0 reads the title page and confirms the issue at the pin, as R0533 did for the other documents.
- **H2, done (Francesco's reading of the card).** There is **no `armstub*.bin`** on the boot partition. Together with `config.txt`, which has no `armstub=` line, this means the firmware's built-in stub is in effect [read]. That the built-in stub is `armstub8.S` at the pinned commit is still [hypothesis], to be confirmed by the probe. `start4.elf` is dated **2026-06-18**. That date is the firmware build R0534's probe runs under, recorded so that a later firmware update can be noticed.

## Register — rows opened by this Gate 0

| row | text | owner / trigger |
|---|---|---|
| **R-SMP-STUB** | the stub's behaviour (spin table, EL, SMPEN, `ACTLR_EL3`, `CPTR_EL3`, GIC Group 1) is hypothesis-grade; ADR-0073's "Park-and-release protocol confirmed on silicon" | R0534 (core 0's state), R0535 (a released core); trigger: those sittings |
| **R-SMP-DDI0487** | every architectural rule the sequence rests on (event register, barriers, broadcast of maintenance, set/way scope, vector layout, `ESR_EL1`) is unread | Francesco (H1), then R0535's Gate 0; also R-MEMCPY-UNALIGNED (b) |
| **R-SMP-GICREV** | the silicon's GIC-400 revision (S2a pinned at r0p1, provisional) | R0534; trigger: `GICD_IIDR` read |
| **R-SMP-L2** | the A72 cluster L2's size on the BCM2711 (not in the admitted text read) | R0534; trigger: `CCSIDR_EL1` read |
| **R-SMP-LOADADDR** | S7 states a 64-bit default load address of `0x200000`; the board boots an image linked at `0x80000` | Q1; trigger: S7's admission or a firmware change on the card |
| **R-SMP-PREFETCH** | the stub's `CPUECTLR_EL1` write clears the L2 prefetch distances the reset value sets | Q7; trigger: R0534's reading |

> **Annotation, 2026-10-09 (R0534's freeze; this record is not otherwise edited):** R-SMP-GICREV and R-SMP-L2 are CLOSED, R-SMP-PREFETCH's state and R-SMP-LOADADDR have observations, and R-SMP-STUB's core 0 half is MIXED, by `releases/R0534_Substrate_Probe/docs/gate4_board_sitting.md` section 6; the rows are carried in `SMP_SUBSTRATE_MILESTONE_STATE.md`, "SMP Substrate's own register".
