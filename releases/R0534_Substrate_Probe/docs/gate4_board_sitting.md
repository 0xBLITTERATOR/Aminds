# R0534 - Gate 4: the board sitting (2026-10-09)

**Model in force: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`; the Gate Model Policy default; no escalation, no fallback observed). Gate 4 (the board reading), 2026-10-09. Authority: `specs/substrate_probe.md` revision 2 (`51b94769`) section 5 (pass rule per value), 5.1 (the stub hypothesis), 7 (the sitting), 8 (A1, A7, A9). The sitting was Francesco's alone (`NEXT_BENCH_SITTING.md` section 00000000000; "Fatto, log salvato"); nothing was run on the board by the session. Local commits only; nothing pushed, nothing tagged.

## 1. The capture

| | |
|---|---|
| image | `r0534-probe`, `build-r0534-probe-rpi4/kernel8.img`, 615,372 bytes, sha256 `e08a98500468d5b3ff29bbcf2bce59b610f566c4fa605508511f3dfd77f09314` (Gate 3 notes); banner in the capture: `r0534-probe [layout=default kickstart=no music=on stages=off substrate-probe=on disk=Wb13_1.adf]` |
| tree | commit `5fc74ce9` (implementation), specification revision 2 |
| sitting | Francesco, physical Raspberry Pi 4 Model B Rev 1.5, 2026-10-09, cold start, picocom at 115200 8N1; card: no `armstub*.bin`, `start4.elf` dated 2026-06-18, the repository's `config.txt` |
| original | `logs/r0534_P1.log` (git-ignored), sha256 `19711e27beca3e23d23e435119c023e7d97e061e460c27acf19ae8cdced8bde7`, 168 lines |
| committed copy | `tests/target/01-probe.log`: the original with a provenance header, carriage returns and two NUL bytes (at the start of the stream, before the first banner) removed; the body is identical to the original after that removal (checked with `diff`) |

**Grammar check (spec 7 step 3, A9), run before the copy was committed:** `bash tests/host/check_log_grammar.sh logs/r0534_P1.log` (the tool strips `\r` itself) printed
`[PASS] 42 probe line(s) in the grammar; 15 dig line(s); no mem line; no dump-shaped line; complete`, rc 0. The same check on the committed copy printed the same line. The committed log holds, of the closed firmware and the stub, only the words `0xD8`-`0xFF` (the approved range) and fifteen FNV-1a 64 digests (invariant I7).

**Sitting-level pass.**

- **S1 (complete):** met. The capture ends `done`; no marker was the last line, so no skip-token rebuild was needed and there is no `02-probe-skip.log`.
- **S2 (I5, the boot after the probe is the boot of a plain image):** met. After `done` the second banner `=== Aminds IMAGE: r0534-probe ...` and `=== Aminds R0374 - Target Configuration ===` follow, then `[BOOT] 1-2 ... 8` (line 85-91 of the committed copy: `firmware entry EL=2, running at EL1`, MMU and caches enabled, `am_machine_init`, `am_memory_load_rom`, `am_machine_reset` all `AM_OK`) and `*** R0374 PASS` (line 93). The rest of the capture is the default image's own R-PO run; no `fail`, `exception`, `abort`, `fault` or `panic` appears in it, and every line carrying `bad_sync` reads `bad_sync=0  bad_frame=0`.
- **S3 (every row classified):** met below (section 3).

## 2. The comparison with the pinned stub (spec 3.4)

`armstub8.S` was fetched into a new empty directory under the scratchpad from `https://raw.githubusercontent.com/raspberrypi/tools/439b6198a9b340de5998dd14a26a0d9d38a6bcac/armstubs/armstub8.S`; its sha256 is `a8b323ec705e12d4dbfe8140cc935e30c6028f927a732c7d32928a9a57ccc09a`, R0533's pin (the tool refuses any other). The fetched copy, the three builds and the scratch scripts are outside the tree and were deleted (the builds right after use; the fetched copy at the end of this Gate).

`python3 -I tests/host/compare_stub_dump.py tests/target/01-probe.log <armstub8.S> --toolchain <aarch64-none-elf bin>` printed:

```
capture: 15 of 15 dig lines; spin present; fw present
armstub8                 256 bytes: defines  7 windows,  1 equal to the board's, first difference at window 000; d8/e0/e8 equal to the build's: True/True/True -> not equal
armstub8-gic             512 bytes: defines 15 windows, 10 equal to the board's, first difference at window 020; d8/e0/e8 equal to the build's: True/True/True -> not equal
armstub8-gic-highperi    512 bytes: defines 15 windows,  9 equal to the board's, first difference at window 020; d8/e0/e8 equal to the build's: True/True/True -> not equal
reported, never compared: f0=0x0000000000000000; f8=0x2EFF1E00 fc=0x00080000
VERDICT: NO MATCH
```

**Verdict: NO MATCH.** No stub byte of the board was decoded; Q3 and Q4 were not exercised and nothing from the firmware was acquired.

**Which windows agree** (a scratch script outside the tree, importing the tool's functions, printing only equal/not-equal per window; it prints no byte and decodes nothing; the tool itself reports counts only, and the per-window map is what the count means):

| build | equal windows | different windows |
|---|---|---|
| `armstub8` (plain, 7 defined) | `0C0` | `000 020 040 060 080 0A0` |
| `armstub8-gic` (15 defined) | `000 0C0 100 120 140 160 180 1A0 1C0 1E0` | **`020 040 060 080 0A0`** |
| `armstub8-gic-highperi` (15 defined) | `000 0C0 100 120 160 180 1A0 1C0 1E0` | `020 040 060 080 0A0 140` |

Facts about the board's digests: windows `0C0` (24 bytes), `160`, `180`, `1A0`, `1C0` and `1E0` (32 bytes each) carry the digest of an all-zero window (FNV-1a of 32 zero bytes is `0x0C8210784D8AF5A5`, of 24 zero bytes `0x81D23FD7003C2305`; both computed by the tool's own function), so six of the ten agreeing windows agree on padding. The four that agree on content are `000` and `100`, `120`, `140`.

Facts about the **pinned build** (a build of the pin, not the board; `nm` on the GIC variant): `_start` 0x00, `in_el2` 0x68, `secondary_spin` 0x78, `primary_cpu` 0x8C, `boot_kernel` 0x94, `spin_cpu0` 0xD8, `setup_gic` 0x100. So the window `000` holds the start (including the `L2CTLR_EL1` read-modify-write at `armstub8.S:105-108`); windows `100`-`140` hold `setup_gic` and its literal (`:214-234`); and the **five windows that differ, `020`-`0BF`, are the span of the pinned build from the `CNTFRQ_EL0` write to the end of `boot_kernel` and the literal pool**, which includes the `CPTR_EL3`/`SCR_EL3`/`ACTLR_EL3`/`CPUECTLR_EL1`/`SCTLR_EL2` writes, the `eret`, `in_el2`, **and the secondary core's `wfe` / load / `cbz` spin loop** (`:155-161`).

**What the verdict means and does not.** The board runs a stub of the same family as the pin: its first 32 bytes and its GIC-setup block equal the `-DGIC=1 -DBCM2711=1` build's (the standard peripheral window, not the high-peripheral one: window `140` separates the two builds), and every register effect the pin's source produces is present (section 4). The code between them is not the pin's. The spec warns (V12b) that equality was *expected* and that a NO MATCH "may equally mean the firmware's built-in stub is a different revision of the source than the pin"; that is the leading explanation here, **not a finding**: the board's bytes in that span were not decoded and the revision of the firmware (`start4.elf` 2026-06-18 is a date, not a revision) was not read. A revision that adds or changes instructions in `020`-`0BF` would move everything after it inside that span and leave `000` and `100`-`15F` untouched, which is the pattern seen; so would a change of one constant in the literal pool. The comparison cannot tell these apart.

## 3. The values, decoded and graded

Grades: **A** as predicted; **B** matches the pass rule but differs from the written prediction; **C** a surprise the pass rule had no row for (recorded as is). "Source" is the document the decode rests on (excerpts in `docs/sources/`); S1 = A72 TRM r0p3 (100095_0003_06), S2a = GIC-400 TRM DDI 0471B, S2b = GICv2 IHI 0048B.b, S3 = the pinned `armstub8.S` (hypothesis-grade), S4 = BCM2711 peripherals.

| id | raw | decode | source | grade | consequence (R0535 unless stated) |
|---|---|---|---|---|---|
| V1 entry EL | `EL=2` | core 0 enters `boot.S` at EL2 (seen already at R0460) | `boot.S`; `begin` line, `tests/target/01-probe.log:40` | A | the secondary EL2 path of R33 section 2.1 is the right shape |
| V2 `midr` | `0x00000000410FD083` | implementer 0x41 (Arm), variant 0, architecture 0xF, part 0xD08 (Cortex-A72), revision 3: **r0p3** | S1 Table 4-16 | A | S1 (r0p3) is the manual for core 0's silicon |
| V3 `mpidr` | `0x0000000080000000` | bit 31 RES1, U (bit 30) 0, Aff2:Aff1:Aff0 = 0:0:0 | S1 Table 4-17 | A | core 0 of cluster 0; core numbers are `Aff0` |
| V3b `cntfrq` | 54,000,000 | the stub's `OSC_FREQ` for `BCM2711` (`armstub8.S:54`, written at `:112`) | S3 | A | the timer frequency is the firmware's, not R0535's to set |
| V4 `sctlr_el2` | `0x30C50830` | = the pin's constant (`armstub8.S:140-141`); the TRM reset is `0x30C50838` | S1 Table 4-3; S3 | A | **fingerprint 1 present**: an EL3 stage that writes `SCTLR_EL2` as the stub does ran. MMU and caches off at EL2 |
| V5 `hcr_el2` | `0x0000000000000000` | TWE 0, TGE 0, IMO 0, RW 0 (reset) | S1 section 4.3.34 | A | `boot.S` ORs `RW` and keeps the rest: nothing is constrained. `WFE` at EL1 does not trap to EL2 and physical IRQs reach EL1 (when unmasked) |
| V7 `actlr_el2` | `0x0000000000000000` | bits 0, 1, 4, 5, 6 all 0 | S1 section 4.3.33 | A | EL1 code **cannot** touch `CPUACTLR`, `CPUECTLR`, `L2CTLR`, `L2ECTLR`, `L2ACTLR`: SMPEN on a secondary is written from the EL2 path |
| V9 `clidr` | `0x000000000A200023` | Ctype1 `011` (split I/D), Ctype2 `100` (unified), LoUIS 1, LoC 2, LoUU 1 | S1 Table 4-38 | A | `mmu.c`'s set/way loop covers both levels, unchanged |
| V10 `l1d` | `0x701FE00A` | NumSets 0x0FF (256), associativity field 1 (2-way), 64-byte lines, WB/RA/WA: **32 KiB** | S1 Table 4-36/4-37 | A | - |
| V10 `l1i` | `0x201FE012` | 256 sets, field 2 (3-way): **48 KiB** | idem | A | - |
| V10 `l2` | `0x707FE07A` | NumSets 0x3FF (1,024), field 0xF (16-way): **1 MiB** | idem | A | **R-SMP-L2 closed: 1 MiB**, the 1024 KB row of Table 4-37. It is smaller than `sizeof(am_machine_t)` = 1,486,032 B (`main.c:220`; ratio 1.42); the spec's V10 caution stands: nothing is concluded about the working set or where the contention `C` lies, that is R0536's measurement |
| V11 `cbar` | `0x00000000FF840000` | PERIPHBASE[43:18]; the GIC-400 block in Low Peripheral mode (S4 section 6.5.1, `0xff840000`), GICD at +0x1000, GICC at +0x2000 | S1 section 4.3.70; S2a Table 3-1; S4 | **B** | the spec's note (`0x4C0040000` would match) predicted the High-Peripheral base; the board is in the low mode, which is what `mmu.c` maps (Device block `0xFF800000`) and what the probe's GIC reads answered at. Informational |
| V12 `spin` | `d8 e0 e8 f0` all `0x0000000000000000` | no word of the spin table is non-zero. `f0` zero: the firmware reads the stub magic and clears the next 8 bytes (`armstub8.S:190-192`) | S3 | A | nothing has been released; the table sits where the pin puts it **only if the stub is the pin's**, which section 2 does not establish. The zero words alone do not prove parked cores: that is R0535's sitting |
| V12b digests | NO MATCH (section 2) | 10 of 15 windows equal the `-DGIC -DBCM2711` build, 6 of them zero padding; the differing 5 span `0x20`-`0xBF` | S3 (build) | **C** | **mixed**, see 5; R-PROBE-DISASM and R-PROBE-FWREV fire |
| V13 `cpuectlr` | `0x0000000000000040` | SMPEN (bit 6) = 1; every other bit 0, in particular the prefetch distances (reset `0x0000001B00000000`) are zero | S1 section 4.3.67, Table 4-15; S3 `:130-131` | A | **fingerprint 2 present.** R-SMP-PREFETCH's *state*: core 0 runs with zeroed prefetch fields, not the reset's; Q7's measurement is a separate act. An EL2 read of this register did not trap |
| V14 `cpuactlr` | `0x0000000000000000` | bit 7 = 0 | S1 section 4.3.66 | A | `WFE` waits (R0536's idle is valid); no write by the stub |
| V15 `l2ctlr` | `0x0000000003002422` | [25:24] = `11`: **four processors**; [2:0] = `010` and [5] = 1: data RAM latency 3 cycles, setup 1 cycle (the stub's `orr 0x22`, `armstub8.S:105-108`); also [13] = 1 (arbitration slice present), [11:10] = `01` (one data RAM slice), [12] = 0, [9] = 0, [8:6] = 0 (tag RAM at reset), [31]/[23]/[22] = 0 (no ECC) | S1 Table 4-69 | **B** | **fingerprint 3 present.** The spec's example `0x03000022` was marked "most speculative": it omitted the read-only slice bits 13 and 10, which are silicon facts. No code depends on them |
| V16 `fw` | `f8=0x2EFF1E00` `fc=0x00080000` | `fc` = the image's link address (`0x80000`); `f8` non-zero (a 32-bit address below 1 GiB) | S3 `:201-208` | A | **R-SMP-LOADADDR: an observation.** The firmware's entry word is `0x80000`, not S7's `0x200000`, on this card |
| V17 `gicd ctlr` | `0x00000001` | EnableGrp1 (non-secure view) | S2b section 4.3.1 | A | the Distributor forwards Group 1. In the pin only a **secondary** core writes `3` to `GICD_CTLR` (the primary branches over it, `armstub8.S:216-221`), so a non-zero value suggests that at least one secondary ran the stub's GIC setup [inference, not an observation of those cores] |
| V18 `gicd typer` | `0x0000FC67` | ITLinesNumber = 7 (up to 256 interrupt IDs); CPUNumber = 3 (**four** CPU interfaces); SecurityExtn = 1; LSPI = 31 | S2b Table 4-6 | **B** | the spec predicted `0x466` (ITLines 6, 224 IDs, from S4's `NUM_SPIS=192`). **The board reports one more 32-ID group**; why (a rounded-up register file or more SPIs than S4 states) is not settled by the excerpts held. Effects: SecurityExtn = 1 keeps R33 section 2.6's Secure-only Group 1 argument; all **eight** `IGROUPR`/enable registers are implemented, which is what the pin's `IT_NR 8` loop writes (`:87, :229`), so R0539 must not assume the eighth is RAZ/WI as R33 section 2.6 did. LSPI 31: configuration lockdown is possible; nothing here depends on it |
| V19 `gicd iidr` | `0x0200143B` | Implementer 0x43B (Arm), variant 0, revision 1, product 0x02 | S2a section 1.6; S2b Table 4-7 | A | **R-SMP-GICREV closed: GIC-400 r0p1**, S2a is the manual |
| V22 `gicc iidr` | `0x0202143B` | architecture version 2 (GICv2), revision 1, Arm | S2b Table 4-48 | A | idem |
| V20 `gicc ctlr` | `0x00000061` | bits 0, 5, 6 set. Non-secure view of the stub's `0x1E7` (`armstub8.S:224-225`); the bit names are from the GICv2 non-secure `GICC_CTLR` layout (EnableGrp1, FIQBypDisGrp1, IRQBypDisGrp1), a table the excerpts held do not reproduce | S2b section 4.4.1 (banking only) | A | R0539's Gate 0 reads the non-secure bit table against this |
| V21 `gicc pmr` | `0x000000F0` | the non-secure view of the stub's `0xFF` (`:226-227`) | S2b section 4.4.2 | **B** | the held excerpt says a non-secure read returns `0x00` when a Secure write put a value in the upper half of the range; the board returned `0xF0`. Either the GIC-400's implemented priority bits move the rule, or the value is not the stub's `0xFF`. Not needed by R0535; **R0539's Gate 0 reads S2b page 4-81 and the GIC-400 priority width before it relies on the mask** |
| V6 `cptr_el2` | `0x000033FF` | TFP (bit 10) = 0; the remaining set bits are the RES1 bits of the reset value | S1 Table 4-13; S3 `:119` | A | **the B3 read was not trapped.** FP/SIMD is not trapped to EL2; R0535 writes TFP = 0 anyway (R33 Q3) |
| V8 `cpacr_el1` | `0x00000000` | FPEN = `0b00` | S1 section 4.3.32 | A | **FP/SIMD traps at EL1 and EL0 until `CPACR_EL1.FPEN` is set on every core**; R0535 sets `FPEN = 0b11` on every core before any FP/SIMD use (R33 Q3, Francesco's yes; `-mgeneral-regs-only` stays). The read was not trapped, so `CPTR_EL3.TCPAC` is 0 on core 0 (the control covers all accesses to the register, DDI 0487 D24.2.38) |

Unread or not applicable: nothing in the 22 rows was left unread; `CurrentEL` is the argument `boot.S` passes (V1). No value fell outside the grammar; V16's two fallback branches (`fc` = `0x200000` / other) did not occur.

## 4. The five fingerprints

| fingerprint | observed | the stub-hypothesis reading |
|---|---|---|
| V4 `SCTLR_EL2` | `0x30C50830` | present |
| V12b digests | NO MATCH; 10 of 15 equal the GIC build (4 content windows, 6 padding) | **absent as to bytes**, near the pin as to family |
| V13 `CPUECTLR_EL1` | bit 6 set, prefetch field `0b00` | present |
| V15 `L2CTLR_EL1` | [5] = 1, [2:0] = `010` | present |
| V17 `GICD_CTLR` bit 0 | 1 | present (consistent, not required) |

Further observations consistent with the pin and not required by 5.1: `CNTFRQ_EL0` 54 MHz (`:54, :112`); `CBAR_EL1` in the standard peripheral window; EL2 reads of `CPUECTLR`, `CPUACTLR` and `L2CTLR` completed (the TRM's access table gates them on `ACTLR_EL3` bits, S1 `a72_trm_r0p3_cpuactlr_accessibility.txt`, and the pin writes `ACTLR_EL3` at `:127`); `f0` cleared (`:190-192`).

## 5. The stub-hypothesis outcome (spec 5.1): **MIXED**

The hypothesis is "the built-in stub is `armstub8.S` at the pin, built with the GIC". The table's rows: *supported* needs a MATCH, which did not occur; *refuted* needs no register effect, but all three (V4, V13, V15) are present. The case listed under *mixed*, **"`NO MATCH` with all three register fingerprints present (a stub that does what S3 does but is not its bytes: R-PROBE-DISASM, and the pin may have drifted)"**, is the one observed.

In plain terms: **the firmware's stub does what the pin's source does to core 0's registers and to the GIC; its bytes agree with the pin at the start and at the GIC setup and disagree over `0x20`-`0xBF`.** Under 5.1's rule R0535's Gate 0 **treats every S3 fact it has not itself observed as unknown and may not rely on the spin-table layout, or on the `secondary_spin` loop, without a released core.** The loop in the pin sits in the differing span, so "the cores wait on `[0xD8 + 8 * n]` with `WFE`" is a hypothesis about the firmware's code that this sitting neither confirms nor contradicts.

## 6. Register changes (A8)

Rows are R0533 section "Register" and R0534 `docs/gate0_research.md` section 11. The updated text is carried in `SMP_SUBSTRATE_MILESTONE_STATE.md` ("SMP Substrate's own register").

| row | outcome |
|---|---|
| **R-SMP-GICREV** | **CLOSED**: GIC-400 r0p1 (`GICD_IIDR` `0x0200143B`, `GICC_IIDR` `0x0202143B`); S2a is the manual |
| **R-SMP-L2** | **CLOSED**: 1 MiB, 16-way, 64-byte lines (`CCSIDR_EL1` `0x707FE07A`); L1D 32 KiB 2-way, L1I 48 KiB 3-way |
| **R-SMP-PREFETCH** | **state settled**: `CPUECTLR_EL1` = `0x40`, the prefetch fields are zero on core 0. The row's remaining item is Q7's measurement ("misurare prima"), which this release does not make; it stays Francesco's, to be scheduled by R0535's/R0536's Gate 0 |
| **R-SMP-LOADADDR** | **observation recorded**: the firmware's entry word is `0x00080000` on this card (`start4.elf` 2026-06-18); S7's `0x200000` is not what this boot does. Trigger retained: a firmware change on the card |
| **R-SMP-STUB** | **updated, stays OPEN**: core 0's state is **mixed** (section 5). The second half, "Park-and-release protocol confirmed on silicon", is R0535's (the release that first releases a core); **ADR-0073's register row of that name stays R0535's** |
| **R-PROBE-TRAP** | **no hang** at any B1 marker: EL2 reads of `CBAR_EL1`, `CPUECTLR_EL1`, `CPUACTLR_EL1` and `L2CTLR_EL1` succeeded on core 0. Settled for reads on this card; **writes were not tried** (R0535's Gate 0 owns them) |
| **R-PROBE-TCPAC** | **no hang** at either B3 marker: `CPTR_EL2` and `CPACR_EL1` read at EL2 untrapped, so `CPTR_EL3.TCPAC` = 0 on core 0 (the control traps reads and writes alike, DDI 0487 D24.2.38). Settled for core 0; cores 1-3 are unobserved until released (R0535's Gate 0 and sitting) |
| **R-PROBE-ABORT** | **not triggered**: both GIC windows answered with the MMU off. The question "external abort or bus stall for a window that does not answer" was not exercised and stays a design input of R0535's vectors |
| **R-PROBE-DISASM** | **FIRED**: NO MATCH. Owner Francesco (Q3, Q4); see section 8 |
| **R-PROBE-FWREV** | **FIRED** (trigger: any NO MATCH): the firmware revision is the open variable behind the NO MATCH. Owner R0535's Gate 0 |
| R-PROBE-FRAGMENT | unchanged (R0535's Gate 2) |
| R-PROBE-L2CTL | unchanged (`L2ECTLR_EL1`, `L2ACTLR_EL1` not read) |
| R-SMP-DDI0487 | unchanged (R0535's Gate 0) |

## 7. Consequences for R0535 (spec 5)

1. **EL2 path.** Entry is at EL2 (V1) with `HCR_EL2` = 0 (V5): the shape of R33 section 2.1 stands; `ACTLR_EL2` = 0 (V7) means `CPUECTLR`/`L2CTLR` can only be written from EL2 (or after EL2 sets the bits).
2. **FP/SIMD.** `CPACR_EL1.FPEN` = 0 on core 0 (V8): R0535 must set `FPEN = 0b11` on every core; `CPTR_EL2.TFP` is already 0 (V6).
3. **SMPEN and prefetch.** Core 0 has SMPEN set and zeroed prefetch fields (V13). Whether the secondaries, which ran the stub on their own, show the same value is unobserved; R0535's Gate 0 decides whether a secondary writes `0x40` (identical to core 0) or ORs SMPEN into what it finds. Q7's measurement remains separate.
4. **The firmware's stub is not the pin's bytes (section 5).** The park and release protocol, the layout of the spin table, and what a woken secondary receives in its registers are hypotheses; R0535's Gate 0 reads them from its own sitting (a released core), not from `armstub8.S`. The words at `0xD8`-`0xF0` are zero and no core has been released.
5. **The GIC.** r0p1 (closed), four CPU interfaces, Security Extensions, **256 IDs** (V18): R0539's Group-1 enable assumes the eight `IGROUPR` registers; the non-secure `GICC_PMR` read (`0xF0`) and the `GICC_CTLR` view (`0x61`) are to be read against S2b by R0539's Gate 0.
6. **TCPAC and the implementation-defined reads/writes.** On core 0 neither trap fired (reads); R0535's Gate 0 still owns the writes (`CPACR_EL1`, `CPTR_EL2`, `CPUECTLR_EL1`) and the secondaries.
7. **Memory.** The L2 is 1 MiB (V10): R0536's contention question is sharper than assumed (the machine struct is 1.42 times the L2), not decided.
8. **Load address.** The firmware enters at `0x80000` (V16): `link.ld` needs no change; R0535's secondaries enter their own code, which is not the firmware's `kernel_entry32`.

## 8. A question for Francesco (Q3 and Q4 were "if it happens"; it happened)

The digests matched no open-source build of the pin. Per his answers ("Q3 se succede, Q4 no per ora") the session asks again before acquiring, storing or decoding any closed byte, and **has done none of that**. The options, none taken:

- **(a) Nothing more now.** Section 5's *mixed* rule already makes R0535's Gate 0 independent of the stub's bytes: it reads the park-and-release behaviour from its own released core. This costs nothing and is the session's recommendation.
- **(b) A second open pin.** Compare against other revisions of `armstub8.S` in `raspberrypi/tools` (open source, not firmware bytes). That needs a decision on a second pin under ADR-0073 item 3 and a re-run of the same tool; it can tell "newer source" from "something else" without touching a closed byte.
- **(c) Q4, the raw bytes** of `0x000`-`0x0D7` and `0x100`-`0x1FF` from the board, kept outside the tree. The most informative and the most costly; only if (a) proves insufficient at R0535's Gate 0.

## 9. A1: which sitting benchmarked a tree whose source equals HEAD's

The shipped image configurations are byte-identical to the previous tree by hash (Gate 3 notes: plain and Kickstart bench, OFF, same image name; R0534's `offbuild_identity.sh`), and the other configurations are covered by the preprocessed `boot.S` (R6) and the generated build files (R7), not by hash.

**The last benchmark sitting on a tree whose `src` and `include` equal HEAD's (apart from R0534's OFF-gated additions) is R0532's A2 sitting, 2026-10-08 evening** (`releases/R0532_Window_Copy/docs/gate4_board_sitting_a2.md`, Parts 1, 2 and 4 valid; K = `r0532-bench`, commit **`16ffce03`**, 891,996 bytes, sha256 `4ab0bb435b1649e3...`; K-hash `r0532-hash`, `id=16ffce03f0f80c75...`, and its repeat S3c, `PASS over 4092 fields`).

Evidence, run now:

- `git diff --stat 16ffce03 8bb73946 -- src include tools third_party CMakeLists.txt` is **empty** (0 lines): from the K tree to R0534's base, nothing that builds the Pi image changed.
- `git diff --stat 16ffce03 HEAD -- src include` is **4 files, 726 insertions, 0 deletions**: `src/hal/rpi4/CMakeLists.txt` (+66), `boot.S` (+21), `substrate_probe.c` (+621), `substrate_probe.h` (+18), all added by `5fc74ce9` and all inert with `AMINDS_SUBSTRATE_PROBE` OFF (the `boot.S` block is `#ifdef`; the unit is compiled only when the option is ON). `git log 16ffce03..HEAD -- src include` lists that one commit.
- The K image carries another image name than an OFF build of HEAD would, so the identity is by tree and by Gate 3's hashes at equal names, not byte equality of the K file itself (spec 6.1).

Q1's reading ("the OFF builds are identical to HEAD by hash and the probe has its own sitting") therefore holds as: the performance evidence for HEAD's shipped bytes is R0532's A2 sitting, and the probe sitting is this document.

## 10. Acceptance (spec 8)

| id | state | evidence |
|---|---|---|
| A1 | met | Gate 3 hashes (plain and Kickstart bench), section 9 |
| A2 | met | Gate 3: structural check 19 rules, 0 failed; 24/24 mutants killed (`docs/gate3_implementation_notes.md`) |
| A3 | met | Gate 3: unit test T1-T12, 273 checks, 0 failed |
| A4 | met | Gate 3: boot-image check 40/0 on the OFF plain, OFF Kickstart and probe images |
| A5 | met | Gate 3: host `verify` 31,232/0; `untouched_set.sh` empty; `check_reference_frozen.sh` passes |
| A6 | met | Gate 3: R9a-d on the probe image's object |
| A7 | met | S1, S2, S3 (section 1); the stub-hypothesis outcome, **mixed** (section 5); `tests/target/01-probe.log` |
| A8 | met at the freeze | register rows in `SMP_SUBSTRATE_MILESTONE_STATE.md`; "no new ADR" with Q2's answer and the ADR-0008 annotation |
| A9 | met | `check_log_grammar.sh` PASS on the committed capture; the comparison output recorded above as counts and a verdict word; the capture holds no stub or firmware byte beyond the approved words |

## 11. Findings

- **F1. ADR-0057 D2.5's promised annotation of ADR-0008 is not in `docs/adr/0008-*.md`.** ADR-0057 says "ADR-0008 is annotated in place at Gate 3" (`docs/adr/0057-image-layout-policy.md:156`); R0460's Gate 2 attempt 3 confirmed, at that time, that no mention existed "yet" (`gate2_review_attempt3.md:105`); today `grep -n "0057\|D2.5\|MDCR" docs/adr/0008-*.md` finds nothing. R0534's annotation follows the existing blockquote style of the file's "Future Implications" (ADR-0044 and ADR-0046 annotations); the missing D2.5 annotation is **not** added here (a different release's, a different amendment), and is recorded for Francesco.
- **F2. Three predictions in the spec's example were wrong** (V11 `cbar`, V15 `l2ctlr` bits, V18 `typer`); none is a hardware defect, each was labelled a prediction. They are graded B above.
- **F3. The probe image printed its banner twice, as designed**, and ran the default image's R-PO instrument after `R0374 PASS` (the probe image is the plain image with the probe ON; the shipped default runs it). That run is not a benchmark and is not used.
