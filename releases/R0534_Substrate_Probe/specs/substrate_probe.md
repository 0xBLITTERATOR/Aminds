# R0534 — Substrate Probe: specification (Gate 1)

**Model in force for this step: Sonnet** (Gate Model Policy rule 13: Gate 1 stays on
Sonnet in every case). Status: **draft for Gate 3**, written 2026-10-08 from
`docs/gate0_research.md` (cited **G0 §n**) and R0533's record (**R33 §n**). Every
register, address and instruction here is traceable to a row of G0 §2; every citation is
checked by `docs/sources/verify_quotes.sh`. This document changes nothing by existing:
no `src/` file is edited at Gates 0–1.

---

## 1. What is being built, and the invariants it must keep

A **read-only probe**, compiled into the board image only when `AMINDS_SUBSTRATE_PROBE` is
ON (default OFF), that runs on **core 0 at EL2 before `boot.S` writes anything**, prints
the values of G0 §2 on the UART, and then lets the boot continue exactly as it does
today. It exists to convert R33's hypotheses about the firmware's state into
observations before R0535 writes any.

**Invariants** (each is checked, §6):

- **I1 — nothing shipped changes.** With the option OFF, every configuration's
  `kernel8.img` and `.elf` are byte-identical to HEAD's (`cc2dae65`'s tree). No
  `boot.S` instruction, no symbol, no banner byte is added to a shipped image. (G0 §7.)
- **I2 — read-only.** The probe issues loads, `mrs` and `isb`, and exactly one `msr`:
  `CSSELR_EL1` (a cache selector, restored; G0 §2 note b). It issues no store to memory
  other than its own stack, no `sev`/`wfe`/`wfi`, no cache or TLB maintenance, no
  `hvc`/`smc`, and writes no other system register. It cannot release a core (G0 §5.4).
- **I3 — no machine header.** The probe's files include only `<stdint.h>`, `<stddef.h>`,
  `"uart0.h"` and their own header; no `aminds/` header (R33 §3's rule for substrate code).
- **I4 — a failure names itself.** Before each Class B read (G0 §4) the probe prints a
  marker and flushes it to the UART; if the read hangs the capture ends at that marker.
- **I5 — `kernel_main` sees today's state.** After the probe returns, `.bss` is cleared
  again by `at_el1`, the UART is re-initialised after its FIFO has drained, and the boot
  proceeds through `[BOOT] 1-2 … 8` and the R0374 verdict unchanged.
- **I6 — core 0 only, once.** The call is on the primary core's path (after
  `cbz x0, primary_core`); secondaries are not touched and not released.

---

## 2. The code change

### 2.1 Files

| file | change | note |
|---|---|---|
| `src/hal/rpi4/substrate_probe.c` | **new** | the probe; includes §1 I3's headers only |
| `src/hal/rpi4/substrate_probe.h` | **new** | `void substrate_probe(uint64_t entry_el);` and nothing else; `<stdint.h>` only |
| `src/hal/rpi4/boot.S` | edit | one `#ifdef AMINDS_SUBSTRATE_PROBE … #endif` block (§2.2) |
| `src/hal/rpi4/CMakeLists.txt` | edit | option, skip tokens, banner, conditional source (§2.4) |
| `tools/check_rpi4_driver_syntax.sh` | edit | two more `-fsyntax-only` passes over `substrate_probe.c` (§6.4) |
| `tests/check_substrate_probe.sh` | **new** | the structural check (§6.2); registered in the root `CMakeLists.txt` next to `check_pmu_confinement.sh` (`:4194`) |
| `CMakeLists.txt` (root) | edit | that registration, one `add_test`/custom-target line, nothing else |
| `releases/R0534_Substrate_Probe/tests/host/` | **new** | the unit test, the identity script, the mutation scripts (§6) |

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
macro undefined, the preprocessed `boot.S` is token-identical to HEAD's (R6).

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
in the probe: `boot.S` already has it and passes it as the argument.

**Constants.**

| name | value | source |
|---|---|---|
| `SP_GICD_BASE` | `0xFF841000` | S4 §6.5.1 + S2a Table 3-1 (G0 §5.1) |
| `SP_GICC_BASE` | `0xFF842000` | idem |
| `SP_GICD_CTLR`, `SP_GICD_TYPER`, `SP_GICD_IIDR` | `0x000`, `0x004`, `0x008` | S2b §4.3.1–4.3.3 |
| `SP_GICC_CTLR`, `SP_GICC_PMR`, `SP_GICC_IIDR` | `0x000`, `0x004`, `0x0FC` | S2b §4.4; S2a Table 3-6 |
| `SP_SPIN_WORDS` | `0xD8, 0xE0, 0xE8, 0xF0` | S3 (hypothesis) |
| `SP_DUMP_BYTES` | `0x200` | the size of `armstub8-gic.bin`, G0 §6 |
| `SP_WAIT_NUM` / `SP_WAIT_DEN` | 1 / 50 (20 ms) | G0 §3 point 3 |

No `SP_GIC*` macro other than these six offsets may exist (R4).

**Order of operations** (this order is the specification; Class A first, B last).

1. `uart0_init()`.
2. Banner: `"\n=== Aminds IMAGE: "` `AMINDS_IMAGE_NAME` `" ["` `AMINDS_IMAGE_CONFIG` `"] ===\n"`
   (R0460: the capture names its image first; `kernel_main` prints the same line again
   when the boot proper begins, which marks the end of the probe in the capture).
3. `begin` line (§3).
4. **Class A:** `id`; if `entry_el == 2`: `el2`; `cache` (with `CSSELR_EL1` saved, written 0,
   1, 2 with `isb` before each `CCSIDR_EL1` read, restored, `isb`); `cbar`.
5. **Memory:** `spin` (four 64-bit loads), then the dump: 128 × 32-bit loads `0x000…0x1FC`,
   eight words a line.
6. **Class B1** (`entry_el == 2` only, each unless skipped): marker, `uart0_tx_flush()`,
   read, print — in the order `CPUECTLR_EL1`, `CPUACTLR_EL1`, `L2CTLR_EL1`.
7. **Class B2** (each unless skipped): marker, `uart0_tx_flush()`, the three reads, print —
   `GICD`, then `GICC`.
8. `done` line; `uart0_tx_flush()`; wait 20 ms on the generic timer (`CNTPCT_EL0`, with
   `CNTFRQ_EL0` as read in step 4, or 54,000,000 if it read 0); return.

At `entry_el == 1` the `el2` line is replaced by `el2: not read (entry EL=1)` and Class B1
by `cpu: not read (entry EL=1)`; Class A (the rest), memory and Class B2 run as above. (EL1
entry has never been observed; the branch exists so the probe cannot trap on a path
`boot.S` itself supports, `boot.S:46-47`.)

**Skip tokens.** `AM_SP_SKIP_CPUECTLR`, `AM_SP_SKIP_CPUACTLR`, `AM_SP_SKIP_L2CTLR`,
`AM_SP_SKIP_GICD`, `AM_SP_SKIP_GICC`. A skipped read is not compiled; in its place the
probe prints `[SUBSTRATE] skipped: <NAME> (build option)`. `-Wunused` must stay clean
under every combination (§6.4 compiles all five and none).

**Formatting.** Hex uppercase, fixed width: 16 digits for a 64-bit register, 8 for a 32-bit
one, each after `0x`; decimal for `cntfrq` and the `kib` triple. Helpers are local to the
file (`sp_hex(v, digits)`, `sp_dec(v)`); the probe does not use `main.c`'s `static`
`put_hex32`.

### 2.4 `CMakeLists.txt` (`src/hal/rpi4/`)

- `option(AMINDS_SUBSTRATE_PROBE "R0534: print the firmware's state on core 0 at EL2 before the boot proper (read-only; OFF = byte-identical)" OFF)` and
  `set(AMINDS_SUBSTRATE_PROBE_SKIP "" CACHE STRING "…tokens: cpuectlr;cpuactlr;l2ctlr;gicd;gicc")`,
  placed beside `AMINDS_VSYNC_PROBE` (`:158`).
- ON: `add_compile_definitions(AMINDS_SUBSTRATE_PROBE=1)`; each skip token (validated
  against the five names, else `FATAL_ERROR`) becomes `AM_SP_SKIP_<TOKEN>=1`.
  `AMINDS_SUBSTRATE_PROBE_SKIP` set while the option is OFF is a `FATAL_ERROR` (a stale
  skip must not silently do nothing). `AMINDS_SUBSTRATE_PROBE=ON` with `AMINDS_BOARD_HASH=ON`
  is a `FATAL_ERROR` (the hash image's capture is parsed by a tool, ADR-0070; probe lines
  would corrupt it).
- ON: `string(APPEND _img_cfg " substrate-probe=on")`, and `" skip=<tokens joined by ,>"`
  when tokens are set — **above** the freeze at `:260` (the warning at `:242-248`).
- ON: `target_sources(aminds_rpi4_boot PRIVATE substrate_probe.c)`, after `add_executable`.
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
| `id` | `midr=0x<16> mpidr=0x<16> cntfrq=<d>` |
| `el2` | `sctlr=0x<16> hcr=0x<16> cptr=0x<8> actlr=0x<16> cpacr_el1=0x<8>` |
| `cache` | `clidr=0x<16> l1d=0x<8> l1i=0x<8> l2=0x<8> kib=<d>/<d>/<d> cbar=0x<16>` |
| `spin` | `d8=0x<16> e0=0x<16> e8=0x<16> f0=0x<16>` |
| `mem` | `mem <3 hex digits>: <8 words of 8 hex digits>` — sixteen lines, `000`, `020`, … `1E0` |
| marker | `reading <REGISTER> - the output stops here if the read trapped (R-PROBE-TRAP)` for B1; `reading <GICD|GICC> at 0x<8> - the output stops here if the window did not answer` for B2 |
| B1 result | `cpuectlr=0x<16>`, `cpuactlr=0x<16>`, `l2ctlr=0x<8>` |
| B2 result | `gicd: ctlr=0x<8> typer=0x<8> iidr=0x<8>`; `gicc: ctlr=0x<8> pmr=0x<8> iidr=0x<8>` |
| `skipped` | `skipped: <NAME> (build option)` |
| `done` | `done` |

`kib` is `(NumSets+1) × (Associativity+1) × 64 ÷ 1024` from each `CCSIDR_EL1` (`NumSets` =
bits [27:13], `Associativity` = bits [12:3]; G0 §2 V10).

### 3.2 An example — a PREDICTION, not an output

Every value below is a prediction with the basis G0 §2 gives; the sitting replaces them.

```
=== Aminds IMAGE: r0534-probe [layout=default kickstart=no music=on stages=off disk=Wb13_1.adf substrate-probe=on] ===
[SUBSTRATE] R0534 probe: core 0, entry EL=2, read-only
[SUBSTRATE] id: midr=0x00000000410FD083 mpidr=0x0000000080000000 cntfrq=54000000
[SUBSTRATE] el2: sctlr=0x0000000030C50830 hcr=0x0000000000000000 cptr=0x000033FF actlr=0x0000000000000000 cpacr_el1=0x00000000
[SUBSTRATE] cache: clidr=0x000000000A200023 l1d=0x701FE00A l1i=0x201FE012 l2=0x707FE07A kib=32/48/1024 cbar=0x00000004C0040000
[SUBSTRATE] spin: d8=0x0000000000000000 e0=0x0000000000000000 e8=0x0000000000000000 f0=0x0000000000000000
[SUBSTRATE] mem 000: <8 words>        … sixteen lines to  mem 1E0:
[SUBSTRATE] reading CPUECTLR_EL1 - the output stops here if the read trapped (R-PROBE-TRAP)
[SUBSTRATE] cpuectlr=0x0000000000000040
[SUBSTRATE] reading CPUACTLR_EL1 - …
[SUBSTRATE] cpuactlr=0x0000000000000000
[SUBSTRATE] reading L2CTLR_EL1 - …
[SUBSTRATE] l2ctlr=0x03000022
[SUBSTRATE] reading GICD at 0xFF841000 - the output stops here if the window did not answer
[SUBSTRATE] gicd: ctlr=0x00000001 typer=0x00000466 iidr=0x0200143B
[SUBSTRATE] reading GICC at 0xFF842000 - …
[SUBSTRATE] gicc: ctlr=<recorded> pmr=<recorded> iidr=0x0202143B
[SUBSTRATE] done

=== Aminds IMAGE: r0534-probe [ … ] ===
=== Aminds R0374 - Target Configuration ===
[BOOT] 1-2 entry reached, .bss cleared; firmware entry EL=2, running at EL1
…
```

(`l2ctlr=0x03000022` is `[25:24]` = `0b11` plus the stub's `orr 0x22` on a zero reset; the
reset value of the other bits was not read in the excerpt, so this one is the most
speculative of the list.) The size of the whole probe output is ≈ 2.2 KB: ≈ 0.2 s at
115,200 baud.

### 3.3 The post-probe boot

After `done` the capture continues with `kernel_main`'s own banner (the second `=== Aminds
IMAGE:` line) and `[BOOT] 1-2 … 8`, then `*** R0374 PASS`. That the lines after the probe are
those of an image without it is the sitting's evidence for I5 (§7 pass rule S2).

### 3.4 The comparison tool for the dump (Gate 3 builds it, outside `src/`)

`releases/R0534_Substrate_Probe/tests/host/compare_stub_dump.py` (run with `python3 -I`) reads
the capture's sixteen `mem` lines, a reader-fetched `armstub8.S` (verified at R33's pin by
`verify_stub_fragments.sh`), builds the three variants with `stub_build_recipe.sh`'s recipe in
a scratch directory, and prints for each build the number of words that differ outside
`0xF0`–`0xFF` and the offset of the first difference, plus the four patched words `0xF0–0xFC`
as read. It stores no stub byte in the repository and decodes no non-matching dump (G0 §6,
Q3). **Verdict words:** `MATCH armstub8-gic` / `MATCH armstub8` / `MATCH armstub8-gic-highperi`
(zero words differ) or `NO MATCH` (every build differs).

---

## 4. When something goes wrong

| outcome | what the capture shows | meaning | action |
|---|---|---|---|
| complete | ends `done`, then the normal boot | all values read | classify per §5 |
| hang at a B1 marker | last line `reading CPUECTLR_EL1 …` (or the next two) | the read trapped to EL3 or was gated: **R-PROBE-TRAP**; the stub hypothesis is wrong for this card | power-cycle; rebuild with `-DAMINDS_SUBSTRATE_PROBE_SKIP="cpuectlr"` (or the named token) and sit again; the values printed before the hang are valid |
| hang at a B2 marker | last line `reading GICD …` / `GICC …` | the window did not answer: the GIC is not enabled or not at this address | rebuild with `gicd`/`gicc` skipped |
| output stops after the banner | no `begin` line | a defect in the probe path itself (stack, `.bss`, UART) | not a hardware finding: Gate 4 defect; the host test and the disassembly check are what should have caught it |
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
| V5 `hcr_el2` | bits [14] TWE = 0, [27] TGE = 0, [4] IMO = 0 | WFE at EL1 does not trap (R0536's idle), physical IRQs at EL1 stay at EL1 (R0539). If TWE or TGE or IMO = 1: R0535's secondary EL2 path clears it (it writes `HCR_EL2` anyway); no design change |
| V6 `cptr_el2` | `0x000033FF` | TFP = 0: no EL2 trap on FP from EL1. TFP = 1: R0535 clears it (planned explicit) |
| V7 `actlr_el2` | bit 1 = 0 | EL1 code (the kernel) cannot touch `CPUECTLR_EL1`; R0535's SMPEN handling stays on the EL2 path. Bits 0, 4, 5, 6 likewise for `CPUACTLR`, `L2CTLR`, `L2ECTLR`, `L2ACTLR` |
| V8 `cpacr_el1` | `FPEN` = `0b00` (`0x0`) | FP/SIMD traps at EL1 until R0535's `CPACR_EL1` write on every core (Q3, Francesco's yes). `0b11`: already open; R0535 writes it anyway |
| V9 `clidr` | `0x0A200023` | two cache levels, L1 split, L2 unified — `mmu.c`'s set/way loop (`:147-187`) covers both. Different: the loop is re-read |
| V10 `l1d`/`l1i`/`l2` | each equals a row of Table 4-37 | L2 size known (R-SMP-L2 closed). A 1 MiB L2 is smaller than `sizeof(am_machine_t)` = 1,486,032 B (`main.c:220`; ratio 1.42): R0536/R0538's contention `C` is then DRAM-bound, not L2-bound. ≥ 2 MiB: the machine fits. A value matching no row: the TRM table is not this silicon's |
| V11 `cbar` | informational | no decision rests on it; `0x4C0040000` would match S4 §6.5.1's GIC base |
| V12 `spin` | all zero | no core has been released; the table is where S3 says (with V12b). A non-zero word: something already wrote an entry — **stop**, find out what before R0535 writes |
| V12b dump | `MATCH armstub8-gic` | **R-SMP-STUB "which stub" is observed**: the open source is the code that runs; the park/release protocol still needs a released core (R0535). `MATCH armstub8`: the stub sets up no GIC — R0539's Group-1 premise (R33 §2.6) fails. `MATCH …highperi`: the GIC is at `0x4C0041000` and the peripheral window differs. `NO MATCH`: **R-PROBE-DISASM** (Q3); R0535's Gate 0 may not rely on S3 |
| V13 `cpuectlr` | `0x40` | **fingerprint 2**; SMPEN set; the prefetch distances are `0b00` (Q7: now measurable against `0x1B00000040`). Bit 6 clear: core 0 runs its caches without SMPEN; R0535 sets it on every secondary before its MMU (EL2 path). A reset-valued prefetch field with bit 6 set: someone else wrote it; Q7 moot |
| V14 `cpuactlr` | bit 7 = 0 | WFE waits (R0536's idle is valid). Bit 7 = 1: WFE is a NOP — R0536 spins, and R33 §4.2's heat mitigation changes |
| V15 `l2ctlr` | `[25:24]` = `0b11` | four processors present. `[2:0]` = `0b010` with `[5]` = 1: **fingerprint 3**, the stub's L2 latency write. Others: recorded |
| V16 `0xF8`/`0xFC` | non-zero / `0x00080000` | the firmware's own entry word equals the image's link address: **R-SMP-LOADADDR** has an observation; S7's `0x200000` is not what this boot does |
| V17 `gicd ctlr` | bit 0 = 1 | the distributor forwards Group 1 (the secondaries' setup took effect). 0: R0539 enables it from the Non-secure copy, if the architecture lets it — a Gate 0 question there |
| V18 `gicd typer` | `0x…0466` | 224 interrupt IDs, 4 CPU interfaces, Security Extensions present: R33 §2.6's Secure-only Group-1 argument stands. SecurityExtn = 0 would void that table |
| V19 `gicd iidr`, V22 `gicc iidr` | `0x0200143B`, `0x0202143B` | S2a's r0p1 is the GIC on the silicon (R-SMP-GICREV closed). A different `Revision` field: re-pin S2a at R0539's Gate 0 |
| V20 `gicc ctlr`, V21 `gicc pmr` | recorded | the Non-secure views of the stub's `0x1e7` and `0xff` (R33 §2.6); R0539 reads them against S2b |

**Sitting-level pass (S1–S3):** **S1** the capture is *complete*, or ends at exactly one
marker and the skip-token rebuild completes (the values then come from two captures); **S2**
after `done` the boot reaches `*** R0374 PASS` with the same `[BOOT]` lines as any plain
image (I5); **S3** every row above is classified, or explicitly left open with a reason.

---

## 6. Host-side validation (Gate 3 builds, Gate 4 runs)

### 6.1 I1 — shipped images byte-identical

`tests/host/offbuild_identity.sh`: *before* any edit (Gate 3's first step) build, with
`AMINDS_IMAGE_NAME=r0534-identity` and one fixed build directory name, the plain
configuration and — where the ROM is present on the machine — the Kickstart bench
configuration, and record `sha256sum` of each `kernel8.img` and `.elf` in
`tests/host/baseline_hashes.txt`. After the edits rebuild both and require equality. Also
require that the OFF configure's generated build files contain no `substrate_probe`
(R7). (R0448 asserts the flat image is deterministic; R0460's layout work depends on it.)

### 6.2 The structural check, `tests/check_substrate_probe.sh`

Source-level, comments stripped as `check_pmu_confinement.sh` does. Rules, each a `[PASS]`/
`[FAIL]` line:

- **R1** `substrate_probe.c`/`.h` include only `<stdint.h>`, `<stddef.h>`, `"uart0.h"`,
  `"substrate_probe.h"`; the text `aminds/` occurs nowhere.
- **R2** every `__asm__` template is one of: `mrs %0, <name>` with `<name>` in the §2.3
  list, `msr csselr_el1, %0`, `isb`, `ldr %w0, [%1]`, `ldr %0, [%1]`.
- **R3** none of `sev`, `wfe`, `wfi`, `dc `, `ic `, `tlbi`, `dsb`, `dmb`, `hvc`, `smc`,
  `svc`, `eret`, `str`, `stp`, `msr` (other than R2's) appears; **R3b** the word `volatile`
  occurs only as `__asm__ volatile` (so no C store or load through a pointer can exist).
- **R4** the only `SP_GIC*` macros are the six of §2.3, with those values; the GIC bases
  are the only `0xFF8…` literals.
- **R5** in the function that issues each Class B read, the statements before it contain a
  call to the marker printer and to `uart0_tx_flush`, in that order, and no other read in
  between.
- **R6** `boot.S` with `AMINDS_SUBSTRATE_PROBE` undefined, preprocessed (`cc -E -P`), is
  identical to the baseline recorded at Gate 3's start; with it defined it contains
  `bl substrate_probe` exactly once and no `msr`/`mrs` the baseline lacks.
- **R7** the OFF configure's generated build files do not name `substrate_probe.c`.
- **R8** `CMakeLists.txt` refuses (greps for `FATAL_ERROR` beside) `SKIP` without the option
  and the option with `AMINDS_BOARD_HASH`.
- **R9** (optional argument: a probe ELF) `objdump -d --disassemble=substrate_probe` shows no
  `msr` other than `csselr_el1`, no `str`/`stp` other than `sp`-relative, no `sev wfe wfi dc
  ic tlbi dsb hvc smc svc eret`, and contains exactly four `mrs` of the Class B encodings
  when no skip token is set (three when… i.e. one per un-skipped B1 register).

### 6.3 The unit test, `tests/host/test_substrate_probe.c`

Compiled with the host `cc`, `-DSP_HOST_SEAM`, including `substrate_probe.c`, with fakes for
`uart0_init/putc/puts/tx_flush`, `sp_rd_sysreg`, `sp_wr_csselr`, `sp_rd32/64`, and a clock.
A canned register file holds §3.2's predictions. Cases:

- **T1** the output equals a golden text (`tests/host/golden_probe_output.txt`, the §3.2
  prediction) character for character, grammar of §3.1.
- **T2** the event log shows, before each Class B read, the marker `puts` and a `tx_flush`,
  in that order, with nothing between the flush and the read.
- **T3** compiled once per skip token: the read callback is never called for that register,
  the `skipped:` line is printed, every other line is unchanged; compiled with all five:
  no Class B read at all.
- **T4** `entry_el = 1`: no `SP_SCTLR_EL2`, `SP_HCR_EL2`, `SP_CPTR_EL2`, `SP_ACTLR_EL2`,
  `SP_CPUECTLR`, `SP_CPUACTLR`, `SP_L2CTLR` read; the two "not read" lines appear.
- **T5** the only write is `sp_wr_csselr`, called four times: `0`, `1`, `2`, then the value
  that was read at the start (the restore).
- **T6** the set of memory addresses read is exactly `{0x000, 0x004, … 0x1FC}` as 32-bit and
  `{0xD8, 0xE0, 0xE8, 0xF0}` as 64-bit — nothing outside `[0, 0x200)`.
- **T7** the set of GIC addresses read is exactly `{0xFF841000, 0xFF841004, 0xFF841008,
  0xFF842000, 0xFF842004, 0xFF8420FC}`.
- **T8** hex width and case: a register of `0x1` prints `0x0000000000000001`; a 32-bit one
  `0x00000001`; digits `A–F` uppercase.
- **T9** after the last flush, the fake clock advances ≥ 20 ms (`freq/50` ticks) before the
  function returns; with `CNTFRQ = 0` the 54 MHz default is used.
- **T10** `kib` arithmetic on the three Table 4-37 encodings: 32, 48, 1024.

### 6.4 The existing checks

- `tools/check_rpi4_boot_image.sh`: passes on the OFF image (unchanged result, 40/0 as
  recorded at R0497's freeze) **and** on a probe image (the floating-point scan, `.bss` size
  and alignment, `_stack_top`, libc resolution, undefined symbols, entry `0x80000`).
- `tools/check_rpi4_driver_syntax.sh` gains two passes over `substrate_probe.c`
  (`-fsyntax-only -ffreestanding -mgeneral-regs-only -Wall -Wextra -Werror`, with
  `AMINDS_IMAGE_NAME`/`_CONFIG` defined as `main.c`'s pass does): once with no skip token,
  once with all five.
- `tests/check_pmu_confinement.sh`: unchanged and passing — the probe's registers share no
  name with its pattern (`mdcr_el2` and the PMU set).
- The host `verify` ends `rc 0`.

### 6.5 No machine-visible change — shown, not asserted

The probe is HAL-only and OFF by default. The evidence is structural: **(a)** I1 (the
shipped bytes are identical); **(b)** the set of files the release changes, intersected with
the files the host libraries and tests compile — `src/machine/`, `src/hal/*.c` outside
`rpi4/`, `include/aminds/`, `tests/` other than the new check — is empty
(`tests/host/untouched_set.sh`, from `git diff --name-only` against `cc2dae65`); **(c)**
`reference/` untouched (`check_reference_frozen.sh`); **(d)** the host `verify` passes. The
Perceptual Oracle at ε = 0 and the barrier-hash comparison are **not rerun**: the milestone's
rule ("where it touches what the machine computes", `SMP_SUBSTRATE_MILESTONE_STATE.md`)
is not engaged, and Manifest §15.7/§23.3 ("The machine must remain deterministic with or
without diagnostic tools enabled.") is met by absence in the shipped image. Gate 4 states
this and cites (a)–(d).

### 6.6 Mutants — the checks must fail on each

`tests/host/mutate_*.sh` (R0532's pattern: copy to a scratch directory, apply the change,
run the check, require a non-zero exit, restore):

| mutant | change | caught by |
|---|---|---|
| M1 | add `msr hcr_el2, x0` inside the probe | R2, R3, R9 |
| M2 | add a `sev` | R3, R9 |
| M3 | replace the `spin` read by a C store `*(volatile uint32_t *)0xE0 = 1u` | R3b, R2 |
| M4 | add `SP_GICC_IAR 0x00C` and read it | R4, T7 |
| M5 | delete the `uart0_tx_flush()` before the `CPUECTLR_EL1` read | R5, T2 |
| M6 | make the `bl substrate_probe` in `boot.S` unconditional | R6, I1's identity script |
| M7 | ignore `AM_SP_SKIP_GICD` (drop the `#ifndef`) | T3 |
| M8 | `#include "aminds/am_machine.h"` | R1 |
| M9 | `SP_DUMP_BYTES 0x240` | T6 |
| M10 | remove the 20 ms wait | T9 |
| M11 | print `0x%x` lowercase / short | T8, T1 |
| M12 | read `CSSELR` without restoring it | T5 |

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
R0460's logs have). (4) Send the capture. (5) Only on a hang:
power-cycle and repeat with the skip-token image named in the §4 table, capture
`02-probe-skip.log`.

**Expected.** §3.2's shape; the values are the session's to classify (§5). The sitting does
not decide whether the values are "good": it records them.

**Pass rule.** S1, S2, S3 of §5. The release does not wait for any particular value: a
`NO MATCH` dump, a hang at a marker, a bit-6-clear `CPUECTLR` are *results*, each with its
register row (G0 §11) and its consequence for R0535 (§5).

**What the sitting must not be read as.** It is not the validation of the park-and-release
protocol (no core is released; ADR-0073's "Park-and-release protocol confirmed on silicon"
stays R0535's), nor a benchmark (Q1 of the release document).

---

## 8. Acceptance (Gate 4)

| id | criterion | evidence |
|---|---|---|
| A1 | I1: OFF images byte-identical (plain, and Kickstart bench if the ROM is present) | `offbuild_identity.sh`, hashes |
| A2 | `check_substrate_probe.sh` R1–R9 pass; all twelve mutants fail it or the unit test | their logs |
| A3 | `test_substrate_probe.c` T1–T10 pass | its log |
| A4 | `check_rpi4_boot_image.sh` passes on OFF and probe images; `check_rpi4_driver_syntax.sh` and `check_pmu_confinement.sh` pass | `verify` logs |
| A5 | host `verify` rc 0; `untouched_set.sh` empty intersection; `check_reference_frozen.sh` passes | logs |
| A6 | the probe ELF's disassembly satisfies R9 | log |
| A7 | the sitting: S1, S2, S3 | `tests/target/` captures; `docs/gate4_board_sitting.md` (Gate 4 writes it with the run sheet) |
| A8 | G0 §11's register rows updated in `SMP_SUBSTRATE_MILESTONE_STATE.md` at the freeze | the freeze commit |

## 9. Out of scope

Releasing a core; a stack, vector or `VBAR_*` write; `CPACR_EL1`/`CPTR_EL2` writes (R0535); the
firmware revision (R-PROBE-FWREV); `L2ECTLR_EL1`/`L2ACTLR_EL1` (R-PROBE-L2CTL); the interrupt
controller beyond six ID/control words (R0539); decoding a non-matching dump (R-PROBE-DISASM,
Q3); a benchmark (Q1); an ADR (G0 §8).
