# R0534 — Substrate Probe: specification (Gate 1), revision 2

**Model in force for this step: Sonnet** (Gate Model Policy rule 13: Gate 1 stays on
Sonnet in every case). Status: **revision 2, draft for Gate 3**, written 2026-10-08 from
`docs/gate0_research.md` (cited **G0 §n**) and R0533's record (**R33 §n**), after the
blind Gate 2 attempt 1 (`docs/gate2_blind_review_1.md`: PASS WITH CONDITIONS; BL-1, BL-2,
BL-3; C1–C9; minor notes). Every register, address and instruction here is traceable to
a row of G0 §2; every citation is checked by `docs/sources/verify_quotes.sh`. This
document changes nothing by existing: no `src/` file is edited at Gates 0–1.

## Revision 2 — what changed, per finding

| finding | what changed | where |
|---|---|---|
| **BL-1** stub bytes in a committed log; scope | The probe no longer prints the low 512 bytes. It prints **raw** only the words `0xD8`–`0xFF` (the spin table and the firmware's two patched words: the range R0533 asked Francesco for) and a **digest** (FNV-1a 64, algorithm and test vectors specified) of each of 15 windows of the rest. The comparison tool computes the same digests over three locally built open-stub variants (built from a reader-fetched pinned copy, never committed). The committed log holds no stub or firmware byte beyond the approved words. New invariant I7, rule R10, tests T6/T11/T12, mutants M20/M21, a capture-grammar check at Gate 4 (A9). Raw 0x000–0x1FF is Q4, Francesco's, and not built. | §1 I7, §2.3 (order, constants, digest), §3.1, §3.2, §3.4, §5 V12/V12b/V16, §6.2 R10, §6.3, §6.6, §7, §8 |
| **BL-2** R9 under LTO; R3b; the `boot.S` fragment; I2 | The probe translation unit is compiled with **`-fno-lto`** (chosen, not R9 restated: see §2.4 for why, and §6.2 R9 for the scratch build that shows R9 passes on a correct build and fails under LTO). R9 now reads the probe's **object file** (all functions of the TU) and has a vacuity guard (R9a). R3b's false claim is dropped; a rule against plain-pointer stores (R3c) and a mutant (M3b) are added. The fragment is checked by content (R6b) with mutants M13–M17. I2 is restated truthfully. | §1 I2, §2.4, §6.2 R3b/R3c/R6b/R8b/R9, §6.6 |
| **BL-3** Q2 | Q2 reposed with the reviewer's four points and a recommendation; the lifecycle of the fragment is a register row. No code before Francesco's answer. | release document, G0 §8 and §10, §2.2 |
| **C1** correction to R0533's frozen record | Listed in the release document's corrections. | release document |
| **C2** DDI 0487 | Read (pdfminer, `python3 -I`, outside the tree) for the points the reviewer listed; short excerpts with section and page under `docs/sources/`, in `verify_quotes.sh`. **Result: the architecture says CPTR_EL3.TCPAC traps EL2 accesses to CPTR_EL2 and EL2 *and* EL1 accesses to CPACR_EL1** (the TRM says "from EL1"): V6 and V8 are no longer Class A; they are the new Class B3 with markers and skip tokens. CPUACTLR's accessibility table excerpted. Points still unreadable are register rows owned by R0535's Gate 0. | §2.3, §4, §5 V6/V8, G0 §4, §9, §13 |
| **C3** register | Fragment lifecycle row; R-PROBE-FWREV trigger made concrete; two new rows (R-PROBE-TCPAC, R-PROBE-ABORT). | G0 §11 |
| **C4** containment | Order: GIC (B2), then TCPAC (B3), then the implementation-defined block (B1). `CBAR_EL1` moved out of the `cache` line into B1 with its own marker; the `cache` line prints before it. Step markers for Class A groups. "Flushed to the wire" reworded. A hang is "a lost sitting, power-cycle", not "nothing else". | §2.3, §3.1, §4, G0 §4 |
| **C5** Q1 | A1 requires the Kickstart-bench identity (ROM present); other configurations are covered by R6/R7, not by hash; Gate 4 states which sitting benchmarked HEAD's source. | §6.1, §8 A1, release document Q1 |
| **C6** windows | Digest windows are defined per build (the 256-byte `armstub8` build defines only `0x000`–`0x0FF`); "expected" is the strongest grade; a NO MATCH may be firmware-source drift, not only a different stub. | §3.4, §5 V12b |
| **C7** pass rule | V16 gets a row for any other value; V10's "the machine fits" dropped; V5's "no design change" replaced by what `boot.S` actually keeps; a stub-hypothesis combination table (supported, refuted, mixed). | §5, §5.1 |
| **C8** tests | A read-order mutant (M18) and a whole-sequence T2; T1 declared formatting-and-identity only, with distinct synthetic register values; R2b ties each register to its `mrs` name (M19); the accessors are checked by R2, R2b and R9, as the unit test cannot run them. | §6.2, §6.3, §6.6 |
| **C9** bookkeeping | "No new ADR" recorded in the milestone state at the freeze (Gate 5 step). | §8 A8 |
| minor notes | "nothing committed" corrected in the release document; the CMake line references re-read (`:257-260`, `:261`); `sweep.py` lives in a scratchpad (G0 §13); R9's garbled parenthesis rewritten; the `CPUECTLR_EL1` prefetch field is a state reading, not Q7's measurement (§5 V13). | release document, G0 §13, §6.2, §5 |

---

## 1. What is being built, and the invariants it must keep

A **read-only probe**, compiled into the board image only when `AMINDS_SUBSTRATE_PROBE` is
ON (default OFF), that runs on **core 0 at EL2 before `boot.S` writes anything**, prints
the values of G0 §2 on the UART, and then lets the boot continue exactly as it does
today. It exists to convert R33's hypotheses about the firmware's state into
observations before R0535 writes any.

**Invariants** (each is checked, §6):

- **I1 — nothing shipped changes.** With the option OFF, every configuration's
  `kernel8.img` and `.elf` are byte-identical to HEAD's (`cc2dae65`'s tree) **for the
  configurations the hashes cover** (§6.1); for the others, `boot.S` and the generated build
  files are checked (R6, R7). No `boot.S` instruction, no symbol, no banner byte is added to
  a shipped image. (G0 §7.)
- **I2 — it reads system state and writes none, except what is named.** *(Revision 2: the
  rev-1 text, "read-only … no store to memory other than its own stack", was false as
  written: the probe calls `uart0_init()` and clears `.bss`.)* What is true, and what is
  checked:
  - the probe's **system-register** accesses are `mrs`, `isb`, and exactly one `msr`:
    `CSSELR_EL1` (a cache selector, written four times: `0`, `1`, `2`, then the value found,
    restored; G0 §2 note b). It writes no other system register and issues no `sev`/`wfe`/
    `wfi`, no cache or TLB maintenance, no `hvc`/`smc`; it cannot release a core (G0 §5.4);
  - the stores in the **probe's own translation unit** are its stack frame's, nothing else
    (R9c): every MMIO and ring store happens inside `uart0.c`, a different unit;
  - through `uart0_init()` and the `uart0_*` calls it writes **PL011 UART0 registers, the
    GPIO14/15 function-select and pull registers** (`uart0.c:128-137`) **and the driver's
    `.bss` ring variables**: state `kernel_main` re-establishes by calling `uart0_init()` again
    (`main.c:2767`) after the `.bss` clear at `at_el1`;
  - the `boot.S` fragment (§2.2) writes `SP` and **clears `.bss`** — both done again at `at_el1`.
- **I3 — no machine header.** The probe's files include only `<stdint.h>`, `<stddef.h>`,
  `"uart0.h"` and their own header; no `aminds/` header (R33 §3's rule for substrate code).
- **I4 — a failure names itself.** Before each Class B read (G0 §4) and before each Class A
  group the probe prints a marker and calls `uart0_tx_flush()`. That empties the transmit ring
  into the PL011 FIFO (≤ 32 bytes, which drains in hardware, ≤ 2.8 ms); it does not wait for
  the wire. If the next read hangs, the capture ends at that marker. *(Rev 1 said "flushed to
  the wire".)*
- **I5 — `kernel_main` sees today's state.** After the probe returns, `.bss` is cleared
  again by `at_el1`, the UART is re-initialised after its FIFO has drained, and the boot
  proceeds through `[BOOT] 1-2 … 8` and the R0374 verdict unchanged.
- **I6 — core 0 only, once.** The call is on the primary core's path (after
  `cbz x0, primary_core`); secondaries are not touched and not released.
- **I7 — no stub or firmware byte beyond the approved words.** *(New: BL-1.)* The probe prints
  raw only the words at `0xD8`–`0xFF` — the range R0533 asked Francesco for ("the words at
  `0xd8`–`0xff`", R33 `docs/gate0_research.md:439`) — and, for every other low-memory byte,
  only a digest (§2.3). No line of the capture carries an eight-word hexadecimal dump. The
  committed log therefore holds neither an assembled copy of the open stub (ADR-0073
  item 3: "read and cited at a pin, **never copied** into the tree") nor any of the closed firmware's code (ADR-0073 S5: "each needs
  asking").

---

## 2. The code change

### 2.1 Files

| file | change | note |
|---|---|---|
| `src/hal/rpi4/substrate_probe.c` | **new** | the probe; includes §1 I3's headers only |
| `src/hal/rpi4/substrate_probe.h` | **new** | `void substrate_probe(uint64_t entry_el);` and nothing else; `<stdint.h>` only |
| `src/hal/rpi4/boot.S` | edit | one `#ifdef AMINDS_SUBSTRATE_PROBE … #endif` block (§2.2) |
| `src/hal/rpi4/CMakeLists.txt` | edit | option, skip tokens, banner, conditional source **with `-fno-lto`** (§2.4) |
| `tools/check_rpi4_driver_syntax.sh` | edit | two more `-fsyntax-only` passes over `substrate_probe.c` (§6.4) |
| `tests/check_substrate_probe.sh` | **new** | the structural check (§6.2); registered in the root `CMakeLists.txt` next to `check_pmu_confinement.sh` (`:4194`) |
| `CMakeLists.txt` (root) | edit | that registration, one `add_test`/custom-target line, nothing else |
| `releases/R0534_Substrate_Probe/tests/host/` | **new** | the unit test, the identity script, the mutation scripts, the capture-grammar check, the comparison tool (§6, §3.4) |

Not edited: `main.c`, `mmu.c`, `mmu.h`, `uart0.c`, `link.ld`, `config.txt`, anything under
`src/machine/`, `include/aminds/`, `reference/`. `tests/check_pmu_confinement.sh` must still
pass unedited (the probe reads none of the registers its pattern lists, §6.4).

### 2.2 `boot.S`

Insert after `lsr x19, x19, #2` (`boot.S:44`) and before `cmp x19, #2` (`:46`):

```
#ifdef AMINDS_SUBSTRATE_PROBE
    /* R0534: the read-only substrate probe runs here, at the exception
     * level the firmware left, BEFORE the first write at EL2 (HCR_EL2 below)
     * and before the drop that makes EL2 unreachable. C needs a stack and a
     * cleared .bss (no C function may run before it); at_el1 clears again,
     * so kernel_main sees the state it sees today. x19 survives the call. */
    ldr     x0, =_stack_top
    mov     sp, x0
    ldr     x0, =__bss_start
    ldr     x1, =__bss_end
sp_bss_clear_loop:
    cmp     x0, x1
    b.ge    sp_bss_clear_done
    str     xzr, [x0], #8
    b       sp_bss_clear_loop
sp_bss_clear_done:
    mov     x0, x19
    bl      substrate_probe
#endif
```

`str xzr` here is `boot.S`'s own `.bss` clear, not the probe's; the probe's I2 binds
`substrate_probe.c`, and the structural check keeps the two apart (§6.2 R6). With the
macro undefined, the preprocessed `boot.S` is token-identical to HEAD's (R6). With it
defined, the fragment's **content** is checked (R6b), because it is the one place where
a deleted line costs Francesco a sitting and no other check sees it: `mov sp, x0` (the stub
enters at `EL2h`, `SPSR_EL3 = 0x3C9` [hypothesis: S3 `SPSR_EL3_MODE_EL2H 9`], so this loads
`SP_EL2`); the `.bss` clear; `x19` (callee-saved, AAPCS64) never written by the fragment; one
`bl`; and the position (after `:44`, before the first `msr`).

**Lifecycle (C3).** The fragment is a diagnostic path under an OFF option, not a boot path the
project keeps. When R0535's ADR lands (the real EL2 path for every core), its Gate 2 decides
whether the fragment is **deleted** or **stays OFF** (G0 §8); register row R-PROBE-FRAGMENT
(G0 §11) owns that, trigger: R0535's opening. Until then it is not a model for the real path.

### 2.3 `substrate_probe.c`

**Seams (R0483's pattern).** All hardware access goes through six small functions in one
block, `#ifndef SP_HOST_SEAM … #endif`; the host test defines `SP_HOST_SEAM` and supplies
fakes, so the same file is what the test drives.

```c
typedef enum { SP_MIDR, SP_MPIDR, SP_CNTFRQ, SP_CNTPCT, SP_SCTLR_EL2, SP_HCR_EL2,
               SP_CPTR_EL2, SP_ACTLR_EL2, SP_CPACR_EL1, SP_CLIDR, SP_CCSIDR, SP_CBAR,
               SP_CSSELR, SP_CPUECTLR, SP_CPUACTLR, SP_L2CTLR } sp_reg_t;
uint64_t sp_rd_sysreg(sp_reg_t r);      /* one `mrs` per case, by name (G0 §2) */
void     sp_wr_csselr(uint64_t v);      /* `msr csselr_el1` + `isb` - the ONLY write */
uint32_t sp_rd32(uintptr_t addr);       /* `ldr %w0, [%1]` - never a C dereference */
uint64_t sp_rd64(uintptr_t addr);       /* `ldr %0, [%1]` */
```

The `mrs` operand names are `midr_el1`, `mpidr_el1`, `cntfrq_el0`, `cntpct_el0`,
`sctlr_el2`, `hcr_el2`, `cptr_el2`, `actlr_el2`, `cpacr_el1`, `clidr_el1`, `ccsidr_el1`,
and the implementation-defined ones by encoding, as the TRM gives them (G0 §2):
`cbar_el1` = `s3_1_c15_c3_0`, `cpuectlr_el1` = `s3_1_c15_c2_1`, `cpuactlr_el1` =
`s3_1_c15_c2_0`, `l2ctlr_el1` = `s3_1_c11_c0_2`. **Memory is read through `ldr` in inline
assembly, never through a C pointer**: address `0x0` is read (the stub's first word), and
a null-pointer dereference is undefined behaviour the optimiser may rewrite, and a single
32-bit `ldr w` is also what a GIC register access wants (G0 §5.3). `CurrentEL` is not read
in the probe: `boot.S` already has it and passes it as the argument. **The probe builds no
character buffer**: `sp_hex`/`sp_dec` call `uart0_putc` once per character, so the unit's only
stores are its stack frame's (R9c).

**Constants.**

| name | value | source |
|---|---|---|
| `SP_GICD_BASE` | `0xFF841000` | S4 §6.5.1 + S2a Table 3-1 (G0 §5.1) |
| `SP_GICC_BASE` | `0xFF842000` | idem |
| `SP_GICD_CTLR`, `SP_GICD_TYPER`, `SP_GICD_IIDR` | `0x000`, `0x004`, `0x008` | S2b §4.3.1–4.3.3 |
| `SP_GICC_CTLR`, `SP_GICC_PMR`, `SP_GICC_IIDR` | `0x000`, `0x004`, `0x0FC` | S2b §4.4; S2a Table 3-6 |
| `SP_SPIN_WORDS` | `0xD8, 0xE0, 0xE8, 0xF0` (64-bit) | S3 (hypothesis) |
| `SP_FW_WORDS` | `0xF8, 0xFC` (32-bit) | S3 (hypothesis): `dtb_ptr32`, `kernel_entry32` |
| `SP_DIG_WINDOWS` | fifteen `(start, length)` pairs: `0x000`, `0x020`, `0x040`, `0x060`, `0x080`, `0x0A0` (32 each); `0x0C0` (**24**, to `0x0D7`); `0x100`, `0x120`, … `0x1E0` (32 each, eight) | below |
| `SP_WAIT_NUM` / `SP_WAIT_DEN` | 1 / 50 (20 ms) | G0 §3 point 3 |

No `SP_GIC*` macro other than these six offsets may exist (R4).

**The digest (BL-1).** FNV-1a, 64 bits. For the bytes of a window in increasing address order:
`h = 0xCBF29CE484222325`; for each byte `b`: `h = (h XOR b) × 0x100000001B3 (mod 2^64)`. The
bytes are the memory's, little-endian: a 32-bit load `w` at `a` yields the bytes at `a …
a+3` as `w & 0xFF`, `(w >> 8) & 0xFF`, `(w >> 16) & 0xFF`, `w >> 24`. Each window is read as
32-bit words. Published test vectors, which T11 checks: `""` → `CBF29CE484222325`,
`"a"` → `AF63DC4C8601EC8C`, `"foobar"` → `85944171F73967E8`. A digest is **not** a
cryptographic one and no such claim is made: it identifies a window against known candidates
(an accidental equal 64-bit digest has chance 2^-64 per window); it cannot be turned back into
the bytes. The windows are the 32-byte quanta that the old `mem` lines used, except that
`0x0C0` stops at `0x0D7` and `0x0D8`–`0x0FF` are printed raw (`spin`, `fw`). The windows tile
`0x000`–`0x0D7` and `0x100`–`0x1FF`.

**Order of operations** (this order is the specification; Class A first, then the
containment blocks from the least to the most doubtful). Each `step` and each `reading`
marker is followed by `uart0_tx_flush()`.

1. `uart0_init()`.
2. Banner: `"\n=== Aminds IMAGE: "` `AMINDS_IMAGE_NAME` `" ["` `AMINDS_IMAGE_CONFIG` `"] ===\n"`
   (R0460: the capture names its image first; `kernel_main` prints the same line again
   when the boot proper begins, which marks the end of the probe in the capture).
3. `begin` line (§3).
4. **Class A**, each group preceded by a `step` marker: `step id`, then `id`; if `entry_el == 2`:
   `step el2`, then `el2`; `step cache`, then `cache` (with `CSSELR_EL1` saved, written 0, 1,
   2 with `isb` before each `CCSIDR_EL1` read, restored, `isb`).
5. **Memory** (loads from DRAM, MMU off): `step mem`, `spin` (four 64-bit loads), `fw` (two
   32-bit loads), then the fifteen `dig` lines (§ digest).
6. **Class B2** (the GIC window; each unless skipped): marker, `uart0_tx_flush()`, the three
   reads, print — `GICD`, then `GICC`.
7. **Class B3** (EL2/EL1 reads that `CPTR_EL3.TCPAC` can trap to EL3, G0 §4; each unless
   skipped): marker, flush, read, print — `CPTR_EL2` (`entry_el == 2` only), then `CPACR_EL1`.
8. **Class B1** (implementation-defined; each unless skipped): marker, flush, read, print —
   `CBAR_EL1` (any entry EL), then, `entry_el == 2` only, `CPUECTLR_EL1`, `CPUACTLR_EL1`,
   `L2CTLR_EL1`.
9. `done` line; `uart0_tx_flush()`; wait 20 ms on the generic timer (`CNTPCT_EL0`, with
   `CNTFRQ_EL0` as read in step 4, or 54,000,000 if it read 0); return.

*Why this order (C4).* A hang loses everything after its marker. The GIC identity values settle
R-SMP-GICREV and the TCPAC pair is two values R0535 writes anyway, while the implementation-
defined block holds the values (SMPEN, the prefetch field, the stub's L2 write) that are the
likeliest to trap on this card if the stub hypothesis is wrong, so it goes last: a B1 hang no
longer costs the GIC values. `CBAR_EL1` is an `s3_1_c15` encoding like its neighbours and is
not in the `cache` line, so a trap on it loses neither `CLIDR_EL1` nor `CCSIDR_EL1`.

At `entry_el == 1` the `el2` line is replaced by `el2: not read (entry EL=1)`, the `cptr_el2`
read by `cptr_el2: not read (entry EL=1)` and the three CPU registers of B1 by `cpu: not read
(entry EL=1)`; Class A (the rest), memory, B2, `CPACR_EL1` and `CBAR_EL1` run as above. (EL1
entry has never been observed; the branch exists so the probe cannot trap on a path
`boot.S` itself supports, `boot.S:46-47`.)

**Skip tokens.** `AM_SP_SKIP_CPUECTLR`, `AM_SP_SKIP_CPUACTLR`, `AM_SP_SKIP_L2CTLR`,
`AM_SP_SKIP_CBAR`, `AM_SP_SKIP_GICD`, `AM_SP_SKIP_GICC`, `AM_SP_SKIP_CPTR`,
`AM_SP_SKIP_CPACR`. A skipped read is not compiled; in its place the probe prints
`[SUBSTRATE] skipped: <NAME> (build option)`. `-Wunused` must stay clean under every
combination (§6.4 compiles all eight and none).

**Formatting.** Hex uppercase, fixed width: 16 digits for a 64-bit register, 8 for a 32-bit
one, each after `0x`; decimal for `cntfrq` and the `kib` triple. Helpers are local to the
file (`sp_hex(v, digits)`, `sp_dec(v)`); the probe does not use `main.c`'s `static`
`put_hex32`.

### 2.4 `CMakeLists.txt` (`src/hal/rpi4/`)

- `option(AMINDS_SUBSTRATE_PROBE "R0534: print the firmware's state on core 0 at EL2 before the boot proper (read-only; OFF = byte-identical)" OFF)` and
  `set(AMINDS_SUBSTRATE_PROBE_SKIP "" CACHE STRING "…tokens: cpuectlr;cpuactlr;l2ctlr;cbar;gicd;gicc;cptr;cpacr")`,
  placed beside `AMINDS_VSYNC_PROBE` (`:158`).
- ON: `add_compile_definitions(AMINDS_SUBSTRATE_PROBE=1)`; each skip token (validated
  against the eight names, else `FATAL_ERROR`) becomes `AM_SP_SKIP_<TOKEN>=1`.
  `AMINDS_SUBSTRATE_PROBE_SKIP` set while the option is OFF is a `FATAL_ERROR` (a stale
  skip must not silently do nothing). `AMINDS_SUBSTRATE_PROBE=ON` with `AMINDS_BOARD_HASH=ON`
  is a `FATAL_ERROR` (the hash image's capture is parsed by a tool, ADR-0070; probe lines
  would corrupt it).
- ON: `string(APPEND _img_cfg " substrate-probe=on")`, and `" skip=<tokens joined by ,>"`
  when tokens are set — beside `engine-profile=yes` (`:220`), **above** the freeze: the
  `add_compile_definitions` block at `:257-260` (`AMINDS_IMAGE_CONFIG` is `:260`; the warning at
  `:242-248`). *(Rev 1 said "the freeze at `:260`"; the block is `:257-260`, the `message` is `:261`.)*
- ON: `target_sources(aminds_rpi4_boot PRIVATE substrate_probe.c)`, after `add_executable`, and
  `set_source_files_properties(substrate_probe.c PROPERTIES COMPILE_OPTIONS "-fno-lto")`.
  **Why `-fno-lto` (BL-2) and not a restated R9.** The build is `-O3 -mcpu=cortex-a72 -flto`
  (`CMakeLists.txt:76-77`); under LTO the link inlines `uart0_init`, `uart0_puts` and
  `uart0_tx_flush` into `substrate_probe` (the reviewer's experiment, repeated in §6.2 R9), so
  its disassembly holds MMIO and ring stores that are not the probe's and R9 could not tell
  them from a real violation; and an LTO object holds no machine code at all, so a check on the
  object would be vacuous. A restated R9 ("no store of this kind except these") would have to
  allow-list exactly the stores it exists to forbid. With `-fno-lto` the probe's unit is
  compiled to real code, calls the LTO-built `uart0_*` across the unit boundary, and the
  invariant I2 is checkable on it: every store is its stack frame's. The cost is that the probe
  is not inlined with the UART driver — irrelevant to a diagnostic image — and that its code
  differs from what LTO would produce, which is irrelevant for the same reason. The shipped
  image does not contain the unit (R7).
- OFF: none of the above is evaluated beyond the option's declaration; no definition, no
  banner text, no source (I1).

---

## 3. The output

### 3.1 Grammar

Every probe line starts `[SUBSTRATE] ` (12 characters including the space); exceptions: the
banner line. Fields are `name=value` separated by single spaces.

| line | fields |
|---|---|
| banner | `=== Aminds IMAGE: <name> [<config>] ===` |
| `begin` | `R0534 probe: core 0, entry EL=<d>, read-only` |
| `step` | `step <id\|el2\|cache\|mem>` — a Class A marker |
| `id` | `midr=0x<16> mpidr=0x<16> cntfrq=<d>` |
| `el2` | `sctlr=0x<16> hcr=0x<16> actlr=0x<16>` |
| `cache` | `clidr=0x<16> l1d=0x<8> l1i=0x<8> l2=0x<8> kib=<d>/<d>/<d>` |
| `spin` | `d8=0x<16> e0=0x<16> e8=0x<16> f0=0x<16>` — **raw**, the approved words |
| `fw` | `f8=0x<8> fc=0x<8>` — **raw**, the approved words |
| `dig` | `dig <3 hex digits> +<d>: 0x<16>` — fifteen lines: `000`, `020`, `040`, `060`, `080`, `0A0` (each `+32`), `0C0` (`+24`), `100`, `120`, … `1E0` (each `+32`) |
| marker B2 | `reading <GICD\|GICC> at 0x<8> - the output stops here if the window did not answer` |
| marker B3 | `reading <CPTR_EL2\|CPACR_EL1> - the output stops here if the read trapped to EL3 (R-PROBE-TCPAC)` |
| marker B1 | `reading <CBAR_EL1\|CPUECTLR_EL1\|CPUACTLR_EL1\|L2CTLR_EL1> - the output stops here if the read trapped (R-PROBE-TRAP)` |
| B2 result | `gicd: ctlr=0x<8> typer=0x<8> iidr=0x<8>`; `gicc: ctlr=0x<8> pmr=0x<8> iidr=0x<8>` |
| B3 result | `cptr_el2=0x<8>`, `cpacr_el1=0x<8>` |
| B1 result | `cbar_el1=0x<16>`, `cpuectlr=0x<16>`, `cpuactlr=0x<16>`, `l2ctlr=0x<8>` |
| `skipped` | `skipped: <NAME> (build option)` |
| `done` | `done` |

There is no `mem` line: no line carries more than the approved words or a digest (I7).
`kib` is `(NumSets+1) × (Associativity+1) × 64 ÷ 1024` from each `CCSIDR_EL1` (`NumSets` =
bits [27:13], `Associativity` = bits [12:3]; G0 §2 V10).

### 3.2 An example — a PREDICTION, not an output

Every value below is a prediction with the basis G0 §2 gives; the sitting replaces them.

```
=== Aminds IMAGE: r0534-probe [layout=default kickstart=no music=on stages=off disk=Wb13_1.adf substrate-probe=on] ===
[SUBSTRATE] R0534 probe: core 0, entry EL=2, read-only
[SUBSTRATE] step id
[SUBSTRATE] id: midr=0x00000000410FD083 mpidr=0x0000000080000000 cntfrq=54000000
[SUBSTRATE] step el2
[SUBSTRATE] el2: sctlr=0x0000000030C50830 hcr=0x0000000000000000 actlr=0x0000000000000000
[SUBSTRATE] step cache
[SUBSTRATE] cache: clidr=0x000000000A200023 l1d=0x701FE00A l1i=0x201FE012 l2=0x707FE07A kib=32/48/1024
[SUBSTRATE] step mem
[SUBSTRATE] spin: d8=0x0000000000000000 e0=0x0000000000000000 e8=0x0000000000000000 f0=0x0000000000000000
[SUBSTRATE] fw: f8=<a non-zero address> fc=0x00080000
[SUBSTRATE] dig 000 +32: 0x<16 hex>       … fifteen lines, to  dig 1E0 +32:
[SUBSTRATE] reading GICD at 0xFF841000 - the output stops here if the window did not answer
[SUBSTRATE] gicd: ctlr=0x00000001 typer=0x00000466 iidr=0x0200143B
[SUBSTRATE] reading GICC at 0xFF842000 - …
[SUBSTRATE] gicc: ctlr=<recorded> pmr=<recorded> iidr=0x0202143B
[SUBSTRATE] reading CPTR_EL2 - the output stops here if the read trapped to EL3 (R-PROBE-TCPAC)
[SUBSTRATE] cptr_el2=0x000033FF
[SUBSTRATE] reading CPACR_EL1 - …
[SUBSTRATE] cpacr_el1=0x00000000
[SUBSTRATE] reading CBAR_EL1 - the output stops here if the read trapped (R-PROBE-TRAP)
[SUBSTRATE] cbar_el1=0x00000004C0040000
[SUBSTRATE] reading CPUECTLR_EL1 - …
[SUBSTRATE] cpuectlr=0x0000000000000040
[SUBSTRATE] reading CPUACTLR_EL1 - …
[SUBSTRATE] cpuactlr=0x0000000000000000
[SUBSTRATE] reading L2CTLR_EL1 - …
[SUBSTRATE] l2ctlr=0x03000022
[SUBSTRATE] done

=== Aminds IMAGE: r0534-probe [ … ] ===
=== Aminds R0374 - Target Configuration ===
[BOOT] 1-2 entry reached, .bss cleared; firmware entry EL=2, running at EL1
…
```

(`l2ctlr=0x03000022` is `[25:24]` = `0b11` plus the stub's `orr 0x22` on a zero reset; the
reset value of the other bits was not read in the excerpt, so this one is the most
speculative of the list. The digests have no prediction written here: they are compared with
builds by the tool of §3.4, and the builds' digests are facts about builds, not stored.)
The size of the whole probe output is ≈ 2.5 KB: ≈ 0.2 s at 115,200 baud.

### 3.3 The post-probe boot

After `done` the capture continues with `kernel_main`'s own banner (the second `=== Aminds
IMAGE:` line) and `[BOOT] 1-2 … 8`, then `*** R0374 PASS`. That the lines after the probe are
those of an image without it is the sitting's evidence for I5 (§7 pass rule S2).

### 3.4 The comparison tool for the dump (Gate 3 builds it, outside `src/`)

`releases/R0534_Substrate_Probe/tests/host/compare_stub_dump.py` (run with `python3 -I`) reads
the capture's `spin`, `fw` and fifteen `dig` lines and a reader-fetched `armstub8.S`
(**refused unless its sha256 is R33's pin**, `verify_stub_fragments.sh`), builds the three
variants with `stub_build_recipe.sh`'s recipe in a `mktemp -d` directory that it removes on
exit, computes the same fifteen FNV-1a 64 digests over each built binary, and prints, per build:

- the windows **that build defines** (a window is defined when it lies inside the build's size:
  the 256-byte `armstub8` build defines `0x000`–`0x0D7` only, i.e. seven of the fifteen windows;
  the two 512-byte builds define all fifteen), how many are equal to the board's digest, and
  the start of the first difference;
- whether the raw words `d8`, `e0`, `e8` equal the build's (zero) and, **reported, never
  compared**, `f0`–`fc` as read (the firmware patches `0xF0`–`0xFF`).

**Verdict words:** `MATCH armstub8-gic` / `MATCH armstub8` / `MATCH armstub8-gic-highperi` (every
window the build defines equal, and `d8`/`e0`/`e8` equal) or `NO MATCH` (no build is). At most
one `MATCH` can hold, because the three builds differ in windows `000` (plain against GIC) and
`0A0`, `140` (GIC against high-peripheral), which the tool asserts about the builds before
reading the capture. It stores no stub byte in the repository, writes none outside its
temporary directory, and decodes no non-matching dump (G0 §6, Q3, Q4). A `NO MATCH` leaves the
cause open — a different (closed) stub, or the firmware's source having moved from the pin —
and the per-window counts show how much of it agrees.

---

## 4. When something goes wrong

A hang is **a lost sitting**: power-cycle and rebuild with a skip token. What an exception taken
to EL3 does is unconstrained here (`VBAR_EL3` resets UNKNOWN, S1 Table 4-12; the stub installs
no vectors [hypothesis]); a hang is the expected symptom, not the proved one. Nothing the probe
did is left to repair, the power cycle restores everything. *(Rev 1 said "costs one sitting and
nothing else".)*

| outcome | what the capture shows | meaning | action |
|---|---|---|---|
| complete | ends `done`, then the normal boot | all values read | classify per §5 |
| hang at a B1 marker | last line `reading CBAR_EL1 …` (or the next three) | the read trapped to EL3 or was gated: **R-PROBE-TRAP**; the stub hypothesis is wrong for this card | power-cycle; rebuild with `-DAMINDS_SUBSTRATE_PROBE_SKIP="cbar"` (or the named token, or several joined by `;`) and sit again; the values printed before the hang are valid |
| hang at a B3 marker | last line `reading CPTR_EL2 …` / `CPACR_EL1 …` | `CPTR_EL3.TCPAC` is 1: EL3 traps EL2 accesses to these (DDI 0487 D24.2.38) — contrary to the stub hypothesis (`msr CPTR_EL3, xzr`): **R-PROBE-TCPAC** | rebuild with `cptr`/`cpacr` skipped |
| hang at a B2 marker | last line `reading GICD …` / `GICC …` | the window did not answer: the GIC is not enabled or not at this address, or the interconnect stalls (**R-PROBE-ABORT**) | rebuild with `gicd`/`gicc` skipped |
| hang at a `step` marker | last line `step el2` / `step cache` / `step mem` | a Class A read trapped or hung, **which the analysis said cannot happen**: a finding of the first rank, not a probe defect | do not rebuild blindly: report the step to the session |
| output stops after the banner or `begin`, before `step id` | no `step` line | a defect in the probe path itself (stack, `.bss`, UART) | not a hardware finding: Gate 4 defect; the host test and the object-level check are what should have caught it |
| no output at all | not even the banner | either the card/UART (as in any sitting) or `boot.S`; compare with a shipped image's boot | check with a known-good image first |
| complete but `[BOOT] …` or `R0374 PASS` missing after | probe finished, boot did not | I5 broken (a probe side effect) | Gate 4 defect |

---

## 5. Pass rule per value, and what each reading means for R0535

"Pass" here means *the reading is classified*; none of these is a go/no-go for the
milestone (that is R0538's). Each row's last column is the effect on R0535's Gate 0, the
next release that reads this.

| id | reading | meaning for R0535 |
|---|---|---|
| V1 `entry EL` | 2 | the secondary EL2 path of R33 §2.1 is the right shape. 1 would invert it (no EL2 to write: SMPEN/`ACTLR` writes are gone). Known: 2 |
| V2 `midr` | `…410FD083` | S1 (r0p3) is the manual for the silicon on core 0. Anything else: re-pin S1 before R0535's Gate 0 |
| V3 `mpidr` | `…80000000` | core 0 of cluster 0. A non-zero `Aff1` changes how R0535 decodes a core number |
| V4 `sctlr_el2` | `0x30C50830` | **fingerprint 1**: an EL3 stage that writes `SCTLR_EL2` as the stub does ran. `0x30C50838` (reset): no EL3 stage wrote it — the stub hypothesis is unsupported at this point; R0535 treats every S3 fact as unknown. Another value: record the bits |
| V5 `hcr_el2` | bits [14] TWE = 0, [27] TGE = 0, [4] IMO = 0 | `boot.S` sets `HCR_EL2.RW` and **keeps every other bit the firmware left** (`boot.S:51-53`), so whatever is read here is what core 0's EL1 runs under today. TWE = 1: `WFE` at EL1 traps to EL2, which has no vector — R0536's idle may not use `WFE` at EL1 until the EL2 path clears it. TGE = 1 or IMO = 1: physical IRQs do not reach EL1 — R0539's design must clear them on the EL2 path. 0: nothing is constrained. Each non-zero bit is a design input to R0535's Gate 0, not a free fix |
| V6 `cptr_el2` | `0x000033FF` | **Class B3 (read can trap if `CPTR_EL3.TCPAC` = 1).** TFP = 0: no EL2 trap on FP from EL1. TFP = 1: R0535 clears it (planned explicit) |
| V7 `actlr_el2` | bit 1 = 0 | EL1 code (the kernel) cannot touch `CPUECTLR_EL1`; R0535's SMPEN handling stays on the EL2 path. Bits 0, 4, 5, 6 likewise for `CPUACTLR`, `L2CTLR`, `L2ECTLR`, `L2ACTLR` |
| V8 `cpacr_el1` | `FPEN` = `0b00` (`0x0`) | **Class B3.** FP/SIMD traps at EL1 until R0535's `CPACR_EL1` write on every core (Q3, Francesco's yes). `0b11`: already open; R0535 writes it anyway |
| V9 `clidr` | `0x0A200023` | two cache levels, L1 split, L2 unified — `mmu.c`'s set/way loop (`:147-187`) covers both. Different: the loop is re-read |
| V10 `l1d`/`l1i`/`l2` | each equals a row of Table 4-37 | L2 size known (R-SMP-L2 closed). A 1 MiB L2 is smaller than `sizeof(am_machine_t)` = 1,486,032 B (`main.c:220`; ratio 1.42): the struct alone does not fit, which R0536/R0538 must keep in mind. **Nothing is concluded about the working set, the other cores' use of the L2 or where the contention `C` lies** — that is R0536's measurement. A 2 MiB or 4 MiB L2 removes only the size argument. A value matching no row: the TRM table is not this silicon's |
| V11 `cbar` | informational | no decision rests on it; `0x4C0040000` would match S4 §6.5.1's GIC base. **Class B1** (an `s3_1_c15` encoding): own marker |
| V12 `spin` | all zero | no core has been released; the table is where S3 says (with V12b). A non-zero word: something already wrote an entry — **stop**, find out what before R0535 writes. `f0` is expected zero: the build has the stub's magic there, the firmware reads and clears it (S3's comment) |
| V12b digests | `MATCH armstub8-gic` | **R-SMP-STUB "which stub" is observed**, graded *observed* only for the windows compared: the open source is the code that runs; the park/release protocol still needs a released core (R0535). Equality is **expected** (an assembler-only file has no toolchain freedom, G0 §6), not "likely"; a NO MATCH may equally mean the firmware's built-in stub is a different revision of the source than the pin. `MATCH armstub8`: the stub sets up no GIC — R0539's Group-1 premise (R33 §2.6) fails; it compares seven windows. `MATCH …highperi`: the GIC is at `0x4C0041000` and the peripheral window differs. `NO MATCH`: **R-PROBE-DISASM** (Q3, Q4); R0535's Gate 0 may not rely on S3 |
| V13 `cpuectlr` | `0x40` | **fingerprint 2**; SMPEN set; the prefetch distances are `0b00` — a **state reading**, the premise Q7's measurement needs (`0x1B00000040` is the reset-prefetch case); the probe measures no performance. Bit 6 clear: core 0 runs its caches without SMPEN; R0535 sets it on every secondary before its MMU (EL2 path). A reset-valued prefetch field with bit 6 set: someone else wrote it; Q7 moot |
| V14 `cpuactlr` | bit 7 = 0 | WFE waits (R0536's idle is valid). Bit 7 = 1: WFE is a NOP — R0536 spins, and R33 §4.2's heat mitigation changes |
| V15 `l2ctlr` | `[25:24]` = `0b11` | four processors present. `[2:0]` = `0b010` with `[5]` = 1: **fingerprint 3**, the stub's L2 latency write. Others: recorded |
| V16 `f8`/`fc` | `fc` = `0x00080000`, `f8` non-zero | the firmware's own entry word equals the image's link address: **R-SMP-LOADADDR** has an observation; S7's `0x200000` is not what this boot does. **`fc` = `0x00200000`**: the firmware's word follows S7, the image runs at `0x80000` by another path (a `kernel_address`-like setting or the stub's patch differing): recorded as is, and S7 stays contradicted by the board only as to the loader, not as to this word. **`fc` = 0 or anything else**: the word is not the load address (the patch is not what S3 says, or it is not made on this boot); R-SMP-LOADADDR stays open with the value as its evidence |
| V17 `gicd ctlr` | bit 0 = 1 | the distributor forwards Group 1 (the secondaries' setup took effect). 0: R0539 enables it from the Non-secure copy, if the architecture lets it — a Gate 0 question there |
| V18 `gicd typer` | `0x…0466` | 224 interrupt IDs, 4 CPU interfaces, Security Extensions present: R33 §2.6's Secure-only Group-1 argument stands. SecurityExtn = 0 would void that table |
| V19 `gicd iidr`, V22 `gicc iidr` | `0x0200143B`, `0x0202143B` | S2a's r0p1 is the GIC on the silicon (R-SMP-GICREV closed). A different `Revision` field: re-pin S2a at R0539's Gate 0 |
| V20 `gicc ctlr`, V21 `gicc pmr` | recorded | the Non-secure views of the stub's `0x1e7` and `0xff` (R33 §2.6); R0539 reads them against S2b |

**Sitting-level pass (S1–S3):** **S1** the capture is *complete*, or ends at exactly one
marker and the skip-token rebuild completes (the values then come from two captures); **S2**
after `done` the boot reaches `*** R0374 PASS` with the same `[BOOT]` lines as any plain
image (I5); **S3** every row above is classified, or explicitly left open with a reason.
*S1–S3 mean "classified", and nearly any capture passes them by design; the content is the
per-value rows and §5.1.*

### 5.1 The stub hypothesis, from the observations together (C7)

The five fingerprints are V4 (`SCTLR_EL2`), V12b (the digests), V13 (`CPUECTLR_EL1` bit 6 and the
prefetch field), V15 (`L2CTLR_EL1`) and V17 (`GICD_CTLR` bit 0). The session records the
hypothesis "the built-in stub is `armstub8.S` at the pin, built with the GIC" as:

| outcome | when |
|---|---|
| **supported** | V12b `MATCH armstub8-gic`, **and** V4 = `0x30C50830`, **and** V13 has bit 6 set with the prefetch field `0b00`, **and** V15's `[5]` = 1 and `[2:0]` = `0b010`. V17 = bit 0 set is consistent, not required |
| **refuted** | V12b `NO MATCH` **and** V4 = `0x30C50838` (the reset value) **and** V13 bit 6 clear or its prefetch field at the reset value: nothing of the stub's effects and none of its bytes |
| **mixed** | every other combination — e.g. `MATCH` with V4 at its reset value (the bytes are there and did not run, or something wrote after them); `NO MATCH` with all three register fingerprints present (a stub that does what S3 does but is not its bytes: R-PROBE-DISASM, and the pin may have drifted); a `MATCH armstub8` or `…highperi` |

In **mixed** and **refuted**, R0535's Gate 0 treats every S3 fact it has not itself observed
as unknown and may not rely on the spin-table layout without a released core.

---

## 6. Host-side validation (Gate 3 builds, Gate 4 runs)

### 6.1 I1 — shipped images byte-identical

`tests/host/offbuild_identity.sh`: *before* any edit (Gate 3's first step) build, with
`AMINDS_IMAGE_NAME=r0534-identity` and one fixed build directory name, the plain
configuration and **the Kickstart bench configuration — which is required, so the ROM must be
present on the machine that runs it** (it is the benchmarked configuration; a missing ROM
fails the script, it does not skip), and record `sha256sum` of each `kernel8.img` and `.elf`
in `tests/host/baseline_hashes.txt`. After the edits rebuild both and require equality. The
other configurations (layout candidates, music, stages, engine profile, board hash, vsync
probe) are **not** hashed: they are covered by R6 (the preprocessed `boot.S`) and R7 (the
generated build files), and Gate 4 says so. Also require that the OFF configure's generated
build files contain no `substrate_probe` (R7). (R0448 asserts the flat image is deterministic;
R0460's layout work depends on it.) The equality is against HEAD *at the same image name*: the
name is embedded in the image, so it does not extend to images that carry another name; Gate 4
states **which sitting benchmarked a tree whose source equals HEAD's** (the benchmark the
release relies on under Q1), by commit.

### 6.2 The structural check, `tests/check_substrate_probe.sh`

Source-level, comments stripped as `check_pmu_confinement.sh` does, plus one object-level rule
(R9) that runs when a cross toolchain is present. Rules, each a `[PASS]`/`[FAIL]` line:

- **R1** `substrate_probe.c`/`.h` include only `<stdint.h>`, `<stddef.h>`, `"uart0.h"`,
  `"substrate_probe.h"`; the text `aminds/` occurs nowhere.
- **R2** every `__asm__` template is one of: `mrs %0, <name>` with `<name>` in the §2.3
  list, `msr csselr_el1, %0`, `isb`, `ldr %w0, [%1]`, `ldr %0, [%1]`.
- **R2b** *(C8)* in the seam block each `case SP_<REG>:` is followed by the `mrs` name that
  §2.3 pairs with it (a table in the check: `SP_HCR_EL2` ↔ `hcr_el2`, `SP_CBAR` ↔
  `s3_1_c15_c3_0`, …). The host unit test cannot execute the real accessors; R2, R2b and R9 and
  the sitting are what check them.
- **R3** none of `sev`, `wfe`, `wfi`, `dc `, `ic `, `tlbi`, `dsb`, `dmb`, `hvc`, `smc`,
  `svc`, `eret`, `str`, `stp`, `msr` (other than R2's) appears. **R3b** the word `volatile`
  occurs only as `__asm__ volatile` — a hygiene rule (all hardware access is through the
  seams); *it does not by itself keep a C store out: a plain pointer store contains no
  `volatile` (rev 1 claimed otherwise).* **R3c** no statement stores through a pointer: after
  comment stripping there is no `*(` or `* (` cast-dereference of an object pointer, no line
  beginning with `*` or `(*`, and no `]` followed by `=` that is not `==`. R3c is a source
  heuristic; **R9c is its teeth** (M3b, a plain-pointer store, is killed by both).
- **R4** the only `SP_GIC*` macros are the six of §2.3, with those values; the GIC bases
  are the only `0xFF8…` literals.
- **R5** in the function that issues each Class B read (B1, B2, B3), the statements before it
  contain a call to the marker printer and to `uart0_tx_flush`, in that order, and no other
  read in between. **R5b** the same for each Class A group: a `step` marker and a flush
  precede its first read.
- **R6** `boot.S` with `AMINDS_SUBSTRATE_PROBE` undefined, preprocessed (`cc -E -P`), is
  identical to the baseline recorded at Gate 3's start; with it defined it contains
  `bl substrate_probe` exactly once and no `msr`/`mrs` the baseline lacks.
  **R6b** *(BL-2)* with it defined, the fragment, between `lsr x19, x19, #2` and `cmp x19, #2`:
  contains, in order, `ldr x0, =_stack_top`, `mov sp, x0`, `ldr x0, =__bss_start`,
  `ldr x1, =__bss_end`, the clear loop (`cmp x0, x1` / `b.ge` / `str xzr, [x0], #8` / `b`),
  `mov x0, x19`, `bl substrate_probe`; **no** instruction in it names `x19` as a destination
  (`mov x19`, `ldr x19`, `mrs x19`, `add x19`, … and `x19` is never the base of the clear
  loop); and no `msr` appears between the start of `boot.S` and the end of the fragment.
- **R7** the OFF configure's generated build files do not name `substrate_probe.c`.
- **R8** `CMakeLists.txt` refuses (greps for `FATAL_ERROR` beside) `SKIP` without the option
  and the option with `AMINDS_BOARD_HASH`. **R8b** `CMakeLists.txt` sets `-fno-lto` on
  `substrate_probe.c` (a `set_source_files_properties` naming both on the same statement).
- **R9** *(rewritten; BL-2)* with the cross toolchain present and an optional argument (the
  probe's object file, `substrate_probe.c.obj` of a probe build), `objdump -d` of the **whole
  object** (every function of the unit, including its `static` helpers — a disassembly of
  `substrate_probe` alone would miss them) satisfies:
  - **R9a** (vacuity guard) the object has a non-empty `.text` and **no** `.gnu.lto_*`
    section: an LTO object holds no machine code and every other R9 line would pass on nothing;
  - **R9b** no `sev wfe wfi dc ic tlbi dsb dmb hvc smc svc eret`, and no `msr` other than
    `csselr_el1`;
  - **R9c** every `str`/`stp`/`strb`/`strh`/`stur*` is `sp`-relative (its address operand is
    `[sp…]`, pre-index writeback included): the unit's only stores are its stack frame's;
  - **R9d** the `mrs` of the four B1 encodings number `4 − (skipped B1 tokens)` and the
    `mrs` of `cptr_el2` and `cpacr_el1` number `2 − (skipped B3 tokens)` (rev 1's garbled
    parenthesis, "four when no skip token is set (three when… i.e. one per un-skipped…)",
    meant this: one per un-skipped register).
  **The scratch build that shows R9 passes on a correct build (BL-2, 2026-10-08).** A stand-in
  `substrate_probe.c` of this specification's shape (the seams, helpers, order and digest of §2.3;
  scratch, not the Gate 3 file) was compiled with the project's flags `-O3 -mcpu=cortex-a72
  -flto -Wall -Wextra -Werror -ffreestanding -fno-builtin -mgeneral-regs-only -std=gnu17`
  and `boot.S` carrying the §2.2 fragment, linked with `link.ld`:
  *without* `-fno-lto` the object holds `.gnu.lto_*` sections (R9a fails) and the linked
  `substrate_probe` disassembles with non-`sp` stores (`str w0, [x2]`, `str w16, [x15]` …:
  MMIO and ring stores inlined from `uart0.c`: the reviewer's finding, reproduced); *with*
  `-fno-lto` the object is 4,637 bytes of `.text`, no LTO section, six `str` and six `stp`,
  every one `[sp…]`, four `msr csselr_el1`, no forbidden mnemonic, exactly four `mrs` of the B1
  encodings and one each of `cptr_el2` and `cpacr_el1`, no floating-point register, and the
  image links with `uart0_init`/`uart0_puts`/`uart0_tx_flush` resolved across the unit
  boundary. (The stand-in is not kept in the tree; the experiment is reproducible from §2.3.)
- **R10** *(BL-1)* every call to `sp_rd32(`/`sp_rd64(` in the unit is one of: the six GIC
  accesses (arguments built from `SP_GIC*`), the digest function's own read, or the six
  approved literals (`0xD8`, `0xE0`, `0xE8`, `0xF0` as 64-bit; `0xF8`, `0xFC` as 32-bit); no
  loop over addresses prints the value read.

### 6.3 The unit test, `tests/host/test_substrate_probe.c`

Compiled with the host `cc`, `-DSP_HOST_SEAM`, including `substrate_probe.c`, with fakes for
`uart0_init/putc/puts/tx_flush`, `sp_rd_sysreg`, `sp_wr_csselr`, `sp_rd32/64`, and a clock.
The canned register file holds **distinct synthetic values per register** (not §3.2's
predictions), so that a printed field cannot be mistaken for its neighbour. Cases:

- **T1** the output equals a golden text (`tests/host/golden_probe_output.txt`, written by hand
  from the grammar of §3.1 over the synthetic file) character for character. *T1 checks
  formatting and which register feeds which field; it does not check that a value is right
  (nothing on a host can); §3.2 is an example, not T1's golden.*
- **T2** the **whole event sequence** — every register read, memory read, marker, flush and
  print, in order — equals the sequence of §2.3's order of operations
  (`tests/host/golden_event_order.txt`): in particular the GIC block, then the TCPAC block, then
  the B1 block, and before each Class B read a marker `puts` and a `tx_flush`, in that order,
  with nothing between the flush and the read; before each Class A group, a `step` marker and a
  flush.
- **T3** compiled once per skip token (eight): the read callback is never called for that
  register, the `skipped:` line is printed, every other line is unchanged; compiled with all
  eight: no Class B read at all.
- **T4** `entry_el = 1`: no `SP_SCTLR_EL2`, `SP_HCR_EL2`, `SP_CPTR_EL2`, `SP_ACTLR_EL2`,
  `SP_CPUECTLR`, `SP_CPUACTLR`, `SP_L2CTLR` read; the "not read" lines appear; `SP_CPACR_EL1`
  and `SP_CBAR` are still read, each after its marker.
- **T5** the only write is `sp_wr_csselr`, called four times: `0`, `1`, `2`, then the value
  that was read at the start (the restore).
- **T6** the set of memory addresses read is exactly: as 32-bit, `{0x000, 0x004, … 0x0D4}`,
  `{0x0F8, 0x0FC}` and `{0x100, 0x104, … 0x1FC}`; as 64-bit, `{0xD8, 0xE0, 0xE8, 0xF0}` —
  nothing outside `[0, 0x200)`, and nothing in `0xD8`–`0xF7` as 32-bit.
- **T7** the set of GIC addresses read is exactly `{0xFF841000, 0xFF841004, 0xFF841008,
  0xFF842000, 0xFF842004, 0xFF8420FC}`.
- **T8** hex width and case: a register of `0x1` prints `0x0000000000000001`; a 32-bit one
  `0x00000001`; digits `A–F` uppercase.
- **T9** after the last flush, the fake clock advances ≥ 20 ms (`freq/50` ticks) before the
  function returns; with `CNTFRQ = 0` the 54 MHz default is used.
- **T10** `kib` arithmetic on the three Table 4-37 encodings: 32, 48, 1024.
- **T11** *(BL-1)* the digest: the published vectors of §2.3 (`""`, `"a"`, `"foobar"`) through
  the unit's own byte loop; and on a canned memory the digest of each of the fifteen windows
  equals the value an independent implementation (`tests/host/fnv_check.py`, `python3 -I`)
  computes over the same bytes, little-endian from 32-bit words.
- **T12** *(BL-1)* with the canned memory holding at address `a` the word `0xA5000000 | a`
  (distinct, recognisable), the output contains the printed forms of the words at `0xD8 … 0xFC`
  and **contains none of the printed forms of any other address's word**; no output line has
  more than the grammar's fields.

### 6.4 The existing checks

- `tools/check_rpi4_boot_image.sh`: passes on the OFF image (unchanged result, 40/0 as
  recorded at R0497's freeze) **and** on a probe image (the floating-point scan, `.bss` size
  and alignment, `_stack_top`, libc resolution, undefined symbols, entry `0x80000`).
- `tools/check_rpi4_driver_syntax.sh` gains two passes over `substrate_probe.c`
  (`-fsyntax-only -ffreestanding -mgeneral-regs-only -Wall -Wextra -Werror`, with
  `AMINDS_IMAGE_NAME`/`_CONFIG` defined as `main.c`'s pass does): once with no skip token,
  once with all eight.
- `tests/check_pmu_confinement.sh`: unchanged and passing — the probe's registers share no
  name with its pattern (`mdcr_el2` and the PMU set).
- The host `verify` ends `rc 0`.

### 6.5 No machine-visible change — shown, not asserted

The probe is HAL-only and OFF by default. The evidence is structural: **(a)** I1 (the
shipped bytes are identical, for the configurations §6.1 names; R6/R7 for the rest); **(b)** the
set of files the release changes, intersected with
the files the host libraries and tests compile — `src/machine/`, `src/hal/*.c` outside
`rpi4/`, `include/aminds/`, `tests/` other than the new check — is empty
(`tests/host/untouched_set.sh`, from `git diff --name-only` against `cc2dae65`); **(c)**
`reference/` untouched (`check_reference_frozen.sh`); **(d)** the host `verify` passes. The
Perceptual Oracle at ε = 0 and the barrier-hash comparison are **not rerun**: the milestone's
rule ("where it touches what the machine computes", `SMP_SUBSTRATE_MILESTONE_STATE.md`)
is not engaged, and Manifest §15.7/§23.3 ("The machine must remain deterministic with or
without diagnostic tools enabled.") is met by absence in the shipped image. With the option
**ON** the probe does perturb the boot (UART initialised twice, `.bss` cleared twice, a 20 ms
wait) — nothing the machine computes; the probe image is a diagnostic image, not a benchmark.
Gate 4 states this and cites (a)–(d).

### 6.6 Mutants — the checks must fail on each

`tests/host/mutate_*.sh` (R0532's pattern: copy to a scratch directory, apply the change,
run the check, require a non-zero exit, restore):

| mutant | change | caught by |
|---|---|---|
| M1 | add `msr hcr_el2, x0` inside the probe | R2, R3, R9b |
| M2 | add a `sev` | R3, R9b |
| M3 | replace the `spin` read by a C store `*(volatile uint32_t *)0xE0 = 1u` | R3b, R3c, R2 |
| M3b | the same with a **plain** pointer: `*(uint32_t *)0xE0 = 1u;` | R3c, R9c |
| M4 | add `SP_GICC_IAR 0x00C` and read it | R4, T7 |
| M5 | delete the `uart0_tx_flush()` before the `CPUECTLR_EL1` read | R5, T2 |
| M6 | make the `bl substrate_probe` in `boot.S` unconditional | R6, I1's identity script |
| M7 | ignore `AM_SP_SKIP_GICD` (drop the `#ifndef`) | T3 |
| M8 | `#include "aminds/am_machine.h"` | R1 |
| M9 | extend the window table to `0x220` (or add a 32-bit read there) | T6 |
| M10 | remove the 20 ms wait | T9 |
| M11 | print `0x%x` lowercase / short | T8, T1 |
| M12 | read `CSSELR` without restoring it | T5 |
| M13 | delete `mov sp, x0` from the `boot.S` fragment | R6b |
| M14 | delete the `.bss` clear loop from the fragment | R6b |
| M15 | clobber `x19` (`mov x19, x0` before the `bl`) | R6b |
| M16 | call `substrate_probe` twice | R6, R6b |
| M17 | move the fragment below the first `msr` (after `msr hcr_el2, x0`) | R6b |
| M18 | run the B1 block before the B2 block (a read-order change) | T2 |
| M19 | `case SP_HCR_EL2:` reads `sctlr_el2` | R2b, T1 |
| M20 | print a raw `mem` line over `0x000`–`0x1FF` (the rev-1 design) | R10, T12, the capture-grammar check |
| M21 | the digest with the bytes in big-endian order, or FNV-1 (multiply first) | T11 |
| M22 | drop `-fno-lto` from the CMake property | R8b (and R9a, on a probe build) |

---

## 7. The board sitting (Francesco's; the Italian run sheet is written at Gate 4)

Bare-Metal Target Validation is performed by Francesco alone; a release that reaches it
stops and hands off. This section is the contract the run sheet translates.

**Preconditions.**
1. **The card** is as Francesco reported (R0533, "Hand-offs answered"): no `armstub*.bin`,
   `start4.elf` dated 2026-06-18, the repository's `config.txt`. No listing step is needed;
   if the card changes before the sitting (a firmware update), say so.
2. **The image.** Built from the Gate 3 tree with `-DAMINDS_SUBSTRATE_PROBE=ON
   -DAMINDS_IMAGE_NAME=r0534-probe` (Kickstart **off**: no ROM, no disk), the cross `verify` at
   its usual count; copied to the boot partition as `kernel8.img` with the repository's
   `config.txt`. A second copy of the same tree built with `-DAMINDS_SUBSTRATE_PROBE_SKIP=…`
   is prepared only if the first sitting hangs (§4).
3. **The rig, as in any sitting:** Pi 4 B Rev 1.5, USB-serial on GPIO14/15 at 115200 8N1,
   capture to a file *before* power is applied, the heatsink fitted, HDMI as usual.
4. **A cold start:** power removed, five seconds, applied (the firmware writes the stub's
   words at every power-up; a cold start removes any doubt about what a previous run left).

**Steps.** (1) Start the capture; apply power. (2) Wait for
`*** R0374 PASS` or, if the output stops, 30 s of silence. (3) Save the capture as
`releases/R0534_Substrate_Probe/tests/target/01-probe.log` with a provenance header (as
R0460's logs have). **Before it is committed, the capture-grammar check
(`tests/host/check_log_grammar.sh`) must pass on it**: every probe line matches §3.1, there is
no `mem` line and no line with a run of more than the grammar's words (I7). The log then
contains the approved raw words `0xD8`–`0xFF` and fifteen digests, and no other byte of the
stub or the firmware. (4) Send the capture. (5) Only on a hang:
power-cycle and repeat with the skip-token image named in the §4 table, capture
`02-probe-skip.log`.

**Expected.** §3.2's shape; the values are the session's to classify (§5). The sitting does
not decide whether the values are "good": it records them.

**Pass rule.** S1, S2, S3 of §5. The release does not wait for any particular value: a
`NO MATCH` comparison, a hang at a marker, a bit-6-clear `CPUECTLR` are *results*, each with
its register row (G0 §11) and its consequence for R0535 (§5, §5.1).

**What the sitting must not be read as.** It is not the validation of the park-and-release
protocol (no core is released; ADR-0073's "Park-and-release protocol confirmed on silicon"
stays R0535's), nor a benchmark (Q1 of the release document).

---

## 8. Acceptance (Gate 4)

| id | criterion | evidence |
|---|---|---|
| A1 | I1: OFF images byte-identical (plain **and** the Kickstart bench configuration, the ROM being present — required); the other configurations covered by R6/R7, not by hash, and Gate 4 says so; Gate 4 states which sitting benchmarked a tree equal to HEAD's source | `offbuild_identity.sh`, hashes |
| A2 | `check_substrate_probe.sh` R1–R10 pass; all twenty-three mutants (M1–M22 and M3b) fail it or the unit test | their logs |
| A3 | `test_substrate_probe.c` T1–T12 pass | its log |
| A4 | `check_rpi4_boot_image.sh` passes on OFF and probe images; `check_rpi4_driver_syntax.sh` and `check_pmu_confinement.sh` pass | `verify` logs |
| A5 | host `verify` rc 0; `untouched_set.sh` empty intersection; `check_reference_frozen.sh` passes | logs |
| A6 | the probe **object**'s disassembly satisfies R9 (R9a–R9d) | log |
| A7 | the sitting: S1, S2, S3, and the stub-hypothesis outcome of §5.1 stated | `tests/target/` captures; `docs/gate4_board_sitting.md` (Gate 4 writes it with the run sheet) |
| A8 | G0 §11's register rows updated in `SMP_SUBSTRATE_MILESTONE_STATE.md` at the freeze, **and "no new ADR" recorded there** (with Francesco's Q2 answer and, if given, the ADR-0008 annotation) | the freeze commit |
| A9 | *(BL-1)* the committed capture(s) pass `check_log_grammar.sh` and contain no stub or firmware byte beyond the approved words; the comparison tool's output is recorded as counts and a verdict word | the logs, `docs/gate4_board_sitting.md` |

## 9. Out of scope

Releasing a core; a stack, vector or `VBAR_*` write; `CPACR_EL1`/`CPTR_EL2` writes (R0535); the
firmware revision (R-PROBE-FWREV); `L2ECTLR_EL1`/`L2ACTLR_EL1` (R-PROBE-L2CTL); the interrupt
controller beyond six ID/control words (R0539); **printing, storing or decoding the raw bytes
of `0x000`–`0x0D7` and `0x100`–`0x1FF`** (R-PROBE-DISASM, Q3, Q4; if Francesco allows it, a
later, separately designed option); a benchmark (Q1); an ADR (G0 §8, Q2).
