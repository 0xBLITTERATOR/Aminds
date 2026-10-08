# R0534 — Substrate Probe, Gate 0: research record

**Model in force for this step: Sonnet** (`claude-sonnet-5-5`), the Gate Model
Policy default (`docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`, rules 10, 11, 13); the
classification this record makes (§8) confirms it. Settings were not re-read for a
model pin: the orchestrator named the model. No fallback was observed.

**Date:** 2026-10-08. **Scope:** Gate 0 (research) and, in `specs/substrate_probe.md`,
Gate 1 (specification) of R0534. Documents only: no `src/`, `include/`, `tests/`,
`tools/`, ADR, Manifest or Roadmap edit; `reference/` untouched; nothing committed;
nothing run on the board. R0533's record and its excerpts are the starting
evidence (`releases/R0533_SMP_Substrate_Gate0/`, cited as **R33 §n**).

**Grades, as in R33:** **[read]** the cited source, repository line or recorded
capture carries the claim (verbatim where quoted); **[inferred]** derived from [read]
facts by a stated step; **[hypothesis]** rests on the firmware stub (ADR-0073 S3,
hypothesis-grade, quoted never copied), on the Raspberry Pi `config.txt` documentation
(ADR-0073 A1, hypothesis-grade) or on nothing yet observed. Every quotation is checked
by `docs/sources/verify_quotes.sh` (Arm, Broadcom and repository text: **99 checks,
ALL QUOTATIONS PRESENT**) or `docs/sources/verify_stub_fragments.sh` (the stub, against
a copy fetched at R33's pin: STUB PIN AND FRAGMENTS VERIFIED). New excerpts are cut from
R33's extractions of the same pinned PDFs; R33's own excerpts are read in place.

---

## 1. What the probe is for

R0533 left these unread (R33 §8, "Limits"; the register of `R0533_SMP_Substrate_Gate0.md`):

| R33 row / question | what would settle it | settled by (this record) |
|---|---|---|
| **R-SMP-STUB** — the stub's behaviour (spin table, EL, SMPEN, `ACTLR_EL3`, GIC Group 1) is hypothesis-grade | an observation of core 0's state after the firmware, and of the memory the stub occupies | §2 values V4–V9, V12–V15, and the dump (§6): the stub's *effects* are readable on core 0; the *release of a released core* is R0535's |
| **R-SMP-GICREV** — the silicon's GIC-400 revision | `GICD_IIDR`, `GICC_IIDR` | V19, V22 |
| **R-SMP-L2** — the cluster L2's size | `CCSIDR_EL1` for the L2 | V10 |
| **R-SMP-PREFETCH** (Q7) — the stub's `CPUECTLR_EL1` write clears the prefetch distances | `CPUECTLR_EL1` | V13 |
| **R-SMP-LOADADDR** — S7 says 64-bit images load at `0x200000`; the board loads at `0x80000` | the firmware's own entry word | V16 (`kernel_entry32`, §6) |
| the "stub in effect" (R33 §1) | the stub's bytes in RAM against the pinned source | §6 |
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
gating exists that could trap an EL2 read; **Class B** = an implementation-defined
register or a device window whose reachability depends on something EL3 or the SoC did
(§4).

| id | value | instruction / access | source and section | EL2 access | class | expected (basis) |
|---|---|---|---|---|---|---|
| V1 | exception level | `mrs CurrentEL` | architectural; **board-proven**: `boot.S:43` reads it at entry | n/a | A | 2 [read: `01-boot1_c0-rpo.log:6` "firmware entry EL=2"] |
| V2 | `MIDR_EL1` | `mrs` | S1 §4.3.1, Table 4-16 | read-only ID | A | `0x410FD083` [read: R33 §1, the log's `[PMU] midr=0x410FD083`; S1 Table 4-1 reset] |
| V3 | `MPIDR_EL1` | `mrs` | S1 §4.3.2, Table 4-17 ("Indicates the core number in the Cortex-A72 processor.") | read-only ID | A | `0x80000000` — bit 31 RES1, [1:0] = core 0 [inferred from Table 4-17; Table 4-1 lists `0x80000003h` with a footnote `h` that is not in the excerpt] |
| V3b | `CNTFRQ_EL0` | `mrs` | architectural; board-proven at EL1 (`main.c:917`) | n/a | A | 54,000,000 [read: log `cntfrq=54000000`] |
| V4 | `SCTLR_EL2` | `mrs` | S1 Table 4-3 (reset `0x30C50838`, §4.2.3) | EL2's own register | A | `0x30C50830` if the stub's `SCTLR_EL2` write ran; `0x30C50838` if nothing wrote it [hypothesis: S3 `ldr x0, =0x30c50830` / `msr SCTLR_EL2`] — **a fingerprint**: the two differ in bit 3 only |
| V5 | `HCR_EL2` | `mrs` (before `boot.S:52`'s `orr`) | S1 §4.3.34; the board already reads it (`boot.S:52`) | EL2's own register | A | `0x0` (reset; the stub never writes it) — bits that matter: [31] RW, [27] TGE, [14] TWE, [13] TWI, [5] AMO, [4] IMO, [3] FMO |
| V6 | `CPTR_EL2` | `mrs` | S1 §4.3.35 ("EL2 … RW") | EL2's own | A | `0x000033FF` [read: reset, S1 Table 4-13]; TFP (bit 10) = 0 |
| V7 | `ACTLR_EL2` | `mrs` | S1 §4.3.33 ("EL2 … RW") | EL2's own | A | `0x0` [read: reset] — bit 1 = CPUECTLR access control |
| V8 | `CPACR_EL1` | `mrs` | S1 §4.3.32 ("EL2 … RW"); `CPTR_EL3.TCPAC` resets "not trapped" and is "from EL1" (§4.3.40) | RW at EL2 | A | `0x0` (FPEN reset `0b00`) |
| V9 | `CLIDR_EL1` | `mrs` | S1 §4.3.23, Table 4-38 | RO at EL2 | A | `0x0A200023` [inferred from Table 4-38: Ctype1 `0b011`, Ctype2 `0b100`, LoC `0b010`, LoUIS `0b001`, LoUU `0b001`; the TRM's prose for LoC/LoUIS looks transposed ("L3 cache", "L2 cache"), the numbers are what is predicted] |
| V10 | `CCSIDR_EL1` for L1D, L1I, L2 | `msr CSSELR_EL1` ∈ {0, 1, 2}; `isb`; `mrs CCSIDR_EL1`; the prior `CSSELR_EL1` restored | S1 §4.3.22 (Table 4-37), §4.3.25 (CSSELR: Level `0b001` = "Level 2.", InD `0` = "Data or unified cache.") | CCSIDR RO, CSSELR RW at EL2 | A | one of Table 4-37's encodings: L1D `0x701FE00A` (32 KB), L1I `0x201FE012` (48 KB), L2 one of `0x703FE07A`…`0x71FFE07A` (512 KB … 4096 KB). Size = (NumSets+1) × (Associativity+1) × 64 [read: "Indicates the (number of sets in cache)" − 1, line size "Returns 0b010 … 64"] |
| V11 | `CBAR_EL1` | `mrs s3_1_c15_c3_0` | S1 §4.3.70 ("Holds the physical base address of the memory-mapped GIC CPU interface registers."); §8.2.4 | RO at EL2 | A | informational: PERIPHBASE is "an input … determines the reset value", the integrator's; `0x4C0040000` would equal S4 §6.5.1's GIC base; any value is recorded |
| V12 | spin-table words | 64-bit loads at `0xD8`, `0xE0`, `0xE8`, `0xF0` | S3 (hypothesis) | a memory read, MMU off (§5.4) | A | all zero (cores 1–3 still spinning; core 0's word unused) [hypothesis: S3 `.org 0xd8…0xf0`, `cbz x4, secondary_spin`] |
| V12b | the stub's low 512 bytes | 128 × 32-bit loads, `0x000`–`0x1FF` | S3 (hypothesis) vs the board | idem | A | equals a build of the pinned stub except the words the firmware patches (`0xF0`–`0xFC`) — §6 |
| V13 | `CPUECTLR_EL1` | `mrs s3_1_c15_c2_1` | S1 §4.3.67 (encoding "MRS <Xt>, S3_1_c15_c2_1"), Table 4-79 | **see §4** | **B** | `0x0000000000000040` if the stub's `msr CPUECTLR_EL1` is the last writer (SMPEN set, prefetch distances `0b00`); reset is `0x0000001B00000000` [read: S1 Table 4-15] |
| V14 | `CPUACTLR_EL1` | `mrs s3_1_c15_c2_0` | S1 §4.3.66, bit [7] ("Executes WFE instruction as a NOP instruction") | **see §4** | **B** | `0x0` (reset; the stub writes none) |
| V15 | `L2CTLR_EL1` | `mrs s3_1_c11_c0_2` | S1 §4.3.58 | **see §4** | **B** | reset-derived `[25:24]` = `0b11` (four processors); `[2:0]` = `0b010` and `[5]` = 1 if the stub's `orr 0x22` ran (3-cycle data RAM latency, 1-cycle setup) [hypothesis: S3 "Set L2 read/write cache latency to 3"] |
| V16 | `kernel_entry32`, `dtb_ptr32` | the dump's words at `0xFC`, `0xF8` | S3 | memory | A | `0x00080000` and a non-zero address [hypothesis: S3 `ldr w4, kernel_entry32`] |
| V17 | `GICD_CTLR` | 32-bit load at `0xFF841000` | S2a Table 3-1 ("0x1000-0x1FFF Distributor"); S4 §6.5.1; S2b §4.3.1 | MMIO | **B** | non-secure view: bit 0 = 1 if the secondaries' Secure write of 3 landed [hypothesis: S3 `setup_gic`] |
| V18 | `GICD_TYPER` | `0xFF841004` | S2b §4.3.2 ("No usage constraints."), Table 4-6 | MMIO | B | `0x00000466` — ITLinesNumber 6 (S4: NUM_SPIS = 192 → 32 × 7 IDs), CPUNumber 3 (NUM_CPUS = 4), SecurityExtn 1, LSPI unknown [inferred] |
| V19 | `GICD_IIDR` | `0xFF841008` | S2b §4.3.3 ("No usage constraints."); S2a §1.6 | MMIO | B | `0x0200143B` (r0p1) [read: S2a Table 3-2, §1.6] |
| V20 | `GICC_CTLR` | `0xFF842000` | S2a Table 3-1 ("0x2000-0x3FFF CPU interfaces"); S2b §4.4.1 | MMIO | B | non-secure copy "can control only Group 1 interrupts" — recorded |
| V21 | `GICC_PMR` | `0xFF842004` | S2b §4.4.2 | MMIO | B | recorded (the non-secure view of the stub's `0xff`) |
| V22 | `GICC_IIDR` | `0xFF8420FC` | S2b §4.4.13 ("No usage constraints."), Table 4-48 ("0x2 for GICv2."); S2a Table 3-6 | MMIO | B | `0x0202143B` [read: S2a] |

Notes. **(a)** Hex is printed uppercase, as `put_hex32` does (`main.c:281-289`). **(b)**
`CSSELR_EL1` is the only register the probe *writes*: it is a selector (a read of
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

**Class A — not trappable [read].** Every Class A read is an ID register readable at every
EL (V2, V3: no gating in S1 Table 4-16/4-17), EL2's own register ("RW" in the EL2 column
of S1's accessibility table: `ACTLR_EL2` §4.3.33, `CPTR_EL2` §4.3.35; `SCTLR_EL2` and
`HCR_EL2` are EL2 registers the board already reads: `boot.S:52`), or an EL1 register EL2
may access: `CPACR_EL1` ("EL2 … RW", §4.3.32; the only trap bit that could name it,
`CPTR_EL3.TCPAC`, is "from EL1" and resets "not trapped", §4.3.40), `CLIDR_EL1`, `CCSIDR_EL1`
("RO … EL2", §4.3.22), `CSSELR_EL1` ("RW … EL2", §4.3.25), `CBAR_EL1` ("RO … EL2", §4.3.70).
`CurrentEL` and `CNTFRQ_EL0`/`CNTPCT_EL0` are architectural and board-proven at EL1
(`boot.S:43`, `main.c:917`); at EL2 they are not subject to `CNTHCTL_EL2` (that register
gates EL1/EL0, `boot.S:56-62`) [inferred; DDI 0487, H1, is the authority and is not in
hand]. Reads from memory (V12, V12b, V16) are loads from DRAM at addresses below the
image (`0x80000`), mapped by nothing at all (MMU off).

**Class B — not provable safe from the admitted sources.**

*B1. `CPUECTLR_EL1`, `CPUACTLR_EL1`, `L2CTLR_EL1`.* S1 gives three statements that do not
agree on whether a **read** is gated:
- the accessibility table: `CPUECTLR_EL1` EL1(NS) "RWax", EL2 "RWay"; the notes say "ax
  Write access if ACTLR_EL3.CPUECTLR is 1 and ACTLR_EL2.CPUECTLR is 1, or …" and "ay Write
  access if ACTLR_EL3.CPUECTLR is 1." (§4.3.67) — **write** is what is conditioned; the same
  pattern for `L2CTLR_EL1` ("RWaj", "RWak", §4.3.58);
- `ACTLR_EL3` bit [1]: "The register is not accessible from a lower Exception level. This
  is the reset value." (§4.3.39) — **accessible**, without "write";
- `ACTLR_EL2` bit [1]: "The register is not accessible from Non-secure EL1." (§4.3.33).

R33 (B-ii.2) already recorded this as unresolved for EL1; **at EL2 it is unresolved too**:
the table's wording favours "reads always allowed", the bit's wording favours "reads
trap to EL3 when `ACTLR_EL3` bit is 0" (a trap taken at EL3, where nothing in this project
runs and `VBAR_EL3` resets "UNK", S1 Table 4-12). DDI 0487 (H1) would say; it is not in
hand. **If the stub hypothesis holds, the question is moot**: the stub writes `ACTLR_EL3`
with bits 0, 1, 4, 5, 6 (`ACTLR_VAL`, `msr ACTLR_EL3, x0`) before it drops to EL2 [hypothesis:
S3] — exactly the three gates the three reads need (bit 1, bit 0, bit 4). The probe's
other readings (V4: `SCTLR_EL2`; V12b: the dump) test the hypothesis *before* the first
Class B read, but cannot prove it. **Disposition: contained, not justified safe** — the
three reads come after everything Class A, each preceded by a marker line that is flushed
to the wire, and each can be removed from the build by a skip token (§7, spec §2.3).

*B2. The GIC-400 window (`0xFF841000`, `0xFF842000`).* Reads of non-banked ID and control
registers have no side effect [read: S2b/S2a descriptions; "No usage constraints" for
`GICD_TYPER`, `GICD_IIDR`, `GICC_IIDR`]. The risks are (i) the window not answering
(a GIC disabled by `enable_gic=0`, or an unmapped interconnect path), which on this SoC
is an external abort taken synchronously to EL2, or a stalled bus; (ii) a *wrong register*:
**`GICC_IAR` (0x0C) and `GICC_AIAR`/`GICC_HPPIR` must never be read** — "This read of the
GICC_IAR always acknowledges the highest priority pending interrupt for the processor
performing the read" (S2b §3.4.3): an acknowledge is a state change. The probe reads
exactly six GIC words (V17–V22, offsets `0x000`, `0x004`, `0x008` of the distributor and
`0x000`, `0x004`, `0x0FC` of the CPU interface), as 32-bit loads, and a structural check
(spec §6.2) fails on any other offset. Evidence the window is live: the default is
`enable_gic=1` on the Pi 4B [hypothesis: S7, ADR-0073 A1] and "The BCM2711 contains an ARM
GIC-400 interrupt controller, which is enabled by default" [read: S4 §6.3]; both say
"default", neither says "on this card". **Disposition: contained** like B1 (marker, flush,
skip token).

**What a hang would mean.** A hang after the marker `reading CPUECTLR_EL1` is a finding of
the first rank — `ACTLR_EL3.CPUECTLR` is 0 or reads are gated, so the stub hypothesis is
wrong for this card — and is **R-PROBE-TRAP**. It costs one sitting and nothing else (no
state was written; a power cycle restores everything).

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

**Why 512 bytes [derived].** Building the pinned `armstub8.S` with the pinned Makefile's own
recipe (`stub_build_recipe.sh`, toolchain `arm-gnu-toolchain 15.2.rel1`) gives:

| build | size | sha256 of the built binary |
|---|---|---|
| `armstub8.bin` (no GIC) | 256 bytes | `4c5d4f2bc966357742e1c5327155f6b3b127ea94dcfa838618ac1bbd73fbb659` |
| `armstub8-gic.bin` (`-DGIC=1 -DBCM2711=1`) | **512 bytes** | `9e7faeba7f3f0499caf476b68e669be02f1dc6b671ad53dc091f4ec4cf60aae0` |
| `armstub8-gic-highperi.bin` | 512 bytes | `a3e8c855d45c8cf1f79e8c1229a9263dbeb4aa67393f495d23db6d4784debe70` |

These are facts about *builds*, recorded; the bytes are **not** stored (ADR-0073 S3: "quoted,
never copied") and the comparison is done by a tool that reads a reader-fetched copy
(`verify_stub_pin.sh`'s pattern). The three builds differ in the constants the probe sees:
the GIC variants carry `setup_gic` at `0x100` and its literal (`0xff841000` low,
`0x4c0041000` high) at `0x148`; the plain build ends at `0x100`; the low-peripheral
variant's `LOCAL_CONTROL` literal is `0xff800000`. So the dump discriminates **three
candidates and "none of them"**. Toolchain differences cannot move an assembler-only file's
encodings (no compiler pass is involved; the literal pool is the assembler's), so equality
is expected to be exact on every word the firmware does not patch. The firmware patches at
least `0xF0`–`0xFC` (the stub's own comment: it "clears the next 8 bytes", and `dtb_ptr32`/
`kernel_entry32` are filled for the primary core) — the comparison excludes `0xF0`–`0xFF`
and reports them instead (V16: `kernel_entry32` expected `0x00080000`, the load address the
board in fact uses, `link.ld` `. = 0x80000`; this is the **observation R-SMP-LOADADDR
asked for**, independent of S7).

**Boundary — a non-matching dump (ADR-0073 S5).** If the bytes match none of the three
builds, they belong to a stub that is not the open source, i.e. **the closed firmware's
own code**. ADR-0073 S5: "the firmware's closed binaries, QEMU, and any Arm document other
than those named, **each needs asking**". The probe's output would be data from the
board; *reading it as instructions* would be analysing a closed firmware component. The
specification therefore stops at "does not match" and records **R-PROBE-DISASM**: Francesco's
ruling is required before anyone decodes those bytes. (Hash-and-compare against the open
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
set) after `engine-profile=yes`'s position, **above** the freeze at `CMakeLists.txt:260`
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

---

## 8. Classification (Gate Model Policy) and the ADR question

**New architecture or new CPU state? No — Sonnet confirmed, with one disclosed first.**
Rule 13 escalates "ONLY when Gate 0's own dependency analysis concludes the release
introduces genuinely new architecture or new CPU state". R0534 writes no CPU state that
the machine or any later release depends on (one selector, restored, §2 note b), releases
no core, adds no vector, no stack for any core but core 0's existing one, changes no table,
and in the shipped images changes nothing. The one first is **C executing at EL2** (never
done in this project), in a diagnostic build. It is not a boot path the project keeps: the
real EL2 path for every core is R0535's, under its own ADR and blind Gate 2 (Opus), and the
fragment here is deleted or stays OFF-by-default then. Rule 13's third bullet leaves
"Gates 0, 1, and 5 … on Sonnet even in an escalated release"; the open question is Gates 2–3
only, and the answer is no. R33 §4.3 said Sonnet; **confirmed**. The sitting's risk (§4) is
a lost sitting, not a model question. Rule 14: no escalation is inferred; if Gate 3 or 4
finds a subtle machine-behaviour question (a DDI 0487 matter) the rule-13 second bullet
applies and the reason is recorded then.

**Does it need an ADR? No.** Reasons, each from precedent:
1. *Location.* ADR-0008's Decision: all Raspberry Pi 4 platform-specific code lives under
   `src/hal/rpi4/` ("Every future piece of Raspberry Pi 4 platform-specific code (display,
   …" in its Consequences). A new file and a conditional `boot.S` fragment there are inside
   the boundary it set; the file includes no `aminds/` header, so no boundary is crossed.
2. *Console.* ADR-0057 D6.0 is engaged by what **shipped** images print; an OFF option
   prints nothing in them (§7).
3. *`boot.S`.* The one precedent for editing the common path, ADR-0057 D2.5 (the
   `MDCR_EL2` clear, "amending ADR-0008"), shipped **in every image**. This edit ships in
   none.
4. *Diagnostic probes.* R0510-B's Gate 0 probe and the engine profile needed none.
5. *Architectural Authority (Manifest §6.3).* Nothing in "core architecture, repository
   structure, development philosophy, and HAL boundaries" is modified. Two points are put
   to Francesco as **Q2** rather than assumed, because §6.3 is his: that C at EL2 under an
   OFF option is not a change of the boot architecture, and that R33's anticipated "small
   amendment to ADR-0008 — or none, if Gate 0 of the release finds ADR-0008 covers it" is
   *none*.

---

## 9. H2 and H1 - answered by Francesco, recorded in R0533

H2 is **answered and is not a step of the sitting**: "Hand-offs answered (2026-10-08)" in
`releases/R0533_SMP_Substrate_Gate0/R0533_SMP_Substrate_Gate0.md` records that the boot
partition holds **no `armstub*.bin`** and that `start4.elf` is dated **2026-06-18**. With a
`config.txt` that has no `armstub=` line (the repository's, 49 lines, none of `armstub=`,
`enable_gic=`, `kernel_address=`, `arm_peri_high=`), **the firmware's built-in stub is in
effect [read]**; that it is `armstub8.S` at the pinned commit stays **[hypothesis]**, and is
what the dump (section 6) tests. The dump is therefore compared with the open-source builds
only (no card file to compare). The firmware vintage is 2026-06-18 (the date of
`start4.elf`); the probe does not read the firmware revision (section 2 note e).

H1 is **done** (DDI 0487 Issue M.d by its file name, outside the repository, sha256
`80d589a4...5d3`, never committed; R0535's Gate 0 confirms the issue on the title page).
**This record did not consult it**: no PDF tool is installed and a 129 MB extraction was not
attempted; the points of section 4 and section 13 that DDI 0487 would settle (is a read of an
implementation-defined register gated; EL2 access to EL1 registers; external abort on a
Device load) stay **unverified**, and contained by design. R0535's Gate 0 is the natural
reader.

---

## 10. Questions for Francesco

**Q1 — the "board benchmark" sentence and an OFF-by-default release.** The milestone's
standing constraint says every step passes the host verification and "a board benchmark
before it ships". R0534's shipped images are byte-identical to HEAD's; the probe image is
not a benchmark. *Recommendation: accept byte-identity (shown by hash) plus the probe sitting
as the release's board evidence, and no new benchmark sitting.* If no, one benchmark of a
Kickstart image against the last recorded one is added to the sitting.

**Q2 — Architectural Authority (§6.3).** The probe adds a `boot.S` fragment under an OFF
option that runs C at EL2 on core 0, and a new HAL file. *Recommendation: proceed without an
ADR* (§8 reasons 1–5) *and let R0535's ADR own the real EL2 path.* If you read §6.3 as
requiring your approval for any new boot-path code, even diagnostic, this is it.

**Q3 — a dump that matches no open build (ADR-0073 S5).** Only if it happens: may the
session decode the bytes the probe prints (they are the firmware's, closed) to learn what
that stub does? *Recommendation: decide only if the case arises;* the specification stops at
"does not match".

---

## 11. Register — rows touched and opened

| row | change |
|---|---|
| **R-SMP-STUB** | stays open for *a released core* (R0535). Core 0's state — the stub's effects (V4, V13, V15), its bytes (§6), its spin words (V12) — is settled by the sitting |
| **R-SMP-GICREV** | settled by V19/V22 at the sitting |
| **R-SMP-L2** | settled by V10 (from `CCSIDR_EL1`, not `L2CTLR_EL1`) |
| **R-SMP-PREFETCH** | settled by V13 |
| **R-SMP-LOADADDR** | evidence by V16 (`kernel_entry32`) |
| **R-PROBE-TRAP** (new) | a hang at a Class B marker; owner: R0535's Gate 0; trigger: that outcome |
| **R-PROBE-DISASM** (new) | a dump matching no open build; owner: Francesco (Q3); trigger: that outcome |
| **R-PROBE-FWREV** (new) | the firmware revision is not read by the probe (§2 note e); owner: R0535's Gate 0 if the release needs it; trigger: a need |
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

**A-iii:** no completeness claim beyond the sweeps shown. **A-iv:** the same text-layer
survey as R33 §7 (no content-bearing page exists only as an image); the figures cited here
(none new) are quoted only as labels. **A-iv-bis/ter/quinquies:** the matcher (`pages()`
membership) and the printer (`sed -n` over the located lines) are separate operations;
flattened matching is `verify_quotes.sh`'s. One hazard met and repaired: a "narrow
no-break space" (U+2009) between "64" and "bytes" in S1's CCSIDR text made a quotation
fail until the quotation stopped before it — the script's check is the proof. **A-v:** every
"not stated" above names what is stated next to it (B1: the table says "Write access", the
bit says "not accessible"; `ICPIDR2`; `enable_gic`).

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
  record predicts the numeric value, not the prose.
- **B-iii.** No claim rests on a count. **B-iv.** R33's recorded outliers (R0123's
  "the firmware's own stub already parks cores 1-3", re-graded a hypothesis) are not
  followed.

---

## 13. Limits — what could not be verified

- **DDI 0487 is in hand (H1, Issue M.d) but was not consulted here** (§9). The architectural rules for EL2's access to EL1
  registers (`CSSELR_EL1`, `CPACR_EL1`, `CLIDR_EL1`), to `CurrentEL`/`CNTFRQ_EL0`/`CNTPCT_EL0`
  at EL2, for the trap/UNDEFINED behaviour of an unimplemented or gated system register,
  and for what an external abort on a Device load does with `PSTATE.A` masked are
  **[inferred]**, not [read]. The TRM's own tables are cited where they speak.
- The stub's effects, and the open-source stub being the one in RAM, are **[hypothesis]**
  until the sitting.
- The predicted values (§2) are predictions with named bases; none was observed.
- Nothing was built or run: the stub builds of §6 are the only artefacts produced, in the
  session's scratchpad, outside the repository; no `src/` file exists yet for any of this.
- The A72 `MPIDR_EL1` reset (`0x80000003h`, note h) was not resolved: its footnote is not in
  the excerpt; V3's prediction for core 0 is inferred from Table 4-17.
