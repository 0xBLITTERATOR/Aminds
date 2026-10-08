# R0534 — Substrate Probe, Gate 0: research record (revision 2)

**Model in force for this step: Sonnet** (`claude-sonnet-5-5`), the Gate Model
Policy default (`docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`, rules 10, 11, 13); the
classification this record makes (§8) confirms it. Settings were not re-read for a
model pin: the orchestrator named the model. No fallback was observed.

## Revision 2 — what changed, per finding

Revision 2 answers the blind Gate 2 attempt 1 (`docs/gate2_blind_review_1.md`: PASS WITH
CONDITIONS). Revision 1 is commit `a6776405`; the review is `f561d086`.

| finding | what changed in this record | where |
|---|---|---|
| **BL-1** stub bytes; scope | §6 rewritten: the probe prints raw only `0xD8`–`0xFF` and a digest per window of the rest; the committed log holds no stub or firmware byte beyond the words R0533 asked for; the comparison builds the same digests over the open builds. Q3 widened to *acquire, store, decode*; **Q4** added (raw bytes). | §2 (V12/V12b), §6, §10, §11 |
| **BL-2** | The probe unit is built `-fno-lto` (reasons in the spec §2.4); I2 restated truthfully; the fragment is checked by content. Record-side: §8 reason 3 and the lifecycle row. | §8, §11 (spec §1, §2.4, §6.2) |
| **BL-3** Q2 | Q2 reposed with the reviewer's four points and a recommendation. | §8 reason 5, §10 |
| **C1** | The frozen R0533 sentence ("where both texts agree it is readable", `docs/gate0_research.md:666-667` of R0533) is corrected here and listed in the release document. | §4 B1, release document |
| **C2** | "No PDF tool is installed" was wrong: `pdfminer` 20221105 is installed and reads the 129 MB DDI 0487 (about 60 s for 2,400 pages). DDI 0487 Issue M.d **read** for the reviewer's points; short excerpts with page numbers in `docs/sources/`; **it changes the classification of V6 and V8** (the architecture is wider than the TRM about `CPTR_EL3.TCPAC`). The points still unread are register rows owned by R0535's Gate 0. | §2, §4, §9, §11, §12, §13 |
| **C3** | Rows: fragment lifecycle; R-PROBE-FWREV trigger concrete; R-PROBE-TCPAC; R-PROBE-ABORT. | §11 |
| **C4** | Containment order and wording: B2, then B3, then B1; `CBAR_EL1` is B1 with its own marker; Class A step markers; "a lost sitting", not "nothing else"; "flushed to the wire" reworded. | §2, §3, §4 |
| **C5** | Q1 and the identity argument qualified (same image name against HEAD; Kickstart configuration required; other configurations by R6/R7). | §7, §10 Q1 |
| **C6** | Digest windows per build; equality is *expected*; a drift of the firmware's source from the pin is a second cause of a NO MATCH. | §6 |
| **C7**, **C8** | Pass-rule and test gaps (spec §5, §5.1, §6). Record-side: V16, V10, V5 rows. | §2, spec |
| **C9** | "No new ADR" is to be recorded in the milestone state at the freeze. | §8 |
| minor notes | "nothing committed" re-worded; the CMake line references re-read; `sweep.py` in the scratchpad is stated as a limit; the prefetch-field reading is called a state reading. | below, §13 |

**Date:** 2026-10-08. **Scope:** Gate 0 (research) and, in `specs/substrate_probe.md`,
Gate 1 (specification) of R0534. Documents only: no `src/`, `include/`, `tests/`,
`tools/`, ADR, Manifest or Roadmap edit; `reference/` untouched; nothing run
on the board. Revision 1 is committed (`a6776405`), revision 2 is not. R0533's record and its excerpts are the starting
evidence (`releases/R0533_SMP_Substrate_Gate0/`, cited as **R33 §n**).

**Grades, as in R33:** **[read]** the cited source, repository line or recorded
capture carries the claim (verbatim where quoted); **[inferred]** derived from [read]
facts by a stated step; **[hypothesis]** rests on the firmware stub (ADR-0073 S3,
hypothesis-grade, quoted never copied), on the Raspberry Pi `config.txt` documentation
(ADR-0073 A1, hypothesis-grade) or on nothing yet observed. Every quotation is checked
by `docs/sources/verify_quotes.sh` (Arm, Broadcom and repository text: **133 checks,
ALL QUOTATIONS PRESENT**; revision 1 said 99, the script had 104 by the reviewer's run)
or `docs/sources/verify_stub_fragments.sh` (the stub, against
a copy fetched at R33's pin: **35 checks**, STUB PIN AND FRAGMENTS VERIFIED). New excerpts are cut from
R33's extractions of the same pinned PDFs; R33's own excerpts are read in place; the
**DDI 0487 excerpts (S5) are short cuts of a pdfminer extraction of the PDF held outside the
tree** (Issue M.d; sha256 `80d589a4…eee3d5`, the full value in each excerpt's header — R0533 and
revision 1 abbreviated the tail as `…5d3`, a slip, the prefix is the same; the title page
prints "Document quality: EAC" and does not say what that grade means, so it is recorded, not
interpreted).

---

## 1. What the probe is for

R0533 left these unread (R33 §8, "Limits"; the register of `R0533_SMP_Substrate_Gate0.md`):

| R33 row / question | what would settle it | settled by (this record) |
|---|---|---|
| **R-SMP-STUB** — the stub's behaviour (spin table, EL, SMPEN, `ACTLR_EL3`, GIC Group 1) is hypothesis-grade | an observation of core 0's state after the firmware, and of the memory the stub occupies | §2 values V4–V9, V12–V15, and the digests of the stub's bytes (§6): the stub's *effects* are readable on core 0; the *release of a released core* is R0535's |
| **R-SMP-GICREV** — the silicon's GIC-400 revision | `GICD_IIDR`, `GICC_IIDR` | V19, V22 |
| **R-SMP-L2** — the cluster L2's size | `CCSIDR_EL1` for the L2 | V10 |
| **R-SMP-PREFETCH** (Q7) — the stub's `CPUECTLR_EL1` write clears the prefetch distances | `CPUECTLR_EL1` | V13 |
| **R-SMP-LOADADDR** — S7 says 64-bit images load at `0x200000`; the board loads at `0x80000` | the firmware's own entry word | V16 (`kernel_entry32`, the raw `fc` word, §6) |
| the "stub in effect" (R33 §1) | the stub's bytes in RAM against the pinned source | §6 (digests against builds of the pin) |
| H2 — the card's boot partition | answered by Francesco (no `armstub*.bin`; `start4.elf` 2026-06-18), R0533 | §9 |
| R33 §2.2 — "core 0 relies on the stub for SMPEN" | `CPUECTLR_EL1` | V13 |
| R33 §2.4 — `CPACR_EL1`/`CPTR_EL2` assumed at reset | the two registers | V6, V8 |
| R33 §2.6 — `HCR_EL2.IMO` "keeps the value the stub left" | `HCR_EL2` | V5 |
| R33 §2.1 — `CPUACTLR_EL1` bit 7 (WFE as NOP) "noted for R0534" | `CPUACTLR_EL1` | V14 |

R33's R0534 row also lists `CBAR_EL1` (V11) and `HCR_EL2` (V5); the brief adds
`L2CTLR_EL1` (V15). Two requests are answered with a correction, not a read of what was
asked: **`L2CTLR_EL1` does not hold the L2's size** (§2, note c), and the **firmware
revision is not read by the probe** (§2, note e).

---

## 2. The values: what, how, where it is read, whether it can trap

All reads are by core 0, at **EL2**, with the MMU off, before `boot.S` writes anything
(§3 shows why EL2 and why before). "EL2 access" is the accessibility table of the cited
TRM section (columns EL0, EL1(NS), EL1(S), EL2, EL3(NS), EL3(S)). **Class A** = no
gating the sources read show that could trap an EL2 read; **Class B** = a register or a device
window whose reachability depends on something EL3 or the SoC did (§4): **B1** the
implementation-defined registers (`CBAR_EL1`, `CPUECTLR_EL1`, `CPUACTLR_EL1`, `L2CTLR_EL1`),
**B2** the GIC window, **B3** two architectural registers EL3 can trap (`CPTR_EL2`,
`CPACR_EL1`: `CPTR_EL3.TCPAC`, DDI 0487; **new in revision 2**, they were Class A in revision 1).
Execution order is Class A, memory, B2, B3, B1 (spec §2.3).

| id | value | instruction / access | source and section | EL2 access | class | expected (basis) |
|---|---|---|---|---|---|---|
| V1 | exception level | `mrs CurrentEL` | architectural; **board-proven**: `boot.S:43` reads it at entry | n/a | A | 2 [read: `01-boot1_c0-rpo.log:6` "firmware entry EL=2"] |
| V2 | `MIDR_EL1` | `mrs` | S1 §4.3.1, Table 4-16 | read-only ID | A | `0x410FD083` [read: R33 §1, the log's `[PMU] midr=0x410FD083`; S1 Table 4-1 reset] |
| V3 | `MPIDR_EL1` | `mrs` | S1 §4.3.2, Table 4-17 ("Indicates the core number in the Cortex-A72 processor.") | read-only ID | A | `0x80000000` — bit 31 RES1, [1:0] = core 0 [inferred from Table 4-17; Table 4-1 lists `0x80000003h` with a footnote `h` that is not in the excerpt] |
| V3b | `CNTFRQ_EL0` | `mrs` | architectural; board-proven at EL1 (`main.c:917`); **at EL2 [read] DDI 0487 D24.10.1: a plain read** | n/a | A | 54,000,000 [read: log `cntfrq=54000000`] |
| V4 | `SCTLR_EL2` | `mrs` | S1 Table 4-3 (reset `0x30C50838`, §4.2.3) | EL2's own register | A | `0x30C50830` if the stub's `SCTLR_EL2` write ran; `0x30C50838` if nothing wrote it [hypothesis: S3 `ldr x0, =0x30c50830` / `msr SCTLR_EL2`] — **a fingerprint**: the two differ in bit 3 only |
| V5 | `HCR_EL2` | `mrs` (before `boot.S:52`'s `orr`) | S1 §4.3.34; the board already reads it (`boot.S:52`) | EL2's own register | A | `0x0` (reset; the stub never writes it) — bits that matter: [31] RW, [27] TGE, [14] TWE, [13] TWI, [5] AMO, [4] IMO, [3] FMO. `boot.S:51-53` ORs only `RW` and keeps every other bit the firmware left, so what is read is what EL1 runs under today [read] |
| V6 | `CPTR_EL2` | `mrs` (marker, flush, skip token `cptr`) | S1 §4.3.35 ("EL2 … RW"); **DDI 0487 D24.2.37 and D24.2.38: `CPTR_EL3.TCPAC` = 1 traps EL2 accesses to it to EL3 [read]** | RW in the TRM, **trappable to EL3** | **B (B3)** | `0x000033FF` [read: reset, S1 Table 4-13]; TFP (bit 10) = 0 |
| V7 | `ACTLR_EL2` | `mrs` | S1 §4.3.33 ("EL2 … RW") | EL2's own | A | `0x0` [read: reset] — bit 1 = CPUECTLR access control |
| V8 | `CPACR_EL1` | `mrs` (marker, flush, skip token `cpacr`) | S1 §4.3.32 ("EL2 … RW"); the TRM's `CPTR_EL3.TCPAC` is "from EL1" (§4.3.40) and resets "not trapped", but **DDI 0487 D24.2.38 and D24.2.35: TCPAC traps EL2 *and* EL1 accesses to `CPACR_EL1` to EL3 [read]** | RW in the TRM, **trappable to EL3** | **B (B3)** | `0x0` (FPEN reset `0b00`) |
| V9 | `CLIDR_EL1` | `mrs` | S1 §4.3.23, Table 4-38 | RO at EL2 | A | `0x0A200023` [inferred from Table 4-38: Ctype1 `0b011`, Ctype2 `0b100`, LoC `0b010`, LoUIS `0b001`, LoUU `0b001`; the TRM's prose for LoC/LoUIS looks transposed ("L3 cache", "L2 cache"), the numbers are what is predicted] |
| V10 | `CCSIDR_EL1` for L1D, L1I, L2 | `msr CSSELR_EL1` ∈ {0, 1, 2}; `isb`; `mrs CCSIDR_EL1`; the prior `CSSELR_EL1` restored | S1 §4.3.22 (Table 4-37), §4.3.25 (CSSELR: Level `0b001` = "Level 2.", InD `0` = "Data or unified cache.") | CCSIDR RO, CSSELR RW at EL2 | A | one of Table 4-37's encodings: L1D `0x701FE00A` (32 KB), L1I `0x201FE012` (48 KB), L2 one of `0x703FE07A`…`0x71FFE07A` (512 KB … 4096 KB). Size = (NumSets+1) × (Associativity+1) × 64 [read: "Indicates the (number of sets in cache)" − 1, line size "Returns 0b010 … 64"] |
| V11 | `CBAR_EL1` | `mrs s3_1_c15_c3_0` (marker, flush, skip token `cbar`) | S1 §4.3.70 ("Holds the physical base address of the memory-mapped GIC CPU interface registers."); §8.2.4 | RO at EL2 in the TRM's table, no condition; an `s3_1_c15` encoding, contained with its neighbours (C4) | **B (B1)** | informational: PERIPHBASE is "an input … determines the reset value", the integrator's; `0x4C0040000` would equal S4 §6.5.1's GIC base; any value is recorded |
| V12 | spin-table words | 64-bit loads at `0xD8`, `0xE0`, `0xE8`, `0xF0`, **printed raw** (the range R0533 asked for) | S3 (hypothesis) | a memory read, MMU off (§5.4) | A | all zero (cores 1–3 still spinning; core 0's word unused; at `0xF0` the build has the stub's magic and the firmware reads and clears it) [hypothesis: S3 `.org 0xd8…0xf0`, `cbz x4, secondary_spin`] |
| V12b | the stub's low memory, as digests | 32-bit loads over fifteen windows (`0x000`–`0x0D7` in seven, `0x100`–`0x1FF` in eight), FNV-1a 64 (spec §2.3); **no raw byte** outside `0xD8`–`0xFF` | S3 (hypothesis) vs the board | idem | A | equals the digests of a build of the pinned stub, window by window, for every window that build defines (the 256-byte build defines seven): **expected**; the firmware patches `0xF0`–`0xFC` (printed raw, reported, not compared) — §6 |
| V13 | `CPUECTLR_EL1` | `mrs s3_1_c15_c2_1` | S1 §4.3.67 (encoding "MRS <Xt>, S3_1_c15_c2_1"), Table 4-79 | **see §4** | **B** | `0x0000000000000040` if the stub's `msr CPUECTLR_EL1` is the last writer (SMPEN set, prefetch distances `0b00`); reset is `0x0000001B00000000` [read: S1 Table 4-15] |
| V14 | `CPUACTLR_EL1` | `mrs s3_1_c15_c2_0` | S1 §4.3.66, bit [7] ("Executes WFE instruction as a NOP instruction") | **see §4** | **B** | `0x0` (reset; the stub writes none) |
| V15 | `L2CTLR_EL1` | `mrs s3_1_c11_c0_2` | S1 §4.3.58 | **see §4** | **B** | reset-derived `[25:24]` = `0b11` (four processors); `[2:0]` = `0b010` and `[5]` = 1 if the stub's `orr 0x22` ran (3-cycle data RAM latency, 1-cycle setup) [hypothesis: S3 "Set L2 read/write cache latency to 3"] |
| V16 | `kernel_entry32`, `dtb_ptr32` | the raw `fw` words at `0xFC`, `0xF8` (32-bit loads) | S3 | memory | A | `0x00080000` and a non-zero address [hypothesis: S3 `ldr w4, kernel_entry32`] |
| V17 | `GICD_CTLR` | 32-bit load at `0xFF841000` | S2a Table 3-1 ("0x1000-0x1FFF Distributor"); S4 §6.5.1; S2b §4.3.1 | MMIO | **B** | non-secure view: bit 0 = 1 if the secondaries' Secure write of 3 landed [hypothesis: S3 `setup_gic`] |
| V18 | `GICD_TYPER` | `0xFF841004` | S2b §4.3.2 ("No usage constraints."), Table 4-6 | MMIO | B | `0x00000466` — ITLinesNumber 6 (S4: NUM_SPIS = 192 → 32 × 7 IDs), CPUNumber 3 (NUM_CPUS = 4), SecurityExtn 1, LSPI unknown [inferred] |
| V19 | `GICD_IIDR` | `0xFF841008` | S2b §4.3.3 ("No usage constraints."); S2a §1.6 | MMIO | B | `0x0200143B` (r0p1) [read: S2a Table 3-2, §1.6] |
| V20 | `GICC_CTLR` | `0xFF842000` | S2a Table 3-1 ("0x2000-0x3FFF CPU interfaces"); S2b §4.4.1 | MMIO | B | non-secure copy "can control only Group 1 interrupts" — recorded |
| V21 | `GICC_PMR` | `0xFF842004` | S2b §4.4.2 | MMIO | B | recorded (the non-secure view of the stub's `0xff`) |
| V22 | `GICC_IIDR` | `0xFF8420FC` | S2b §4.4.13 ("No usage constraints."), Table 4-48 ("0x2 for GICv2."); S2a Table 3-6 | MMIO | B | `0x0202143B` [read: S2a] |

Notes. **(a)** Hex is printed uppercase, as `put_hex32` does (`main.c:281-289`). **(b)**
`CSSELR_EL1` is the only **system** register the probe *writes*: it is a selector (a read of
`CCSIDR_EL1` needs it, S1 §4.3.22: "CSSELR_EL1 selects which Cache Size ID Register is
accessible"), `mmu.c:160-162` writes it before every use, and the probe restores the
value it found; S1 §4.3.25 gives it as RW at EL2 and "Banked for the Secure and Non-secure
states" (the non-secure bank is the one `mmu.c` later uses). **(c)** `L2CTLR_EL1`'s fields
are: L2RSTDISABLE monitor [31]; number of processors [25:24]; L2 cache protection [23]; L1
ECC/parity [22]; ECC enable [21]; inline ECC [20]; arbitration, tag and data RAM *slice*
presence [13:10]; tag RAM setup [9] and latency [8:6]; data RAM setup [5] and latency [2:0]
(S1 §4.3.58, the whole table is in `docs/sources/a72_trm_r0p3_l2ctlr_el1.txt`). **No field
gives a capacity.** R33's own register row names `CCSIDR_EL1` for the L2; the brief's
"`L2CTLR_EL1` (L2 size)" is a slip. `L2CTLR_EL1` is kept for two other facts (V15) and
because the stub writes it (S3). **(d)** The registers the probe deliberately does **not**
read: `MDCR_EL2` and `CNTHCTL_EL2` (the PMU's, `tests/check_pmu_confinement.sh` allows
`mdcr_el2` in `am_pmu_rpi4.c` and `boot.S` only; and `boot.S:60, 78` already reads them),
`L2ECTLR_EL1` and `L2ACTLR_EL1` (no R0535 decision rests on them), `ID_AA64PFR0_EL1` (the
GIC system-register field R33 §2.6 "consulted; not needed"), `SCR_EL3`/`ACTLR_EL3`/
`CPTR_EL3` (EL3-only: unreadable from EL2, which is exactly why their effects are read
instead). **(e)** The firmware revision (`sd: fw=`, `main.c:1737`, from the VideoCore
mailbox) is not read: a mailbox call needs a cache-coherent message buffer and the
firmware's property interface, `am_fb_rpi4.h` includes `aminds/` headers (R33 §3: the
substrate takes none), and H2 (answered) plus any Kickstart-image capture already carry the
information (§9). Deferred, not lost: **R-PROBE-FWREV**.

---

## 3. Where the probe has to run

**Finding F1.** `kernel_main` runs at **EL1**. `boot.S` reads `CurrentEL` into `x19`
(`:43-44`), and on the EL2 path (`:46-93`) writes `HCR_EL2` (`:52-54`), `CNTHCTL_EL2` and
`CNTVOFF_EL2` (`:60-63`), `MDCR_EL2` (`:78-80`), `SCTLR_EL1` (`:85-86`), `SPSR_EL2`/`ELR_EL2`
and executes `eret` (`:89-93`) — and its own comment says it: "EL2 is unreachable once we
have dropped." (`:58-59`). `kernel_main` is called after the drop (`:119-121`). **So
`SCTLR_EL2`, `HCR_EL2`, `CPTR_EL2`, `ACTLR_EL2` — and `CPUECTLR_EL1` whose write access
at EL1 needs `ACTLR_EL2` bit 1 (S1 §4.3.67 note `ax`) — are not reachable from
`kernel_main`; they are readable only on the EL2 path, and `HCR_EL2` only before `:52`.**
The brief's "where the boot banner prints `midr=` and other registers" does not help:
that is `print_pmu_reading` (`main.c:630`), which prints the PMU's reading at EL1.

**Consequence (the design the specification adopts).** The probe is a C function called
from `boot.S` on the primary core's path **before any EL2 write**, with a stack and a
cleared `.bss` (the C runtime it needs), printing at EL2. Three requirements follow:

1. *A stack at EL2.* `boot.S:96-97` sets `sp` only at `at_el1`; the stub never writes
   `SP_EL2` [inferred from R33 §2.1]. The probe path sets `sp` to `_stack_top` (the same
   16 KiB region, which lies **above** `__bss_end`, `link.ld`: "16 KiB stack, core 0 only
   - no other core reaches C code").
2. *A cleared `.bss`.* `uart0.c`'s transmit ring is in `.bss` (`g_uart0_tx_ring`,
   `g_uart0_tx_head`, `_tail`, …, `uart0.c:114-119`), and `boot.S:99-109`: "no C function may run before it." The probe
   path runs the same clear loop first. `at_el1` then clears again, so **`kernel_main`
   sees the state it sees today** (cost: one more 1.4 MiB store loop with the MMU off, a
   few tens of milliseconds, once, in the diagnostic image only).
3. *The UART.* `uart0_init()` is stateless MMIO (`uart0.c:120-162`: no `static` read), so the
   probe may call it; `kernel_main` calls it again (`main.c:2767`). Re-initialising
   disables the UART (`CR = 0`) and the transmit FIFO may still hold up to 32 bytes
   (`uart0.h`), so the probe ends with `uart0_tx_flush()` and a fixed wait of 20 ms on the
   generic timer (32 bytes × 10 bits ÷ 115,200 baud = 2.8 ms; 20 ms is 7× that — a derived
   figure, not a tuned one).

Alternatives considered and rejected:

- *Capture the EL2 values in assembly into callee-saved registers, print them from
  `kernel_main`.* Smaller boot change, but a trap on a Class B read then gives **no
  output at all** (nothing printed yet), which cannot be told from any other hang. The
  design below prints a marker before each Class B read.
- *Read only what EL1 can read.* Drops V4–V8 and V13–V15 — most of the point.
- *Install a `VBAR_EL2` table so a fault reports itself.* It writes EL2 state (the probe
  would no longer be read-only), designs the fault handling that R0535's ADR is to design,
  and cannot catch a trap routed to EL3 (§4). The marker-and-flush design gives the same
  *location* of a failure.
- *Run the probe in `kernel_main`, after `mmu_enable`.* The EL2 registers are gone (F1);
  the spin-table and stub words would be read through core 0's data cache instead of the
  uncached view a parked core has (§5.4).

**Before or after `mmu_enable` — answer.** *Registers:* independent of the MMU (the
accessibility tables of S1 list the Exception level only; A-v: nothing in the cited
sections makes an ID or control register read depend on `SCTLR_ELx.M`). *Memory words and
the GIC window:* **before is preferred** — with the MMU off "all memory accesses are treated
as Device-nGnRnE memory type" (Arm guide, quoted in `releases/R0374_Target_Configuration/
docs/gate0_arm_ground_truth.md:22-23`, R33 §2.1), so the loads go to DRAM and to the
device without core 0's cache in between: the view a parked core has (the stub runs with
"no WXN/I/SA/C/A/M", S3 `0x30c50830` [hypothesis]). After `mmu_enable` the same address
`0xD8` is Normal Write-Back (`mmu.c:109`), `mmu_enable` having cleaned and invalidated the
caches (`:139-191`) — equal on first touch, but the faithful view is the uncached one.

---

## 4. Trap analysis — what could fault, and what the design does about each

A trap here is not damage (nothing is written, §2 note b aside); it is a **silent hang**:
the image has no vectors (R33 §3, "exception vectors: none"), every core runs with D, A, I,
F masked, and `VBAR_EL2` is whatever the firmware left. The probe may therefore contain
only reads that are (a) provably not trappable, or (b) contained so that a hang names its
cause.

**Class A — no gating the sources show.** Every Class A read is an ID register readable at
every EL (V2, V3: no gating in S1 Table 4-16/4-17), EL2's own register — `SCTLR_EL2` and
`HCR_EL2`: **[read]** the MRS pseudocode of each (DDI 0487 D24.2.175, D24.2.61;
`docs/sources/ddi0487_md_hcr_sctlr_el2_mrs.txt`) has, for `PSTATE.EL == EL2`, a plain read
and no trap condition (the board already reads both, `boot.S:52`); `ACTLR_EL2` ("EL2 … RW",
§4.3.33) — or an EL1 register EL2 may access with no bit that can name it: `CLIDR_EL1`,
`CCSIDR_EL1` ("RO … EL2", §4.3.22), `CSSELR_EL1` ("RW … EL2", §4.3.25). `CurrentEL` is
`boot.S:43`. **`CNTFRQ_EL0` and `CNTPCT_EL0` at EL2: [read]** (revision 1: inferred) DDI 0487
D24.10.1 and D24.10.17: the pseudocode's EL2 branch is a plain read
(`docs/sources/ddi0487_md_cntfrq_el0_el2_read.txt`, `…cntpct_el0_el2_read.txt`); the traps in
those pages are for EL0 and EL1 (`CNTKCTL_EL1`, `CNTHCTL_EL2`). Reads from memory (V12, V12b,
V16) are loads from DRAM at addresses below the image (`0x80000`), mapped by nothing at all
(MMU off). "Class A" means *no gating shown by the sources read*; the `step` markers (spec I4)
make an unexpected hang in this class name its group.

**Class B — not provable safe from the admitted sources.**

*B1. `CPUECTLR_EL1`, `CPUACTLR_EL1`, `L2CTLR_EL1`, and `CBAR_EL1`.* S1 gives three statements
that do not agree on whether a **read** is gated:
- the accessibility table: `CPUECTLR_EL1` EL1(NS) "RWax", EL2 "RWay"; the notes say "ax
  Write access if ACTLR_EL3.CPUECTLR is 1 and ACTLR_EL2.CPUECTLR is 1, or …" and "ay Write
  access if ACTLR_EL3.CPUECTLR is 1." (§4.3.67) — **write** is what is conditioned; the same
  pattern for `L2CTLR_EL1` ("RWaj", "RWak", §4.3.58) and, **excerpted in revision 2**
  (C2; `docs/sources/a72_trm_r0p3_cpuactlr_accessibility.txt`), for `CPUACTLR_EL1` ("RWat",
  "RWau", "au Write access if ACTLR_EL3.CPUACTLR is 1.", §4.3.66);
- `ACTLR_EL3` bit [1]: "The register is not accessible from a lower Exception level. This
  is the reset value." (§4.3.39) — **accessible**, without "write";
- `ACTLR_EL2` bit [1]: "The register is not accessible from Non-secure EL1." (§4.3.33).

R33 (B-ii.2) already recorded this as unresolved for EL1; **at EL2 it is unresolved too**:
the table's wording favours "reads always allowed", the bit's wording favours "reads
trap to EL3 when `ACTLR_EL3` bit is 0" (a trap taken at EL3, where nothing in this project
runs and `VBAR_EL3` resets "UNK", S1 Table 4-12). *(Correction, C1: R0533's record, `docs/
gate0_research.md:666-667`, said "the probe reads it at EL2, where both texts agree it is
readable". They do not; this paragraph is right and R0533's sentence is wrong, the frozen
record is annotated in this release's document, not edited.)* **DDI 0487 does not settle it**:
the registers are IMPLEMENTATION DEFINED encodings (`s3_1_c15_*`, `s3_1_c11_*`), which the
architecture reserves to the implementation. The one architectural trap it gives for them,
`HCR_EL2.TIDCP` (D24.2.61, bit [20]), is a trap of **EL1** accesses to EL2
(`docs/sources/ddi0487_md_hcr_el2_tidcp.txt`) and says nothing of EL2's own; in the pages read
(the register descriptions D24.2 and D24.10 and the External abort text) nothing else names these
encodings. The TRM is therefore the only authority and it is ambiguous (**R-PROBE-TRAP**, §11). **If the stub hypothesis holds, the question is moot**: the stub writes `ACTLR_EL3`
with bits 0, 1, 4, 5, 6 (`ACTLR_VAL`, `msr ACTLR_EL3, x0`) before it drops to EL2 [hypothesis:
S3] — exactly the three gates the three reads need (bit 1, bit 0, bit 4). The probe's
other readings (V4: `SCTLR_EL2`; V12b: the digests) test the hypothesis *before* the first
Class B read, but cannot prove it. `CBAR_EL1` is in this block for a different reason (C4):
the TRM's table shows it "RO" at EL2 with no condition, so by the TRM it is not gated, but it is
an `s3_1_c15_c3_0` encoding in the family of its neighbours and R33/R0534 cannot show that it
is not gated like them; keeping it in the `cache` line would have lost `CLIDR_EL1` and
`CCSIDR_EL1` to a trap on it. **Disposition: contained, not justified safe** — the reads come
after everything Class A, each preceded by a marker line and a flush (spec I4), and each can be
removed from the build by a skip token (§7, spec §2.3).

*B2. The GIC-400 window (`0xFF841000`, `0xFF842000`).* Reads of non-banked ID and control
registers have no side effect [read: S2b/S2a descriptions; "No usage constraints" for
`GICD_TYPER`, `GICD_IIDR`, `GICC_IIDR`]. The risks are (i) the window not answering
(a GIC disabled by `enable_gic=0`, or an unmapped interconnect path); (ii) a *wrong register*:
**`GICC_IAR` (0x0C) and `GICC_AIAR`/`GICC_HPPIR` must never be read** — "This read of the
GICC_IAR always acknowledges the highest priority pending interrupt for the processor
performing the read" (S2b §3.4.3): an acknowledge is a state change. (The quotation supports
`GICC_IAR` only; that `GICC_AIAR` and `GICC_HPPIR` belong with it is **[inferred]** from S2b's
register descriptions, which this record does not quote. They are excluded because they sit next
to it and are not needed, not on the strength of a citation.) The probe reads
exactly six GIC words (V17–V22, offsets `0x000`, `0x004`, `0x008` of the distributor and
`0x000`, `0x004`, `0x0FC` of the CPU interface), as 32-bit loads, and a structural check
(spec §6.2) fails on any other offset. **What a non-answering window does** (revision 2,
**[read]** DDI 0487 D20.4.4, `docs/sources/ddi0487_md_external_abort_target_el.txt`): a
synchronous External abort taken from EL2 targets EL2 ("EL2, if taken from EL2"), unless
`SCR_EL3.EA` is 1, when it targets EL3. Under the stub hypothesis `SCR_VAL` has no `EA` bit
[hypothesis: S3, `verify_stub_fragments.sh` checks that `SCR_EA` is absent], so the abort would be
taken to EL2, whose vector is whatever the firmware left: a hang or a jump to garbage, either
way no further output. **Whether the BCM2711 interconnect raises an abort or stalls the bus for a
Device load to a window that does not answer is the SoC's behaviour: not in the DDI pages
read, not in S4 as read — R-PROBE-ABORT** (§11), owned by R0535's Gate 0, which designs the
vector and fault report. Evidence the window is live: the default is
`enable_gic=1` on the Pi 4B [hypothesis: S7, ADR-0073 A1] and "The BCM2711 contains an ARM
GIC-400 interrupt controller, which is enabled by default" [read: S4 §6.3]; both say
"default", neither says "on this card". **Disposition: contained** like B1 (marker, flush,
skip token), and run *before* B1 (C4: a B1 hang no longer costs the GIC values).

*B3. `CPTR_EL2` and `CPACR_EL1` (new in revision 2, from DDI 0487; C2).* Revision 1 called both
Class A: "the only trap bit that could name `CPACR_EL1`, `CPTR_EL3.TCPAC`, is 'from EL1'" (S1
§4.3.40). The architecture is **wider than the TRM** and says so in two places **[read]**:
the description of the bit — "TCPAC, bit [31] Traps all of the following to EL3, from both
Execution states and any Security state. • EL2 accesses to CPTR_EL2, … • EL2 and EL1 accesses to
CPACR_EL1 …" (D24.2.38, `docs/sources/ddi0487_md_cptr_el3_tcpac.txt`) — and the `MRS`
pseudocode of each register, whose `PSTATE.EL == EL2` branch is `if HaveEL(EL3) &&
CPTR_EL3().TCPAC == '1' then … AArch64_SystemAccessTrap(EL3, 0x18)` (D24.2.37, D24.2.35;
`…cptr_el2_mrs.txt`, `…cpacr_el1_mrs.txt`). The architecture also gives the bit's reset as
"architecturally UNKNOWN", where the TRM gives "not trapped". So **a Non-secure EL2 read of
either register traps to EL3 if EL3 left `TCPAC` = 1.** Under the stub hypothesis the question
is moot (`msr CPTR_EL3, xzr`, [hypothesis: S3]), but the hypothesis is what the probe tests, so
V6 and V8 are **contained like B1**: marker, flush, skip token (`cptr`, `cpacr`), run after B2
and before B1. A hang at their markers is **R-PROBE-TCPAC** (§11). (`CPACR_EL1` is also
trappable by `CPTR_EL2.TCPAC` for EL1 accesses, which is irrelevant at EL2.)

**What a hang would mean.** A hang after a B1 marker is a finding of the first rank —
`ACTLR_EL3.CPUECTLR` (or its siblings) is 0 or reads are gated, so the stub hypothesis is
wrong for this card — and is **R-PROBE-TRAP**; after a B3 marker it is **R-PROBE-TCPAC**
(`CPTR_EL3.TCPAC` = 1, which also contradicts the stub); after a B2 marker, R-PROBE-ABORT or
a GIC that is not enabled. **It costs, at worst, a lost sitting: a power cycle restores
everything the probe changed (nothing it wrote persists).** *(Revision 1 said "one sitting and
nothing else". That overstated it: what an exception taken to EL3 does on a stub that installs
no vectors is unconstrained — `VBAR_EL3` resets UNKNOWN — so the hang is the expected symptom,
not a proved one, and the accepted risk is a lost sitting, nothing more that this record can
show.)*

---

## 5. The GIC window, the mapping, and the memory words

**5.1 Addresses [read + inferred].** S4 §6.5.1: "If Low Peripheral mode is enabled this base
address becomes 0xff840000." S2a Table 3-1: "0x1000-0x1FFF Distributor", "0x2000-0x3FFF
CPU interfaces". So `GICD` = `0xFF841000`, `GICC` = `0xFF842000` [inferred]; the stub
agrees (`#define GIC_DISTB 0xff841000`, `#define GIC_CPUB 0xff842000`) [hypothesis: S3].
That the board is in Low Peripheral mode is **observed**: the UART the project drives is at
`UART0_BASE 0xFE201000` (`uart0.c`), S4 §1.2.4 "visible to the ARM at 0x0_FEnn_nnnn if Low
Peripheral mode is enabled", and the boots work. (Context, hypothesis-grade, ADR-0073 A1:
the Raspberry Pi documentation says high peripheral mode is entered by `arm_peri_high=1`
and that a high-peripheral stub (`armstub`) is then needed; this card's `config.txt` sets
neither, §9. The same pinned Makefile builds a `-highperi` stub, §6.)

**5.2 Is it mapped by `mmu.c`? Yes — no change, and none needed.** `build_tables`
(`mmu.c:99-126`) maps `0xC0000000`–`0xFFFFFFFF` in 512 two-MiB blocks, `device_block` for
every block at or above `MMU_DEVICE_BASE 0xFE000000` ("above it is MMIO and MUST be
Device-nGnRnE.", `:115`; `mmu.h:69`). `0xFF841000` lies in the block `0xFF800000`–`0xFF9FFFFF`
(entry `i = 508`): Device-nGnRnE, PXN and UXN. [inferred; the arithmetic is the file's.]
**A mapping change is therefore not in scope; it is not needed even for R0539** (the GIC
driver's own window is the same block). The probe nevertheless reads before `mmu_enable`
(§3), where everything is Device-nGnRnE by the MMU-off rule, which is the same attribute.

**5.3 Access width.** The GIC's registers are 32-bit; the probe uses single 32-bit `ldr w`
loads (a `volatile uint32_t` read), as `uart0.c` does for its registers. (S1 §8.2.1 says
"Access to these registers must be with the single word load and store instructions" of
the *A72's own* GIC CPU interface block; it is not this controller, but the discipline is
the safe one for any GIC.)

**5.4 The spin-table words and reading them [hypothesis: S3].** `armstub8.S` places
`spin_cpu0` at `0xD8`, `spin_cpu1` at `0xE0`, `spin_cpu2` at `0xE8`, and `spin_cpu3`/
`stub_magic`/`stub_version` at `0xF0`, `dtb_ptr32` at `0xF8`, `kernel_entry32` at `0xFC`
(`.org` directives; the comment: "FW clears the next 8 bytes after reading the initial
value, leaving # the location suitable for use as spin_cpu3"). A secondary leaves its
`wfe` loop when `ldr x4, [x5, x6, lsl #3]` returns non-zero (`cbz x4, secondary_spin`).
**Reading a word cannot release a core**: release is a *store* of a non-zero value followed
by an event; the probe issues loads only, no `sev`, no `wfe`, no store, no cache
maintenance (`dc`, `ic`) of any kind (checked, spec §6.2). A load by core 0 does not
generate a wake-up event.

---

## 6. The stub identification — the strongest single observation available

The stub is loaded at address 0 by the firmware (S3: linked `--section-start=.text=0`;
R33 §2.1). If the **bytes** in RAM at `0x000`–`0x1FF` are the pinned source's, the stub in
effect is that code, which turns R-SMP-STUB's "which stub" from [hypothesis] to
[observed]. This needs no register read and carries no trap risk.

**What is printed and what is committed (BL-1, revision 2).** Revision 1 had the probe print
the 512 bytes as sixteen `mem` lines and the sitting commit them in `tests/target/01-probe.log`.
That contradicted the specification's own sentence ("stores no stub byte in the repository")
and ADR-0073 in two ways. *On a match* the log would be an assembled copy of the open-source
stub, against Francesco's ratified term "read and cited at a pin, never copied into the tree"
(ADR-0073, S3, item 3). *On a no-match* it would store part of the closed firmware's own code,
and S5 says closed binaries "each needs asking" (verified, `verify_quotes.sh`). And R0533's
approval of the probe covered "the words at `0xd8`–`0xff`" (R33 `docs/gate0_research.md:439`),
not a dump from `0x000`. Revision 2 therefore prints:

- **raw**: the words at `0xD8`–`0xFF` — four 64-bit spin-table words and the two 32-bit patched
  words (`dtb_ptr32`, `kernel_entry32`) — the range R0533 asked for, and the only place the
  record needs a value (V12, V16);
- **a digest** (FNV-1a 64; the algorithm, byte order and test vectors are in the spec §2.3) of
  each of fifteen windows covering the rest: `0x000`–`0x0D7` (six of 32 bytes and one of 24)
  and `0x100`–`0x1FF` (eight of 32).

The comparison (spec §3.4) computes **the same digests over three builds of the pinned source**,
made from a copy the reader fetches and the recipe `stub_build_recipe.sh` (builds in a temporary
directory, removed on exit). The committed log therefore holds the approved words and fifteen
64-bit hashes of windows of firmware memory, and **no stub or firmware byte beyond the approved
words** (spec I7; checked by `check_log_grammar.sh` before any log is committed, A9). A hash is
not a copy: the 64-bit digest of a 32-byte window cannot be turned back into it. A decoding of
a non-matching dump would need the bytes, which this design never acquires: that is **Q3**
(acquire, store, decode) and **Q4** (print, and keep outside the tree).

**Why 512 bytes [derived].** Building the pinned `armstub8.S` with the pinned Makefile's own
recipe (`stub_build_recipe.sh`, toolchain `arm-gnu-toolchain 15.2.rel1`) gives:

| build | size | sha256 of the built binary |
|---|---|---|
| `armstub8.bin` (no GIC) | 256 bytes | `4c5d4f2bc966357742e1c5327155f6b3b127ea94dcfa838618ac1bbd73fbb659` |
| `armstub8-gic.bin` (`-DGIC=1 -DBCM2711=1`) | **512 bytes** | `9e7faeba7f3f0499caf476b68e669be02f1dc6b671ad53dc091f4ec4cf60aae0` |
| `armstub8-gic-highperi.bin` | 512 bytes | `a3e8c855d45c8cf1f79e8c1229a9263dbeb4aa67393f495d23db6d4784debe70` |

(Rebuilt for revision 2 in the session's scratchpad: the three hashes are those of revision 1.)
These are facts about *builds*, recorded; the bytes are **not** stored and the comparison is
done by a tool that reads a reader-fetched copy (`verify_stub_pin.sh`'s pattern). **The windows
are defined per build (C6):** the 256-byte `armstub8` build defines only `0x000`–`0x0FF`, that
is the first seven windows (to `0x0D7`) and the raw words; the board's bytes at `0x100` and
above are not described by it and are reported, not compared. The two 512-byte builds define
all fifteen. The three builds differ in windows the tool asserts before it reads any capture:
plain against GIC in the first window (`000`), GIC against high-peripheral in windows `0A0` and
`140` (the GIC variants carry `setup_gic` at `0x100` and its literal — `0xff841000` low,
`0x4c0041000` high — at `0x148`; the low-peripheral variant's `LOCAL_CONTROL` literal is
`0xff800000`). So the digests discriminate **three candidates and "none of them"**.
Toolchain differences cannot move an assembler-only file's encodings (no compiler pass is
involved; the literal pool is the assembler's), so **equality on every window a build defines is
*expected*** — the strongest grade this supports. It is not "likely" the board matches: the
firmware's built-in stub is that of the firmware vintage (`start4.elf` 2026-06-18), and its
*source* may have moved from the pin (`439b6198`) since; **a NO MATCH has two causes this
design cannot tell apart** — a different stub, or the same stub's source revised after the
pin. The firmware patches at least `0xF0`–`0xFC` (the stub's own comment: it "clears the next 8
bytes", and `dtb_ptr32`/`kernel_entry32` are filled for the primary core) — those words are
printed raw and **reported, never compared** (V16: `kernel_entry32` expected `0x00080000`, the
load address the board in fact uses, `link.ld` `. = 0x80000`; this is the **observation
R-SMP-LOADADDR asked for**, independent of S7).

**Boundary — a non-matching dump (ADR-0073 S5).** If the digests match none of the three
builds, the bytes belong to a stub that is not the open source at the pin, i.e. either **the
closed firmware's own code** or a later revision of the open one. ADR-0073 S5: "the firmware's
closed binaries, QEMU, and any Arm document other than those named, **each needs asking**".
The probe's output is data from the board; digests are not that code and cannot be decoded.
*Reading the bytes as instructions* would be analysing a closed firmware component, and
*acquiring* them is already a step S5 puts to Francesco. The specification therefore stops at
"does not match" and records **R-PROBE-DISASM**: Francesco's rulings are required (Q3: may the
session acquire, store outside the tree, and decode; Q4: may the probe print the raw bytes and
the session keep them outside the tree) before anyone does. (Hash-and-compare against the open
source is within S3's "reference for design … confirmed by observation on the board".)

---

## 7. The image: a separate probe image, or a line in every image

**Rules that bear.**

- **ADR-0057 D6.0** (RATIFIED 2026-09-12): "**Every shipped image prints a `[PMU]` block on
  its console**, Kickstart included, permanently. That is a visible change to what the
  reconstructed machine emits, decided for measurement reasons, and it is put to Francesco
  as a convention rather than arriving as a consequence of D5." — and A2 (ADR-0072, R0532)
  adds a status-line field and says in terms: "new console output, decided for measurement
  reasons, exactly D6.0's class." **Any permanent addition to what every image prints is a
  Platform Output convention that needs Francesco's ratification** (an amendment of D6.0).
- **Francesco's instruction of 2026-09-24**, "riduci al minimo le evidenze di boot"
  (R0497; `PLATFORM_INPUT_MILESTONE_STATE.md`): boot evidence is to be minimised. A probe
  line in every image is the opposite.
- **Manifest §15.7 and §23.3** (`Aminds_Development_Manifest_v2.1.md`): "observation must
  not modify execution behavior;"; "The machine must remain deterministic with or without
  diagnostic tools enabled."; "Diagnostic capabilities must never become dependencies of
  the emulation core." An option that is *absent* from the shipped image satisfies this by
  construction.
- **The project's own diagnostic precedent**, same directory: `AMINDS_VSYNC_PROBE`
  (`CMakeLists.txt:158`: "R0510-B Gate 0: time ten 'set vsync' firmware calls at boot and
  print them (one UART line; nothing acts on it)", OFF; `main.c:3353`: "R0510-B Gate 0
  PROBE (2026-10-02)"), and `AMINDS_ENGINE_PROFILE` ("OFF by default, and with it OFF the
  shipped kernel8.img is BYTE-IDENTICAL", `CMakeLists.txt:82-83`). Neither needed an ADR or
  touched what a shipped image prints.
- **R0460** (`main.c`, "the IMAGE'S OWN NAME, first, before anything else"): every capture
  names its image first, and the options are in the banner (`CMakeLists.txt:200-260`).

**Decision: a build option, `AMINDS_SUBSTRATE_PROBE`, OFF by default; the image is the
ordinary plain image (Kickstart off) built with it ON and a name such as `r0534-probe`.**
With it OFF nothing is compiled: no new source, no `boot.S` instruction (the call is under
`#ifdef`), no banner text — the shipped `kernel8.img` of every configuration is
byte-identical to HEAD's, which is shown by hash (spec §6.1), and D6.0 is not engaged. With
it ON the banner config string gains ` substrate-probe=on` (and ` skip=…` when tokens are
set) after `engine-profile=yes`'s position, **above** the freeze at `CMakeLists.txt:257-260` (the `add_compile_definitions` block that freezes `_img_cfg`; `:260` is its `AMINDS_IMAGE_CONFIG` line)
(the warning at `:242-248` about appending after the freeze applies).

Not chosen: *a line in every image's banner* (needs D6.0's ratification and contradicts
R0497); *a separate target/executable* with its own `main` (a second image tree to keep in
step with `boot.S` and the linker script, for a probe whose purpose is to see the state the
*real* boot path sees; the option gives the same isolation with one source of truth);
*putting it in the Kickstart/benchmark images by default* (changes their layout —
R-LAYOUT-LOTTERY, ≈ 6.3 % between images — for no gain).

**Does the probe image give the Roadmap's "board benchmark before it ships"?**
`SMP_SUBSTRATE_MILESTONE_STATE.md`: "Every step passes the Reference build's host
verification and a board benchmark before it ships." R0534 ships a build option, OFF; the
bytes the board runs in every shipped image are identical to HEAD's (by hash), so the
previous sittings' benchmarks *are* this release's. The probe image itself is not a
benchmark image. That is the session's reading of the sentence; it is **Q1** below.
*Qualifications (C5).* The byte-identity holds for the same image name against HEAD, not against
earlier-named benchmark images, because the name is embedded in the image; and it is shown by
hash for the plain and the Kickstart bench configurations only (the ROM is required for the
latter, it is the benchmarked configuration), the others being covered by the checks of
`boot.S` and the generated build files (spec §6.1). Gate 4 must name the sitting that
benchmarked a tree whose source equals HEAD's.

---

## 8. Classification (Gate Model Policy) and the ADR question

**New architecture or new CPU state? No — Sonnet confirmed, with two disclosed firsts.**
Rule 13 escalates "ONLY when Gate 0's own dependency analysis concludes the release
introduces genuinely new architecture or new CPU state". R0534 writes no CPU state that
the machine or any later release depends on (one selector, restored, §2 note b), releases
no core, adds no vector, no stack for any core but core 0's existing one, changes no table,
and in the shipped images changes nothing. The **firsts** are **C executing at EL2** (never
done in this project) and the **second, conditional path in `boot.S`** that sets its own
`SP` and clears `.bss` before `kernel_main`, both in a diagnostic build. Neither is a boot path
the project keeps: the real EL2 path for every core is R0535's, under its own ADR and blind
Gate 2 (Opus), and the fragment here is deleted or stays OFF-by-default then (register row
R-PROBE-FRAGMENT, §11, owner R0535's Gate 2). Rule 13's third bullet leaves
"Gates 0, 1, and 5 … on Sonnet even in an escalated release"; the open question is Gates 2–3
only, and the answer is no. R33 §4.3 said Sonnet; **confirmed**; the blind Gate 2 attempt 1
agreed ("I agree with 'Sonnet, not new architecture'"). The sitting's risk (§4) is
a lost sitting, not a model question. Rule 14: no escalation is inferred; if Gate 3 or 4
finds a subtle machine-behaviour question (a DDI 0487 matter) the rule-13 second bullet
applies and the reason is recorded then.

**Does it need an ADR? No — if Francesco answers Q2 with an explicit yes.** Reasons, each from
precedent:
1. *Location.* ADR-0008's Decision: all Raspberry Pi 4 platform-specific code lives under
   `src/hal/rpi4/` ("Every future piece of Raspberry Pi 4 platform-specific code (display,
   …" in its Consequences). A new file and a conditional `boot.S` fragment there are inside
   the boundary it set; the file includes no `aminds/` header, so no boundary is crossed.
2. *Console.* ADR-0057 D6.0 is engaged by what **shipped** images print; an OFF option
   prints nothing in them (§7).
3. *`boot.S`.* The one precedent for editing the common path, ADR-0057 D2.5 (the
   `MDCR_EL2` clear, "amending ADR-0008"), shipped **in every image**, which is why it was decided in an ADR (ADR-0057). This edit ships
   in none.
4. *Diagnostic probes.* R0510-B's Gate 0 probe and the engine profile needed none.
5. *Architectural Authority (Manifest §6.3), and the milestone's own sentence.* Nothing in
   "core architecture, repository structure, development philosophy, and HAL boundaries" is
   modified. **But `SMP_SUBSTRATE_MILESTONE_STATE.md:84-86` says: "a new boot path, per-core
   stacks, vector tables, the coherency and interrupt configuration are architecture; each is an
   ADR with a blind Gate 2 and Francesco's ratification before code (§6.3)."** Revision 1 treated
   that sentence as out of play because the path is OFF-by-default and diagnostic; that is a
   *reading* of the sentence, and the reading is Francesco's (the blind review said so: "Reading
   it is Francesco's call, which is why Q2 is the right mechanism"). It is put to him as **Q2**
   with the four points in §10, and **no code is written before his answer** (BL-3).

*Bookkeeping (C9).* At the freeze, "no new ADR" (with Q2's answer, and the ADR-0008 annotation
if Francesco asks for it) is recorded in `SMP_SUBSTRATE_MILESTONE_STATE.md`, as the project
does (the blind review, C9, records the convention).

---

## 9. H2 and H1 - answered by Francesco, recorded in R0533

H2 is **answered and is not a step of the sitting**: "Hand-offs answered (2026-10-08)" in
`releases/R0533_SMP_Substrate_Gate0/R0533_SMP_Substrate_Gate0.md` records that the boot
partition holds **no `armstub*.bin`** and that `start4.elf` is dated **2026-06-18**. With a
`config.txt` that has no `armstub=` line (the repository's, 49 lines, none of `armstub=`,
`enable_gic=`, `kernel_address=`, `arm_peri_high=`), **the firmware's built-in stub is in
effect [read]**; that it is `armstub8.S` at the pinned commit stays **[hypothesis]**, and is
what the digests (section 6) test. The comparison is with the open-source builds
only (no card file to compare). The firmware vintage is 2026-06-18 (the date of
`start4.elf`); the probe does not read the firmware revision (section 2 note e).

H1 is **done** (DDI 0487 Issue M.d by its file name, outside the repository, sha256
`80d589a4645f…eee3d5`, never committed; the title page, read in revision 2, prints "ARM DDI 0487",
version "M.d", release date 30/Sep/2026, "Document quality: EAC"). **Revision 1 said "no PDF tool
is installed and a 129 MB extraction was not attempted". That was wrong** (C2): `pdfminer`
20221105 is installed (R0533 had used it on the Arm PDFs), the outline lookup that failed for
the reviewer needs `sys.setrecursionlimit` and returns page indices that are not usable here, and
a plain page-range extraction of 2,400 pages takes about a minute. **Revision 2 consulted it**,
by reading PDF page ranges 7250–10199 (D1.4 to D24.2) and 10800–11399 (D24.10, the Generic
Timer registers) outside the tree, for the points the review listed:

| point | result | grade | excerpt |
|---|---|---|---|
| EL2 reads of `CNTPCT_EL0` and `CNTFRQ_EL0` | plain reads in the EL2 branch of the MRS pseudocode; the traps are EL0/EL1's | [read] | `ddi0487_md_cntpct_el0_el2_read.txt`, `…cntfrq_el0_el2_read.txt` |
| EL2 reads of `SCTLR_EL2`, `HCR_EL2` | plain reads, no trap condition | [read] | `ddi0487_md_hcr_sctlr_el2_mrs.txt` |
| does `CPTR_EL3.TCPAC` trap EL2 accesses to `CPTR_EL2`, and EL2 accesses to `CPACR_EL1`? | **Yes, both** (TRM: "from EL1" only); TCPAC's reset is "architecturally UNKNOWN". V6, V8 become Class B3 | [read] | `ddi0487_md_cptr_el3_tcpac.txt`, `…cptr_el2_mrs.txt`, `…cpacr_el1_mrs.txt` |
| External abort on a Device load | a synchronous External abort taken from EL2 targets EL2, or EL3 if `SCR_EL3.EA` = 1. **Whether this SoC aborts or stalls for a window that does not answer: not in the DDI pages read nor in S4** | target [read]; behaviour unverified (R-PROBE-ABORT) | `ddi0487_md_external_abort_target_el.txt` |
| is a read of an implementation-defined register gated? | The DDI defers to the implementation; its one trap for the encodings (`HCR_EL2.TIDCP`) is EL1's. The TRM stays ambiguous | [read] that the DDI does not settle it (R-PROBE-TRAP) | `ddi0487_md_hcr_el2_tidcp.txt` |
| `CPUACTLR_EL1` accessibility (TRM, not DDI) | same write-only pattern as `CPUECTLR_EL1`: "RWau", "au Write access if ACTLR_EL3.CPUACTLR is 1." | [read] | `a72_trm_r0p3_cpuactlr_accessibility.txt` (the TRM PDF re-fetched, hash equal to R33's pin) |

Not read: the rest of the DDI. The sweep of what *was* read is in §12.

---

## 10. Questions for Francesco

**Q1 — the "board benchmark" sentence and an OFF-by-default release.** The milestone's
standing constraint says every step passes the host verification and "a board benchmark
before it ships". R0534's shipped images are byte-identical to HEAD's *for the configurations
hashed*: the plain configuration and the Kickstart bench configuration (the ROM is **required**
by the identity script, as the Kickstart bench is the benchmarked configuration); the
other configurations are covered by checks of `boot.S` and the generated build files (R6, R7),
not by hash. The argument holds for the same image name against HEAD, not against earlier-named
benchmark images (the name is embedded in the image); Gate 4 states **which sitting benchmarked a
tree whose source equals HEAD's**. The probe image is not a benchmark. *Recommendation: accept
byte-identity (shown by hash) plus the probe sitting as the release's board evidence, and no new
benchmark sitting.* If no, one benchmark of a Kickstart image against the last recorded one is
added to the sitting.

**Q2 — Architectural Authority (§6.3); the milestone's own sentence.** Four things, stated so the
answer is explicit (BL-3):
1. **This is the project's first C at EL2**, with its own `SP` and `.bss` clear, in a
   conditional `boot.S` fragment under an OFF build option (`AMINDS_SUBSTRATE_PROBE`), plus a new
   HAL file, `substrate_probe.c`.
2. **The milestone's standing sentence** (`SMP_SUBSTRATE_MILESTONE_STATE.md:84-86`) calls "a new
   boot path" architecture: "each is an ADR with a blind Gate 2 and Francesco's ratification
   before code (§6.3)". The release's defence — it is OFF by default, diagnostic, ships in no
   image, adds no state the machine depends on — is a *reading* of that sentence, and the reading
   is yours.
3. **If your answer is yes**, the cheap honest record is a **one-paragraph annotation of
   ADR-0008** saying that diagnostic EL2 fragments under OFF-by-default options are permitted,
   as ADR-0057 D2.5 annotated it for the `MDCR_EL2` clear. The release does not ask for the
   annotation; it would do it at its freeze if you want it.
4. **The fragment is not kept**: when R0535's ADR lands, its Gate 2 decides whether the fragment
   is deleted or stays OFF (register row R-PROBE-FRAGMENT).

*Recommendation:* **yes — proceed without a new ADR, and annotate ADR-0008 in one paragraph at the
freeze** (so the permission sits in the architecture record and not only in a release document),
leaving the real EL2 path to R0535's ADR. *If your answer is no*, R0534 stops at Gate 1 and an
ADR for the diagnostic path is drafted first. **No `src/` code is written before your answer.**

**Q3 — a digest that matches no open build (ADR-0073 S5).** Only if it happens: may the
session **acquire, store (outside the tree, as the DDI is), and decode** the firmware's own
bytes — which are closed — to learn what that stub does? *Recommendation: decide only if the
case arises;* the specification stops at "does not match" and the design never acquires the bytes.

**Q4 — the raw low-memory bytes (BL-1).** May the probe **print**, and the session **keep outside
the tree**, the raw bytes of `0x000`–`0x0D7` and `0x100`–`0x1FF` — **only if the digests match no
open build?** (The committed log never holds them.) It would need a further probe option and a
second sitting, designed then. *Recommendation: no for now; ask again only if it arises* (Q3 and
Q4 are one decision in practice: acquiring the bytes is Q4, using them is Q3).

---

## 11. Register — rows touched and opened

| row | change |
|---|---|
| **R-SMP-STUB** | stays open for *a released core* (R0535). Core 0's state — the stub's effects (V4, V13, V15), its bytes (§6, as digests), its spin words (V12) — is settled by the sitting, and the outcome is stated as *supported*, *refuted* or *mixed* (spec §5.1) |
| **R-SMP-GICREV** | settled by V19/V22 at the sitting |
| **R-SMP-L2** | settled by V10 (from `CCSIDR_EL1`, not `L2CTLR_EL1`) |
| **R-SMP-PREFETCH** | the *state* of the prefetch field settled by V13 (a state reading; Q7's measurement is a separate act) |
| **R-SMP-LOADADDR** | evidence by V16 (`kernel_entry32`) |
| **R-PROBE-TRAP** (new) | a hang at a B1 marker; reads of the implementation-defined registers may be gated and neither the TRM nor DDI 0487 settles it (§4 B1); owner: R0535's Gate 0; trigger: that outcome, or R0535's opening |
| **R-PROBE-TCPAC** (new, revision 2) | `CPTR_EL3.TCPAC` = 1 would trap EL2 reads of `CPTR_EL2` and `CPACR_EL1` to EL3 (DDI 0487 D24.2.38, [read]); the TRM says "from EL1" only; R0535 **writes** both on every core, so its Gate 0 must check the writes' trap conditions too; owner: R0535's Gate 0; trigger: a hang at a B3 marker, or R0535's opening |
| **R-PROBE-ABORT** (new, revision 2) | whether a Device load to a window that does not answer is a synchronous External abort (to EL2, or EL3 if `SCR_EL3.EA`; DDI 0487 D20.4.4 [read]) or a bus stall on the BCM2711: not in the pages read; owner: R0535's Gate 0 (it designs the vector and the fault report); trigger: a hang at a B2 marker, or R0535's opening |
| **R-PROBE-FRAGMENT** (new, revision 2; C3) | the `boot.S` fragment is deleted or stays OFF when R0535's ADR lands (G0 §8); owner: R0535's Gate 2; trigger: R0535's opening |
| **R-PROBE-DISASM** (new) | a digest comparison matching no open build; the bytes are neither printed nor stored; owner: Francesco (Q3, Q4); trigger: that outcome |
| **R-PROBE-FWREV** (new) | the firmware revision is not read by the probe (§2 note e); the built-in stub is the firmware's, so it depends on the firmware vintage; owner: R0535's Gate 0; trigger (C3, concrete): **any NO MATCH, any unexpected V4 or V13, or any change of `start4.elf`'s date on the card** |
| **R-PROBE-L2CTL** (new) | `L2ECTLR_EL1`, `L2ACTLR_EL1` not read; owner: R0536/R0538 Gate 0; trigger: the in-situ contention model wants L2 latencies |

---

## 12. Gate 0 protocol, applied (`docs/guides/GATE0_RESEARCH_PROTOCOL.md`)

### Family A — completeness

**A-i/A-ii, sweeps.** Text extractions are R33's, per page, from the same pinned PDFs
(S1: 575 pages; S2a: 59; S2b: 214; S4: 166); each name searched over every page,
case-sensitive, line breaks flattened (`sweep.py`, scratchpad, Python run with `-I`).
Names not already dispositioned in R33 §7:

| name | pages returned | disposition |
|---|---|---|
| S1 `CBAR_EL1` | 87, 212, 213 | **used** 212–213; 87 summary row (consulted) |
| S1 `PERIPHBASE` | 87, 213, 224, 238, 274, 320, 321, 323, 536 | **used** 213, 323; 320–321 (the *A72's own* GIC memory map, "must be marked as Device…", consulted: not this controller); 224, 238, 274 (AArch32 CBAR views, irrelevant); 87 summary; 536 signal table (irrelevant) |
| S1 `CCSIDR_EL1` | 77, 117, 118, 120, 135 | **used** 117–118; 77 summary; 120 (CLIDR/CSSELR text); 135 (consulted: `HCR_EL2.TID2` trap of EL1 reads — irrelevant at EL2) |
| S1 `CSSELR_EL1` | 77, 117, 118, 120, 121, 135, 257 | **used** 120–121; 257 AArch32 view (irrelevant) |
| S1 `CLIDR_EL1` | 77, 118, 119, 120, 135 | **used** 118–120 |
| S1 `CPUACTLR_EL1` | 49, 50, 87, 194–206, 294 | **used** 205 (bit 7), 206 (encoding); 194–204 the other bits (consulted: none bears on a decision); 49–50 power-down text, 87 reset value (`0x0`, **used**), 294 (prefetch note, irrelevant) |
| S1 `L2CTLR_EL1` / `L2CTLR` | 86, 168–172 / + 130, 131, 144, 221, 237, 302–305 | **used** 168–172 (the whole table: no capacity field); 86 reset; 130–131, 144 the `ACTLR_EL2`/`EL3` bits (**used**, R33); 221, 237 AArch32 views, 302–305 the L2 memory-system chapter (consulted: RAM slice / latency prose, no size statement beyond `CCSIDR`'s) |
| S1 `not accessible` | 131, 144, 145, 572 | **used** 131, 144–145 (the ACTLR bits, §4 B1); 572 (consulted: an unrelated debug-register statement) |
| S1 `SCTLR_EL2` | 78, 83 | **used** 78 (Table 4-3 reset `0x30C50838`), 83 (consulted: Table 4-13, extractor-scrambled row; 78 is cited) |
| S1 `GICCDISABLE` / "Configuration Base Address" | 75, 95, 112, 215, 226, 227, 323, 324, 536 / 87, 89, 212, 213, 224, 238, 239, 274, 320, 321, 323, 536 | as R33 §7 and above; **used** 323 |
| S2a `GICD_TYPER` | 15, 25, 34, 35 | **used** 34 (reset "Configuration-dependent"); 15, 25 (configurable options: `NUM_SPIS`-type text, consulted: no value), 35 footnote d (consulted) |
| S2a `GICD_IIDR` / `GICC_IIDR` | 34, 36, 59 / 40, 41, 45, 59 | **used** 34, 36 (§3.3 register description), 40–41, 45; 59 index |
| S2a `GICC_IAR` | 40, 54, 56, 57 | **used** 40 (the register's row); 54, 56, 57 (consulted: the interrupt-handling sequence, the same acknowledge rule as S2b) |
| S2a `ICPIDR2` | none | A-v: S2a does not name it; S2b does (the Identification registers, pp. 119–123, consulted): a peripheral-ID cross-check of `ArchRev` that `GICD_IIDR` already gives; **not read** |
| S2b `GICD_TYPER` | 24 pages (35 … 205) | **used** 88–89 (register description); the rest summary tables, pseudocode (3298, 3337, 3429: `ITLinesNumber`/`CPUNumber` usage, consulted: consistent with Table 4-6) and indices |
| S2b `GICD_IIDR` | 75, 84, 90, 120, 202–204 | **used** 90; the rest summaries and indices |
| S2b `GICC_IIDR` | 76, 120, 124, 152, 195, 202–204 | **used** 152; the rest summaries, indices; 195 (virtual CPU interface `GICV_IIDR`, "the same assignments", irrelevant) |
| S2b `GICC_IAR`, `GICC_AIAR`, `GICC_HPPIR` | 37 pages / 24 / 21 | **used** 50 (§3.4.3); the others are the interrupt-handling chapters, register-description pages (135, 139–140, 143–148: the acknowledge side effect, the reason these are *not* read) and indices |
| S4 `Low Peripheral` / `low peripheral` | 5, 6, 7, 93, 164 / none | **used** 5, 7, 93; 6 (Figure 1 label: "ARM view of the Address Map in “Low Peripheral” mode", consulted); 164 (the ARM_LOCAL base repeated, consulted) |
| S4 `0xff84` | 93 | **used** |
| S4 `enable_gic`, `armstub`, `spin`, `CBAR`, `PERIPHBASE` | none | A-v: S4 states the choice only as "with a setting in config.txt" (§6.1) and the GIC's configuration (`NUM_CPUS=4`, `NUM_SPIS=192`, §6.5.1) |
| S3 (the stub) | whole `armstub8.S` (240 lines) re-read for `.org`, the literal pool and `setup_gic`; `Makefile` (100 lines) for the build recipe | **used**; fragments checked by `verify_stub_fragments.sh` |
| S7 (config.txt docs, ADR-0073 A1) | not re-read | R33 read it; its claims stay hypothesis-grade; this record rests on none of them except the default of `enable_gic`, marked as such (§4 B2) |
| S5 DDI 0487 `TCPAC` (revision 2; PDF page ranges 7250–10199 and 10800–11399 only, names matched on whitespace-flattened page text) | 25 pages (7830 … 8815) | **used** 8610 (the bit, `CPTR_EL3.TCPAC`), 8607 (`CPTR_EL2` MRS), 8585–8586 (`CPACR_EL1` MRS). The rest are field text of other registers (`HCPTR.TCPAC`, `MDCR_EL2` and others at 8651, 8666, 8724, 8741, 8797, 8815; the nested-virtualization chapter at 7830; `CPTRMASK_EL2` at 8615) — **listed, not read one by one**; the AArch32 view (`HCPTR`) is irrelevant at EL2 in AArch64 |
| S5 `CPTR_EL3.TCPAC` / `CPTR_EL2.TCPAC` | 8610, 8651, 8666, 8724, 8741, 8797, 8815 / 7830, 8610, 8615, 8651, 8665, 8724, 8741, 8797, 8814 | as the row above |
| S5 `MRS <Xt>, CPTR_EL2` / `MRS <Xt>, CPACR_EL1` | 8607 / 8585, 8587, 8608 | **used** 8607 and 8585–8586 (`CPACR_EL1`'s own); 8587 is the `CPACR_EL12` accessor and 8608 is `CPTR_EL2`'s page showing the `CPACR_EL1` alias under `FEAT_VHE`, both consulted: the same EL2 branch and the same TCPAC trap |
| S5 `MRS <Xt>, HCR_EL2` / `SCTLR_EL2` / `ACTLR_EL2` | 8952 / 9750 / 8485 | **used** 8952, 9750 (plain EL2 reads); 8485: `ACTLR_EL2` is "IMPLEMENTATION DEFINED" in the DDI (the TRM's §4.3.33 is the authority, already used) |
| S5 `CNTPCT_EL0` / `CNTFRQ_EL0` | 31 pages (7936 … 11314) / 7933, 7934, 8458, 11208, 11209, 11217, 11286, 11287 | **used** 11292–11293 and 11208–11209 (the registers and their MRS pseudocode); 7933–7934, 8458, 11217, 11286–11287 (the Generic Timer overview, the encoding table and field text of the timer registers) — **listed, not individually read** |
| S5 `SCR_EL3.EA` | 7610, 7612, 7790, 7842, 7847, 8303, 8305, 8306, 8398, 9616, 9632 | **used** 8398 (D20.4.4, the target Exception level); the rest are statements of the same rule for other accesses (7610, 7612: the trace buffer, D6; 7790: `HDBSS` table updates, D8, "taken to EL2 or EL3, according to the value of SCR_EL3.EA") or were **not individually read** (7842, 7847, 8303, 8305, 8306, 9616, 9632) |
| S5 `TIDCP` | 23 pages (7671 … 9790) | **used** 8941–8942 (`HCR_EL2.TIDCP`); 9689, 9721 (further `TIDCP` bits of other registers), **not individually read** |
| S5 `MRS <Xt>, CNTPCT_EL0` | 11292 | **used** |
| S5, ranges not extracted | PDF pages 0–7249, 10200–10799, 11400–17149 | **not read**: the instruction set (C), the AArch32 chapters, the debug, trace and PMU register chapters. Any statement of the DDI outside the ranges is unverified |

**A-iii:** no completeness claim beyond the sweeps shown. **A-iv:** the same text-layer
survey as R33 §7 (no content-bearing page exists only as an image); the figures cited here
(none new) are quoted only as labels. **A-iv-bis/ter/quinquies:** the matcher (`pages()`
membership) and the printer (`sed -n` over the located lines) are separate operations;
flattened matching is `verify_quotes.sh`'s. One hazard met and repaired: a "narrow
no-break space" (U+2009) between "64" and "bytes" in S1's CCSIDR text made a quotation
fail until the quotation stopped before it — the script's check is the proof. **A-v:** every
"not stated" above names what is stated next to it (B1: the table says "Write access", the
bit says "not accessible"; `ICPIDR2`; `enable_gic`). **DDI 0487 (revision 2):** the text layer of
the extracted ranges was used as it is; whether any page of those ranges is image-only was not
surveyed (the register descriptions and pseudocode read are text, and the excerpts grep).
pdfminer places pseudocode lines in an order that is not always the page's (an `else`/`end;`
pair appears before the statement it closes in the CPTR_EL2 and CPACR_EL1 excerpts): the
excerpts are verbatim extractor output and are quoted as such.

### Family B — weighting

- **B-i.** Single-source claims: the L2 geometry rests on S1 Table 4-37 and will be
  *measured* (V10); the GIC ID values rest on S2a §1.6 / Table 3-2 and S2b Table 4-7/4-48
  (two independent statements of the product, and the board will say); the stub's effects
  rest on S3 and will be *observed* (V4, V13, V15, §6). Nothing is settled by S3 alone.
- **B-ii.** Conflicts: (1) *Is a read of an implementation-defined register gated?* — the
  accessibility notes (write only) against the `ACTLR_EL3`/`ACTLR_EL2` bit descriptions
  (access). Unresolved on the TRM text; neither is more authoritative on this point (both
  are S1). **Resolved by design, not by choosing** (§4 B1): the read is contained and
  marked, and the outcome is itself the evidence. (2) The brief's "`L2CTLR_EL1` (L2 size)"
  against S1 §4.3.58's field list: the register's own table wins, size comes from
  `CCSIDR_EL1`. (3) S1's prose for `CLIDR_EL1.LoC`/`LoUIS` ("L3 cache", "L2 cache" for
  `0b010`/`0b001`) against the numbering of the cache levels in the same section: the
  record predicts the numeric value, not the prose. (4) *The TRM against the DDI on
  `CPTR_EL3.TCPAC`* (revision 2): the TRM says the bit traps "direct access to CPACR_EL1 from EL1"
  and resets "not trapped"; the DDI says it traps EL2 accesses to `CPTR_EL2` and EL2 and EL1 accesses
  to `CPACR_EL1` and resets UNKNOWN. The DDI is the architecture and the TRM the A72's
  implementation of it; where they differ the **wider** reading is taken for safety and the two
  reads are contained (§4 B3). Neither is overruled: the sitting's capture is the arbiter.
- **B-iii.** No claim rests on a count. **B-iv.** R33's recorded outliers (R0123's
  "the firmware's own stub already parks cores 1-3", re-graded a hypothesis) are not
  followed.

---

## 13. Limits — what could not be verified

- **DDI 0487 was consulted only for the points of §9 and only in the PDF ranges named in §12**
  (revision 1 consulted none). Outside them, the architectural rules for EL2's access to EL1
  registers other than `CPACR_EL1` and `CSSELR_EL1`, for the trap/UNDEFINED behaviour of an
  unimplemented or gated system register beyond the encodings named, and the SoC's behaviour on
  a Device load to a window that does not answer (R-PROBE-ABORT) are **[inferred]** or unverified.
  The TRM's own tables are cited where they speak. The DDI's title page prints a document quality
  of "EAC", of which this record knows no more.
- The stub's effects, and the open-source stub being the one in RAM, are **[hypothesis]**
  until the sitting.
- The predicted values (§2) are predictions with named bases; none was observed.
- Nothing was run on the board. The stub builds of §6 and the stand-in probe compiled for the
  spec's R9 experiment are the only artefacts produced, in the session's scratchpad, outside the
  repository; no `src/` file exists yet for any of this. The stand-in is **not** the Gate 3 file.
- **`sweep.py` (the page-sweep tool of §12) lives in a scratchpad, not in the tree**: the page-return
  tables of §12 cannot be reproduced from the repository. This is the same as R0533's. The DDI
  page extraction of revision 2 is a short script (pdfminer, `PDFPage.create_pages` once, one
  page at a time) that is not committed either; the committed excerpts carry their PDF page
  numbers so that a reader can re-cut them.
- The A72 `MPIDR_EL1` reset (`0x80000003h`, note h) was not resolved: its footnote is not in
  the excerpt; V3's prediction for core 0 is inferred from Table 4-17.
- The count of the quotations (133) and of the stub fragments (35) is what the two scripts print
  on 2026-10-08; they are the proof, not this sentence.
