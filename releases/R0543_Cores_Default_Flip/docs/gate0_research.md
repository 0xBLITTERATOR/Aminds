# R0543 Gate 0 research - the cores default flip

**Model and effort, stated as the settings show them** (CLAUDE.md, No Magic): this Gate was written on **Sonnet 5.5** (`claude-sonnet-5-5`), the Gate 0 default, as the invoking session set it. `.claude/settings.json` carries no model pin and no `effortLevel`; `~/.claude/settings.json` carries `modelSettings` for `claude-opus-5-5` only (`effortLevel: high`), none for Sonnet. The effort in force for this session is therefore **not configured by any file I can read** and I do not claim one. No fallback was observed.

**Date** 2026-10-13. **Base** `main` at `1ae48e01` (R0542 FROZEN, merged; `AMINDS_SMP_CORES` OFF by default). **What this document is:** research only. No `src/`, `include/`, `tests/`, `tools/`, `CMakeLists.txt`, `reference/`, Manifest or Roadmap change; nothing committed, pushed or tagged; nothing run on the board. Everything that was built or run was built or run **in a scratch directory outside the work tree** (`/home/francesco/projects/r0543-g0-scratch/`, deleted at the end): git clones of `1ae48e01`, with one prototype edit of `src/hal/rpi4/CMakeLists.txt` in the clones. The prototype edits are kept as evidence (`docs/sources/p_flip_naive.patch`, `p_flip_computed.patch`); they are not proposals of code, they are what the measurements were made on.

Grades: **[read]** a passage quoted and grepped (`docs/sources/verify_quotes.sh`); **[measured]** a number from a command I ran, whose output is in `docs/sources/`; **[inferred]** my conclusion from [read]/[measured]; **[unverified]** stated as such. Citation form: "S5" = DDI 0487 Issue M.d, "S1" = Cortex-A72 TRM r0p3 (R0533/R0536 excerpts, read in place).

## 0. The short version

1. The flip is **one line of CMake plus its consequences**, but the line cannot be `option(... ON)`. A plain ON default makes **10 of 22 configurations that configure today stop at configure** (the plain image, every `-DAMINDS_SMP=OFF` image, the barrier and fault-test images, the engine profile, the pin layout, `AMINDS_VSYNC_ALIGN`) and breaks 7 frozen checks (G0 2.1, 7.1). A **computed default** (ON only for the exact shipped configuration) changes exactly one of the eight identity images, `ks`, which becomes image C byte for byte, and leaves the other seven byte-identical to R0541's baseline (G0 2.2) [measured].
2. **Image C has never booted on the board, but its code has**: the lock, the worker's step and run, the spin, the hand-over and the neutral wrapper compile to the same instructions as in the H image of sitting (b) (and, except the K instrument's own wrapper, in K of sitting (c)) (G0 3.4) [measured].
3. **Image C prints no `cores:` block** (ADR-0081 CE (ii): H, W and K only; `guest.c`: "H, W and K, never image C"). The sitting cannot read `fqw`, `ww` or `T_P` from a C capture. What C shows is `smp-cores=on` in the banner, the compact `[SMP]` line, and ` smp=3/3 wk=<w1>/2/1` with `w1` rising by 74-79 thousand a window in K's captures against a constant 3 in today's image (G0 3.3) [measured].
4. **A board-vs-host hash check for C is not needed** and would need a new instrument; the cheap and C-specific equivalent exists: the status line's machine-state fields (`frame pc dmacon bplcon0 color00 dsk chng gen`) are identical at every `t` between **today's board image and the K/W cores images** on the captures we already hold (41/41, 41/41, 37/37, 12/12 windows), and between the Reference image and today's image on Workbench (41/41) (G0 4.3) [measured].
5. **R-FQ-BOARD cannot be closed on the C image** (no `cores:` block to read `fqw` in), and **a run-B ROM cannot be booted by any image at all today**: `CMakeLists.txt` refuses any ROM whose sha256 is not Kickstart 1.3 rev 34.5's (G0 5.1) [read]. The honest routes are an argued closure with a trigger-only row (recommended), or a new instrument (G0 5.3).
6. **R-CORES-ONVIEW**: the checks' "OFF view" is a *source* view (AM_CORES undefined) and stays true for the host machine and every OFF-built image; what stops being true is the prose "every default image's configuration". Three ways to fix it; the recommended one adds a **C-view row (7d)** that makes the shipped inventory exact instead of the union (G0 6).
7. **Escalation: none.** Sonnet for Gates 0-5; Fable only for a named Gate 4 finding (rule 13, bullet 2) (G0 9).
8. **Recommended scope**: the computed default and its refusals' texts left intact, the declared-hunk chain extended, the boot-image check's `.bss` bound amended, row (7d), one new rule script, one new image-build script, an ADR-0082, and one sitting (six benchmark boots, two Workbench write-test boots). Nothing about the Reference speedup, the GIC, `src/machine`, `main.c`, `guest.c` (G0 8).

## 1. Protocol applied (GATE0_RESEARCH_PROTOCOL: completeness; source weighting)

**Family A - completeness.** The searches run, and what each returned:

| search | where | result |
|---|---|---|
| every file naming `AMINDS_SMP_CORES` | `tests tools src releases/R0541*/tests releases/R0542*/tests CMakeLists.txt NEXT_BENCH_SITTING.md` | `tests/check_smp_release.sh`, `check_smp_flip.sh`, `check_board_hash.sh`; `src/hal/rpi4/{main.c, smp_layout.h, CMakeLists.txt, board_hash.h, board_cores.c, smp_entry.S, smp_den_ctx.h, link.ld, mmu.h, board_cores.h, smp_den_worker.S}`; R0542's `build_bench_images.sh`, `check_cores_options.sh`, two declared patches (all read) |
| every script that configures `src/hal/rpi4` | `tests tools releases/*/tests CMakeLists.txt` | R0531, R0532, R0534, R0535, R0536, R0537 (`offbuild_identity.sh`, `mutate_*.sh`), R0539, R0540, R0541, R0542 build/identity/options scripts, `tests/check_smp_flip.sh`; run or read as in G0 7 |
| every register row whose trigger names the default, the flip, "shipped", "closing" | the state file, lines 136-340 | R-CORES-DEFAULT, R-FQ-BOARD, R-CORES-ONVIEW, R-FLIP-DECL, R-FLIP-L1D, R-QUEUE-WAIT-READING, R-WORKER-DEADLINE, R-Q3-RETURN, R-CORES-RMW, R-SMP-MAPCOUPLE, R-UART-RX-DAMAGE, R-PROBE-FWREV (G0 7) |
| the frozen checks, run against the prototype | `tests/check_smp_flip.sh`, `check_smp_release.sh`, `check_smp_barrier.sh`, `check_substrate_probe.sh`, `check_board_hash.sh`, `check_component_observation.sh`, `check_cores_structure.sh`, `releases/R0542*/tests/host/check_cores_options.sh`, `tools/check_rpi4_boot_image.sh`, `tests/check_den_worker.sh`, `check_cores_board_structure.sh`, R0541's `offbuild_identity.sh check` | `docs/sources/p_checks.out`, `identity_computed_default.out` |
| every capture the project holds of the cores images and of the pre-cores shipped image | `releases/R0539*/tests/target`, `R0540*/tests/target`, `R0542*/tests/target/sitting_{b1,b2,c}` | read by script (G0 3.3, 4.3) |

**Not read, with reason:** the Cortex-A72 TRM PDF (not on this machine; only the repository's excerpts are available - I cite those and say so); DDI 0487 beyond the two passages in G0 3 (this release states no new hardware mechanism); ADR-0079, 0080 and 0081 in full (read at the sections named; their rows and annotations in the state file read in full).

**Family B - weighting.** Hardware facts: S5 and S1 outrank everything (Authorized Technical Ground Truth, Manifest 4.3.1). Project measurements (R0540, R0542 Gate 4) are weighted as *measurements of this board with the firmware Francesco stated*, never as architecture. My own scratch builds are weighted as *host-side evidence about the build system and the machine code*, never as board evidence. The Manifest's priority order (7.3): Historical Fidelity and Architectural Correctness over Performance; above all, scanline determinism (4.4).

## 2. What the flip is, exactly

### 2.1 The one line, and why it cannot be a plain ON default

`src/hal/rpi4/CMakeLists.txt:274` is `option(AMINDS_SMP_CORES ... OFF)` [read]. Thirteen refusals (ADR-0081 D6.2) sit below it; the first, eighth, second, third, fifth, twelfth and thirteenth fire on inputs that *used to configure*. I ran a **configure-only matrix of 22 configurations** on three trees: the unmodified clone (`p_matrix_base.out`), the clone with the line changed to `ON` (`p_matrix_naive.out`), and the clone with a computed default (`p_matrix_computed.out`) [measured].

| | configure refused | cores ON |
|---|---|---|
| unmodified `1ae48e01` | 5: `hash-default`, `probe-default`, `engprof-ks`, `K` without cores, `W` without cores (all by design) | 2 (H, K, explicit) |
| **plain ON default** | **12**: the same 5 and **10 new** (`plain`, `hash-SMPOFF`, `probe-SMPOFF`, `off-plain`, `off-ks`, `k-bar`, `k-fault`, `engprof`, `layout-pin`, `vsync-align`); `hash-default` stops being refused and silently becomes image H | 10 |
| **computed default** (below) | **5, the same 5** | 7 rows: `ks` (twice: one row passes `-DAMINDS_LINE_PROFILE`, an option deleted at R0541 that CMake ignores), the three bench variants (`AMINDS_NO_MUSIC`, `AMINDS_BRINGUP_STAGES`, `AMINDS_VSYNC_PROBE=ON`), H and K |

Every `-DAMINDS_SMP=OFF` recipe of R0539 (hash, probe, the pre-flip images), the plain image (no ROM: `AMINDS_SMP_CORES=ON needs AMINDS_KICKSTART_ROM`, refusal (8)) and the research images would need a new flag in a plain ON flip. **That is not the flip Francesco asked for** ("accendi i core di default" is about the shipped image), and R0539's own rule applied here gives the same answer: it kept hash/probe built with an explicit `-DAMINDS_SMP=OFF` and refused otherwise (ADR-0078 D2), which is cheap because those recipes already said so; here the recipes say nothing about cores, and nothing says they should.

### 2.2 The computed default (prototype)

```cmake
set(_cores_default OFF)
if(AMINDS_SMP AND AMINDS_KICKSTART_ROM AND NOT AMINDS_SMP_BARRIER AND NOT AMINDS_SMP_FAULT_TEST AND NOT AMINDS_SUBSTRATE_PROBE
   AND NOT AMINDS_ENGINE_PROFILE AND AMINDS_LAYOUT STREQUAL "default" AND NOT AMINDS_VSYNC_ALIGN
   AND NOT AMINDS_BOARD_HASH AND NOT AMINDS_CORES_K AND NOT AMINDS_CORES_FORCE_WAIT)
    set(_cores_default ON)
endif()
option(AMINDS_SMP_CORES "..." ${_cores_default})
```

Its principle: **the default is ON only for the exact shipped configuration** (the Kickstart image, the substrate on, no research or instrument option set). Everything that is refused today for a reason is still refused for that reason; everything that configures today still configures to the same image. Not a design decision of mine: the principle is R0535's ("a combination nobody sits is not offered") and R0539's (hash/probe stay out) applied once.

**Measured consequences of this form** (prototype, scratch):

- R0541's `offbuild_identity.sh check` on the prototype: **plain, hash, probe, off-plain, off-ks, k-bar, k-fault are byte-identical to the recorded baseline** (kernel8.img and ELF); `ks` differs, as it must: 913,140 -> 919,784 bytes, ELF 1,054,128 -> 1,061,800 (`identity_computed_default.out`) [measured].
- **The shipped default is image C**: `ks` at the prototype's default equals `ks` at HEAD with an explicit `-DAMINDS_SMP_CORES=ON` (kernel8.img and ELF `cmp` identical), and equals the pre-flip `ks` only when `-DAMINDS_SMP_CORES=OFF` is typed (identical to HEAD's `ks`) (`image_facts.out`) [measured]. So **the "S" arm of a before/after benchmark is exactly "the flip commit with `-DAMINDS_SMP_CORES=OFF`"**, the same property R0539 used (its V6).
- Frozen checks run on the prototype (`p_checks.out`): `check_smp_release` 30/0, `check_board_hash` 13/0, `check_component_observation` 19/0, `check_substrate_probe` 19/0, `check_cores_structure` 10/0, `check_cores_options.sh` 21/0 **unchanged**; `check_smp_flip` F3 and `check_smp_barrier` B11 fail (the declared-hunk chain, G0 7.1); the boot-image check fails on the `.bss` bound (G0 2.3). With the plain ON default instead: `check_smp_flip` F1, F3, F8; `check_smp_release` R18; `check_substrate_probe` R7; `check_smp_barrier` B11, B13; `check_cores_options` (6), (11) and the default-plain case all fail [measured].

**Open inside the form** (Q1): the three bench variants (`AMINDS_NO_MUSIC`, `AMINDS_BRINGUP_STAGES`, `AMINDS_VSYNC_PROBE=ON`) configure and build with cores (I built all three: 919,784, 944,224 and 919,848 bytes) but **nobody has sat them with cores**; the prototype leaves them following the default. [measured; the question is a judgement]

**The stale-cache trap, measured.** CMake caches an option on its first configure. In the prototype a directory first configured *without* the ROM and then given `-DAMINDS_KICKSTART_ROM=...` **stays OFF** (`R0542 cores: OFF` on the second configure) [measured]. R0539 met the same trap for `AMINDS_SMP` and wrote the rule: fresh named directories, the configure line and the banner token as witnesses (ADR-0078 D1.4) [read]. The computed default has one more way to meet it (the ROM), so the same rule applies: the configure line `R0542 cores: ON` and the banner token ` smp-cores=on` are the witnesses. An AUTO tri-state that is recomputed at every configure would remove the trap and add a new value to an option three ratified messages and a frozen check type as ON/OFF (Q2).

### 2.3 What changes in the shipped image C [measured, scratch builds at HEAD, same image and diskette name]

| | today's `ks` | image C | |
|---|---|---|---|
| `kernel8.img` | 913,188 | 919,832 | +6,644 (matches R0542's recorded C, 919,832) |
| `.text` | 911,350 | 917,985 | +6,635 |
| `.bss` (`size`) | 5,498,560 | 9,073,344 | +3,574,784: the machine with the record pool and ring (ADR-0081 D6.5: `am_machine_t` 5,060,736 bytes) |
| `.bss` (`check_rpi4_boot_image.sh`, `__bss_end - __bss_start`) | 5,498,776 | **9,075,112** | the check passes 41 rules for `ks`; for C it **fails** one: `.bss is 9075112 bytes - expected roughly 1.4 MiB`, because the rule's upper bound is `< 8388608` [read: `tools/check_rpi4_boot_image.sh`; measured] |
| banner | `[layout=default kickstart=yes music=on stages=off smp=on disk=...]` | the same with ` smp-cores=on` after ` smp=on` | |
| exclusive-pair instructions in the ELF | 0 | 5 (the lock's `ldaxr`/`stxr` pair and `dw_loop`'s one `ldaxr`, W9 rule 7) | `check_den_worker.sh` kind C: 9 rules PASS on this ELF |
| `__aarch64_*` helper symbols | 0 | 0 | |
| `wfe` instructions | | 7 (C, H and K alike) | |

**`-mno-outline-atomics` image-wide.** The flip puts `add_compile_options(-mno-outline-atomics)` and the link option into the shipped image [read]. **Measured: today's `ks` built with the flag on every compile and on the link line is byte-identical to today's `ks`** (`image_facts.out`): the image has no atomic instruction for the flag to change. So the flag moves nothing in the non-cores code; the only code it shapes is the lock. On this core the inline form is the only form there can be: `ID_AA64ISAR0_EL1` bits [63:20] are "Reserved, RES0." (S1 Table 4-34), so the Atomic field [23:20] reads 0b0000 = "No Atomic instructions implemented." (S5 D24.2.83), and the field is "not permitted" from Armv8.1 (S5) [read; inferred: the A72 is Armv8.0]. R0536 reached the same reading; its silicon read of the register is the open R-BAR-ISAR, not this release's.

**What C prints and does not print.**

- Boot: `=== Aminds IMAGE: <name> [... smp=on smp-cores=on disk=...] ===` and **the same single compact line** as today, `[SMP] cores 1-3 arrived 3/3 hyp=ABC fp=ok join=ok stk=ok core0-fp=ok arr_us=a/b/c`. A successful cores start prints **nothing** (the only strings are the failure lines `[R0542 KS] [FAIL] am_machine_cores_start` and `FATAL cores-stall wait=...`, `board_cores.c:64`, `guest.c:938`) [read].
- Status line: today's, with `wk=` changed (below). **No `cores:` block**: it is inside `#if defined(AM_CORES_FRAME_HASH) || defined(AM_CORES_SWITCH)` (`guest.c`), "H, W and K, never image C" [read]. So `fqw`, `ww`, `wws`, `mw`, `pend`, `stkhw` and the K lines `[CK]` are **invisible in the shipped image**.
- **The witness that the worker runs** is `wk`. In today's image every status line reads `smp=3/3 wk=3/2/1` (37 and 41 lines, R0539's captures) [measured]. In K's captures core 1's wake counter rises by **74,116 to 78,876 a window** on *Capricorn One* (both boots) and 12,494 to 78,292 on *State of the Art*, while cores 2 and 3 stay at `2/1` on every line of all three captures (`wk=77318/2/1` at `t=5`) [measured]. `smp_den_worker` increments the same `SMP_L_WAKES` word as the idle loop (`smp_den_worker.S:52-54`) [read].

### 2.4 What stays OFF

With the computed default of 2.2, and by the same reasons as R0539's D1.2/D2 [read]:

| image / option | default after the flip | why |
|---|---|---|
| plain image (no ROM) | OFF | the cores schedule is driven only in the Kickstart stage (refusal (8)) |
| every `-DAMINDS_SMP=OFF` image | OFF | cores need the substrate (refusal (1)); the pre-flip images stay reproducible |
| board hash image `-DAMINDS_BOARD_HASH=ON` | OFF, **refused as today** ("build the hash image with `-DAMINDS_SMP=OFF`... or give `-DAMINDS_SMP_CORES=ON`") | H/W keep being built with the explicit option, as sitting (b) built them |
| substrate probe, `AMINDS_SMP_BARRIER`, `AMINDS_SMP_FAULT_TEST`, `AMINDS_ENGINE_PROFILE` | OFF | their own refusals and the reasons ADR-0075/76/78 gave |
| `AMINDS_CORES_K`, `AMINDS_CORES_FORCE_WAIT` | OFF; refused without an explicit `-DAMINDS_SMP_CORES=ON` | instruments of sittings (c) and (b) |
| `AMINDS_LAYOUT` other than `default`, `AMINDS_VSYNC_ALIGN=ON` | OFF | refusals (12), (13): the layout lottery and a deferred flip in an image whose class timing is the thing sat |
| host build (`AM_CORES` undefined) | unchanged | the flip is a board option; the host's default machine is the Reference-equivalent one and the CS7 identity is about it |

## 3. Where the shipped image's code has already been sat

### 3.1 The coverage argument (what the flip adds that no sitting has seen)

| piece of image C | sat in | evidence |
|---|---|---|
| the machine with cores, `am_machine_cores_start`, the worker, the lock, wake and waits | H (3,155 and 3,168 fields compared), W (3,141 and 3,146), K (three captures) | R0542 Gate 4 |
| Denise's rows equal the host's | H and W: 12,610 `[BF]` lines equal, epsilon = 0 | R0542 Gate 4 2.2 |
| the tripwire: `T_P` 77,609-80,625 <= 96,450, `throttled` 0, worst replay 0.052-0.077 ms | K, eight *Capricorn One* windows | R0542 Gate 4 3.1-3.2 |
| the **presentation window** declared and the real framebuffer sink, with cores | K (declares the window and presents) | captures; **no pixel check of any cores image** (H/W declare no window, ADR-0081 D8.3, R-BF-WINDOW) |
| the **full-queue wait at depth 256** | nothing; W at depth 32 only | R-FQ-BOARD |
| *Workbench 1.3* and disk writes with cores | nothing | R0543 |
| the image **as linked** (C's own layout) | nothing | R0543 |

### 3.2 Image C versus the sat images (measured)

`docs/sources/code_identity.sh` disassembles C, H and K **built from the same tree** (HEAD, same configure line but the options) and compares, per function, the text with addresses removed and every `<sym+offset>` reduced to its symbol, **immediates kept** (`code_identity.out`) [measured]:

| function | C vs H | C vs K |
|---|---|---|
| `am_lock_take`, `am_lock_try` | identical | identical |
| `am_cores_worker_step`, `am_cores_worker_run` | identical | identical |
| `cores_spin`, `bus_den_hand_over` | identical | identical |
| `smp_den_worker` (the assembly entry), `smp_den_worker_main` (the neutral wrapper) | identical | differ: K calls its instrumented wrapper (161 lines); `smp_den_worker` differs by one `add` page offset of an `adrp` pair (`#0x2c0` against `#0xec0`) |
| `den_take_merge_body` | identical | differs by one `add` page offset (`#0xf80` against `#0x200`): data placement, not code |

Exclusive-pair instructions: 5 in each of the three; `wfe`: 7 in each. **So the cores code that C runs is the code H sat, to the instruction, and the code K sat apart from K's own wrapper.** What is new in C is the *link* (layout, hence the layout lottery R0460 measured at about 6.3 % between images of one source) and the *combination* with the real window. Both are what the benchmark sitting measures. [measured; inferred: "H sat" means the H boots ran this code, the H boots being built at `63fee210` and the A1 W at `869a9fe7`, not at HEAD - this document compares HEAD builds with each other, not with those images' bytes. R0542's A1 changed only W's depth.]

### 3.3 The witnesses a C capture holds (for the validity rules, G0 4.2)

`smp-cores=on` in the banner and nothing of `cores-k`, `cores-fw`, `cores-depth`, `board-hash`, `smp-bar`, `smp-fault-test`; exactly one compact `[SMP]` line ending `core0-fp=ok`; ` smp=3/3` on every status line; `wk=w1/2/1` with `w1` rising by at least 1,000 a window after `t=30` (observed minimum in K: 12,494; today's image: 0); no `WARNING`, no `FATAL`, no `[FAIL]`. [measured for the K and S values; the 1,000 is a proposal, Q6]

## 4. The sitting

### 4.1 What the sitting is for

Roadmap v2.1 `:302`: "every step passes the Reference build's host verification and a board benchmark before it ships"; ADR-0079 D2.11: the default is flipped "with Francesco's decision and the Roadmap's 'board benchmark before it ships'" [read]. The Oracle half (host, epsilon = 0 on the three titles with cores ON) is R0541's, re-run at Gate 4 by `oracle_cores.sh` on the flip commit (cheap; not a sitting). The board half is this sitting. **Unlike R0539's, whose question was "does the idle substrate cost anything?", this sitting's question is "does the shipped image now do what K measured, and nothing worse?"**: the expected outcome is a *gain*, and R0539's two-sided tier-1 rule (`|dR| <= 1.0` and `|dC| <= 2.0`) would read a gain as tier 2 ("outside tier 1 ... favourable", to Francesco) [read: ADR-0078 D6.5]. The rule must be one-sided in the adverse direction and carry a declared *prediction* (4.4).

### 4.2 Validity (before any tier is read)

Modelled on ADR-0078 D6.6 (R0539's V1-V6) and on R0542's grammar discipline:

- **V1** each capture is complete to its stop time and passes a grammar checker (a C-kind grammar: R0539's G6 line, the cores banner tokens, status lines without a `cores:` block). Capture damage is an *invalid boot*, repeated (R0532's lesson).
- **V2** each F capture: banner ` smp-cores=on` and no research token; exactly one compact `[SMP]` line with `core0-fp=ok`; ` smp=3/3` on every status line; `wk` as in 3.3; **no `WARNING`, no `FATAL`, no `[R0542 KS] [FAIL]`**. A hang, a `FATAL`, a `WARNING` or a missing `core0-fp=ok` is **a STOP with a finding, never a repeat**; a `FATAL cores-stall` on a legal program also fires R-Q3-RETURN (it returns the question of Q3 to Francesco; state file, [read]: "a `FATAL` on a legal program in R0541's host proof or in any sitting (a stop, not a repeat)").
- **V3** each S capture: no `smp-cores` token, no `cores:` block, `wk=3/2/1` constant.
- **V4** `throttled=0x00000000` on every status line of all captures (non-deterministic by nature: a violation is an invalid boot, repeated).
- **V5** firmware: Francesco's statement (`start4.elf` of 2026-06-18, no `armstub*.bin`), as in R0539/R0540/R0542; not checkable from a capture.
- **V6** the two images of a title have equal `disk=` and equal-length names; S equals "the flip commit built with `-DAMINDS_SMP_CORES=OFF`" by hash (measured possible, 2.2).
- **V7 (new) state equality**: at every `t` common to the S and F captures of a title, the machine-state fields of the status line (`frame pc dmacon bplcon0 color00 dsk chng gen`) are identical (4.3).
- **V8 (new) counters of the output**: `dsk_overflows`, `dsk_underruns`, `fifo_empty_drains`, `tx_stalls`, `uart_rx_overruns`, `wt_failures` are not worse in any F window than the same S window; reported otherwise. (The audio and disk-FIFO counters are how a regression in the audio path would show in a capture; no judgement of sound or picture is in a rule.)

### 4.3 Board-vs-board state equality (V7): the evidence that it holds

`docs/sources/state_equality_probe.py` compares two captures window by window [measured, `state_equality_probe.out`]:

| captures | windows in common | identical state fields |
|---|---|---|
| R0539 S vs F (*State of the Art*, both without cores) | 37 | 37 |
| R0539 S vs F (*Capricorn One*) | 41 | 41 |
| R0539 F (no cores) vs R0542 **K** (cores), *Capricorn One*, boots 1 and 2 | 41, 41 | 41, 41 |
| R0539 F vs R0542 K (cores), *State of the Art* | 37 | 37 |
| R0539 F vs R0542 W (cores, depth 32), *State of the Art* | 12 | 12 |
| R0540 F (today's image) vs R0540 R (the **Frozen Reference** image), *Workbench 1.3* | 41 | 41 |
| **[rev 1.1 (R0543 Gate 2 C6 (a)): the datum Gate 0 ran and did not list]** R0540 R (the Frozen Reference image, `logs/r0540_1_r_sota.log`) vs R0540 F (today's image, boot 2, `logs/r0540_2_r_sota.log`), *State of the Art* | 37 | **36** (differs at `t=80` in `color00`, `$0BFA` against `$0EF8`; the other seven fields equal) |

**[rev 1.1]** V7 is therefore exact only between images with the same step structure (ADR-0082 D8): the Reference's loop and the shipped scanline loop sample the machine at different step boundaries. The pairs of S against F, F against K and F against W share one step structure and read equal (41/41, 41/41, 37/37, 12/12). The row above is the one pair of a different structure on *State of the Art*; it does not bear on V7 between S and F, and it is in the record because ADR-0082 D6 makes any V7 difference a STOP with no repeat.

These fields are printed when the emulated clock crosses a 5-second multiple, so they are a function of the emulated machine, not of the wall clock (scanline determinism, Manifest 4.4: "every scanline's published state ... is identical between runs - whatever cores executed the line's processes, in whatever order" [read]). The rule V7 costs nothing in sitting time and **already holds between a pre-cores board image and cores images on two of the three titles**. It includes `dsk=`, `chng` and `gen`: the drive state and the write counter. [measured; the fields are sampled every 5 s, so V7 is far weaker than the hash stream; it is not offered as a replacement of sitting (b), only as the C-specific check.]

### 4.4 The before/after measure

**Arms.** S = the pre-flip default Kickstart image (flip commit, `-DAMINDS_SMP_CORES=OFF`, equal by hash to HEAD's `ks`); F = the flip commit's default Kickstart image (C). Names of equal length (`r0543-bench-s`, `r0543-bench-f`), fresh named directories, built from a clean clone by one committed script (R0542's `build_bench_images.sh` pattern: the identity is the commit's).

**Boots, in R0539's ABBA spirit** (S F F S S F): *State of the Art* S then F (stop `t=180`); *Capricorn One* F then S (`t=205`); *Workbench 1.3* (`Wb13_1.adf`, R0540's) S then F (`t=200`). Six cold boots, hands off. Wall time at `ratio` about 76-93: 3.5 to 4.5 minutes for the slow boots. R-UART-RX-DAMAGE (damage seen at 3.5-4 minutes on `r0532-hash` captures; none on the non-hash captures of R0536, R0537, R0539, R0540, R0542, three K captures intact to 210-220 s) is respected by keeping the same stop times as those sittings; a damaged capture is repeated.

**What K already measured, the prediction to declare beforehand.** R0542's K image measured the cores schedule's own control on *Capricorn One*'s heavy phase: `T_P` 77,609-80,625 and `T_S` 123,636-127,517 cycles a line, so core 0's line falls by about 37 % (80.6 k against 127.3 k); R0540 measured today's image at `T` 126,908 (t=185-195), 123,654 (t=200) and `ratio` 76.5 mean over t=185-200 [read]. The real-time line budget is `T` <= 96,450 (the tripwire's bar = `ratio` 100). **Prediction [inferred]:** F reaches real time (`ratio` 100, paced, `late` near 0) in every window of S's set H where S's ratio is at least about 63 (100 / (127.3 / 80.6) = 63.3), i.e. in every window of the three titles (S's lowest observed: 76 on *Capricorn One*, 80 on *State of the Art*, 89 on *Workbench*). *Workbench* has no K measurement; R0537 put Denise at 40.4 % of its line against 35.7 % on *Capricorn One* (`NEXT_BENCH_SITTING.md`, R0537's reading), so the same order of gain is [inferred], not measured. The prediction rests on K's instrument being the C image's cost model (K = C + the PMU bracket) and on the layout lottery being smaller than the margin: K's highest `T_P` window, 80,625, is 15,825 cycles under the bar; a 6.3 % lottery on 80.6 k is 5.1 k.

**Statistics and tiers (proposal; R0539's machinery, one-sided).** H = the valid windows (`30 <= t <= stop`, `pmu:` present, `throttled` 0) at which S's `ratio` is below 100; blocks as in ADR-0078 D6.4 (runs of 3-5, sliding 5); per unit `dR = median(ratio_F - ratio_S)`, `dC = median(100(cpf_F/cpf_S - 1))`.

- **Tier 1, PASS:** no adverse unit (`dR >= -1.0` and `dC <= +2.0` % in H and every block: R0539's adverse test, kept) **and** the effect is present: in H and every block, median `ratio_F >= 99`. The flip ships; R-CORES-DEFAULT closes.
- **Tier 2, to Francesco, never accepted by the session:** no adverse unit but the effect short of the prediction (a block with median `ratio_F < 99`), or an adverse unit that R0539's coverage band explains by mispredictions (layout signature). He accepts or refuses the default.
- **Tier 3, STOP:** adverse and not covered (F slower than S). The session stops; the finding goes to `gate-deep-investigation` (Fable) for that finding only; the fallback is the default left OFF (the previous image stays on the card); R0543 does not freeze.
- A paced F window (`ratio_F = 100`) cannot show a cycle gain (the governor waits), so `dC` is judged only where F is not paced; the effect clause uses `ratio`.

The numbers 99 and 1,000 (3.3) are mine; they are proposals for Francesco's ratification in the ADR (Q6). The rule script, its `--selftest` and mutants, and a second reader are Gate 3's (R0539's `flip_sitting_rule.py` 53 cases and `mutate_flip.sh` are the model).

### 4.5 *Workbench 1.3*: the desktop and the disk writes

Two different things, both missing for cores:

1. **The desktop benchmark** (above): `Wb13_1.adf`, R0540's baseline (today's image: `ratio` 89-94, median 93; the Reference 100 paced) [read].
2. **The write test**, R0531's: a diskette whose Workbench creates ten folders by itself (`r0531_test.adf`, sha256 `a450c571...`), configured as `wbtest.adf`; boot, hands off, to `t=255 s` (R0531 recorded `gen=26 wt_commits=26 wt_sectors=26 wt_failures=0 wt_long_stops=0`); copy the card's file; power-cycle with the card as left; Workbench must reach the desktop with `gen=0`. R0531's checks: the OFS walker (`tests/host/adf_tools.py walk`: `dirs=33 errors=0 unref=0 bmx=0`, T1-T10 at blocks 1584-1593), the counters, `gen` equal to the host's 26, the second boot at the desktop with `gen=0` and `wt_commits=0` on all lines [read]. This is the test that exercises FatFs sector copies and `am_storage_writeback` on core 0 **while core 1 runs the worker**. By construction the drive and its DMA are in the bus process on core 0 and Denise's replay is on core 1, so the emulated drive timing is the machine's own and the V7 fields (`dsk chng gen`) are the witness; the write itself is host-facing HAL work on core 0 (`wt_max_stop_us`, `wt_long_stops` are recorded, not judged). **No existing capture or test shows these two together.** Two boots of one extra image (the C image with `disk=wbtest.adf`), no S arm needed: the walker and the host's `gen` = 26 are absolute.

### 4.6 A board-vs-host hash check for C

**Recommendation: no.** (i) C and H share the cores code to the instruction (3.2) and H read equal to the host over 12,610 lines (epsilon = 0); (ii) what C adds is the declared window and the real sink, which a hash image cannot carry without a new instrument (H and W declare no window because the exporter hashes whole rows, ADR-0081 D8.3, R-BF-WINDOW) - a window-aware pixel hash of the framebuffer is a new feature, not this release; (iii) V7 is the C-specific equality that costs nothing; (iv) the Oracle at epsilon = 0 with cores ON on the three titles is re-run on the flip commit at Gate 4 (R0541's `oracle_cores.sh`; Manifest 17.8: "No release ships against the acceptance set without it") [read]. The residual, stated: no board check compares C's *pixels* to anything. What Francesco sees on the screen and hears is recorded as his words, not as a rule (as at R0540: that Workbench's desktop appeared "is Francesco's report ... not a thing a capture shows" [read]).

### 4.7 The extra boot nobody asked for

*Bubble Bobble* and *MonkIsla* (both in `~/Amiga_Floppy`) have never run with cores on the board; the flip makes cores the default for them too. A one-minute F boot of each, judged only by "no `FATAL`, no `WARNING`, `wk` rising", is cheap. It is **not in the proposed rule**; it is an option (Q5).

## 5. R-FQ-BOARD

### 5.1 The facts

- The row: depth 256 is not reached by *State of the Art*'s steps (longest 199 lines; 229 at full length); "the day the default flips" it is re-read; its closure route is "run on the board an input with a step of at least 255 lines (R0522's run B ROM, 585 lines, already used on the host)" [read].
- **Run B's ROM is a project-authored synthetic ROM** (`rom_run_b`: a delay, a multi-line blit, a delay, the 1024 x 64-word blit that holds one step across two field wraps, 585 lines [read: `releases/R0528_Presentation/tests/host/synth_rom.h`]). **No board image can boot it today**: `CMakeLists.txt` refuses any `AMINDS_KICKSTART_ROM` whose size is not 262,144 or whose sha256 is not Kickstart 1.3 rev 34.5's - "A different ROM is a different release's decision." [read]. So closing R-FQ-BOARD *on the board* needs a build option that admits a synthetic ROM into an instrument image: a `src/hal/rpi4/CMakeLists.txt` change, a refusal, a banner token, an ADR amendment, a run sheet and a sitting.
- **Image C cannot show `fqw`** (2.3). A run-B boot on C could show only "no `FATAL`, reaches the parked loop". The image that can show `fqw > 0` and compare the stream to the host's is **H** (`cores:` block, `[BH]`, `[BF]`, `board_compare.sh` against an exporter run of the same ROM) - at depth 256, its shipped depth.
- The wait is deadline-guarded: a stalled worker produces `FATAL cores-stall wait=fq ...` and a halt, a named stop, not corruption or a silent hang (ADR-0080 D10; R-WORKER-DEADLINE) [read: state file].
- The code that depends on the depth is parametric: the queue's wait condition and indices use `bus->den_n` (`am_bus.c:1262`, `1277`, `1255`, `1408`, `1861`), the depth is a build constant checked equal at the start (`bus->den_n != AM_DEN_DEPTH`, `am_bus.c:1779`), and `AM_DEN_DEPTH` is 256 unless the image is W (32) (`am_cores.h:28-31`) [read]. The board proved the mechanism, its stop and its position **at depth 32**: 138,175 full-queue waits, epsilon = 0 [read]. The host proved the shipped depth with steps of 585 and 1,155+ lines under adversarial delays (R0541 T-LIVE) [read: R0541 Gate 4 notes].
- The time a full queue costs is bounded by arithmetic: run B forces at least 329 waits (585 - 256); core 1 replays a record in 31 us typically (46.7-47.2 k cycles, 1,682-1,699 ticks) and 77 us at worst (0.077 ms) [read]: 329 x 31 us is about 10 ms, against Delta = 100 ms per progress [read]. [inferred]
- **Not measured, stated:** the longest step of any title other than the three. The census tool does not exist; building one for the other ADFs is a host task of a few hours [unverified].

### 5.2 Three routes

| route | what it gives | cost | closes the row? |
|---|---|---|---|
| **(A)** run B on the board, in H, at depth 256 | `fqw > 0` and epsilon = 0 at the shipped depth | a new option admitting a synthetic ROM (src), ADR amendment, Opus-grade Gate 2/3 of a new mechanism, a run sheet, two boots, an exporter built from the same commit | yes |
| **(B)** host census of the other titles' longest steps | whether the shipped image can reach a full queue on any title Francesco owns | a host harness (new tool, no `src/`) | no; informs the argued closure |
| **(C)** argued closure and a trigger-only row | the argument above; the stop is named; the board evidence at depth 32 stands | none beyond writing | the row is **re-homed, not closed** |

### 5.3 Recommendation (not a decision)

**(C), with (B) as a free extra if Francesco wants it.** The flip does not change the full-queue wait's code or depth (it is the same 256 the H and K boots ran, and `fqw` was 0 there because the titles do not reach it); a failure of the wait is a named halt; the mechanism is proved on the board at depth 32 and on the host at depth 256. (A) is a new mechanism for a path no owned title reaches, and it widens the shipped build system (a ROM bypass) to prove it - against §6.5. Re-home R-FQ-BOARD as trigger-only: *a title or harness with a step of 256 lines or more on the board, any change of the shipped depth, a `FATAL ... wait=fq`*. If he prefers certainty, (A) is the route and I would propose it as its own release after the flip, on H.

## 6. R-CORES-ONVIEW

### 6.1 The facts

- The row: R16-R19 are read in the cores view only by row (7c); "or Francesco flips `AMINDS_SMP_CORES` to ON by default: the C-image items ... then become the shipped image's inventory, R16/R18's OFF view no longer describes it, and the flip's own decision must promote the cores-view list to the OFF view" [read].
- `tests/check_component_observation.sh` reads every file in a **configuration view**: OFF = "none defined; `$CORES_ON` 0 is every default image's configuration" (comment at `:517`), ON = all `AM_CORES*` macros defined at once, "the UNION of every AM_CORES* macro (H and W's AM_CORES_FRAME_HASH with K's AM_CORES_SWITCH), which no image has" (`:2890`) [read]. `cores_view` treats every `#if... AM_CORES*` test with one boolean (`:523-545`) [read].
- After the flip: the **OFF view still describes** the host machine (AM_CORES undefined by default there) and every OFF-built board image; it **stops describing "every default image"**. The ON union **over-approximates** the shipped image: ADR-0081 D17.4 itself marks which kind holds each declared item - the `bus.fqw`, `bus.ww`, `bus.mw`, `wait_spun`, `fqw_t` reads and R17 (e) (2) are "H W K" or "H and W only", **not C** [read]. So a read added to image C that the union already declares for H/W/K would pass (7c).
- CS7 (`off_preprocessed_identity.sh`) pins `src/machine` and `include/aminds` with `AM_CORES` undefined to the base's preprocessing: it is about the machine sources, not the CMake default; the flip does not touch it (passes on the prototype: `check_cores_structure` 10/0) [measured].

### 6.2 Three ways

- **(a) Words only.** Amend the prose that says "default image" (comments in the check, the row (7c) title) by a declared annotation, and leave the logic. Smallest; but the shipped inventory remains the union, which over-approximates.
- **(b) Literal promotion.** Rows (1)-(17) run in a view where `AM_CORES` is defined; the lists of R16/R18 become the shipped lists. Edits the text of the frozen rules R16 and R18 - the kind of change he refused at R0532 Q2b and accepted once, knowingly, at R0542 A-Q2 (a) [read].
- **(c) A C-view row (7d).** A third view with exactly `AM_CORES` defined and `AM_CORES_FRAME_HASH`, `AM_CORES_SWITCH`, `AM_CORES_FORCE_WAIT` undefined; row (7d) runs all of row (17) in it and requires exactly the "C" subset of D17.4's list (the declared items already carry their image kinds); (7c) stays the union for H, W and K. R16-R19's text is not edited; the OFF view and (7c) are untouched except their comments. The change in `cores_view` is a macro-set instead of a boolean.

### 6.3 Recommendation (not a decision)

**(c).** It is what "promote the cores-view list to the OFF view" must achieve for the *shipped* image and nothing wider: the shipped inventory becomes exact (a regression that adds a read to C and not to H/W/K fails (7d)); rows (1)-(17) and (7c) keep their text; the host machine keeps its OFF view. It costs one more row with mutants (Gate 3, mechanical). (a) is acceptable if he wants the smallest edit; I would then record that the shipped inventory is the union (over-approximate).

## 7. The register and the frozen assertions

### 7.1 Frozen assertions the flip touches (measured by running them against the prototypes, `p_checks.out`)

With the **computed default**:

| assertion | result | amendment (where it lives, by declaration) |
|---|---|---|
| `tests/check_smp_flip.sh` **F3** (declared-hunk chain, pre-R0542 view) | FAIL | R0543's declared patch of `src/hal/rpi4/CMakeLists.txt` added to the chain, its sha256 pinned (R-FLIP-DECL's trigger fires: "the first release that would have to modify the declared hunks") |
| `tests/check_smp_barrier.sh` **B11** (same chain) | FAIL | the same patch |
| `tools/check_rpi4_boot_image.sh` **`.bss` rule** (`>= 1,400,000` and `< 8,388,608`) | FAIL on C (9,075,112) | the bound derived for the cores machine (5,060,736 bytes, ADR-0081 D6.5); its text pinned by `check_smp_flip.sh` F6 (the strings it requires must stay) |
| R0541 `offbuild_identity.sh` + `baseline_hashes.txt`, `ks` lines | FAIL on `ks` only (7 of 8 equal) | `ks` there takes `-DAMINDS_SMP_CORES=OFF` (the baseline stays valid), or R0543's own script records the new set |
| R0542 `build_bench_images.sh` C recipe (`-DAMINDS_SMP_CORES=ON` explicit) | still valid | none |
| prose: `check_component_observation.sh :517` ("every default image's configuration"), `:2890` | stale | row (7d) and comments (G0 6.3) |
| ADR text pinned by quotation in older checks | not run | the registers name them |

Everything else passes unchanged: `check_smp_release` 30, `check_board_hash` 13, `check_component_observation` 19, `check_substrate_probe` 19, `check_cores_structure` 10, `check_cores_options` 21; `check_den_worker.sh` kind C 9 rules and `check_cores_board_structure.sh` on C's ELF pass [measured]. With a **plain ON default** instead the list is longer (2.2) and every refusal's message would need a second line.

### 7.2 Rows the flip fires or touches

| row | disposition proposed |
|---|---|
| **R-CORES-DEFAULT** | closes at the freeze when the sitting reads tier 1 (or tier 2 accepted by Francesco); the flip is his act, the merge is his |
| **R-FQ-BOARD** | re-read at the flip (this document, G0 5); proposed re-homed as trigger-only (Q8); not closed |
| **R-CORES-ONVIEW** | its trigger fires; answered by (7d) (Q9) |
| **R-FLIP-DECL** | trigger fires: R0543 adds a declared hunk (7.1) |
| **R-FLIP-L1D** | the sitting's `pmu:` `l1d` of C against S is read and recorded (whoever next reads it): not judged |
| **R-QUEUE-WAIT-READING** | stands; **becomes unobservable in the shipped image** (no `fqw` in C): a full-queue wait on any title would show only as a halt if it stalled, as nothing if it did not. Named in Q4 |
| **R-WORKER-DEADLINE**, **R-Q3-RETURN** | stay live: a `FATAL` on a legal program in this sitting is a stop and returns Q3 |
| **R-CORES-RMW** | stands; new fact: the flag is byte-neutral on today's image and the 5 exclusive instructions are confined (W9 rule 7) |
| **R-SMP-MAPCOUPLE** | stands; the weight now covers the shipped image's lock: the exclusive monitor's guarantee is stated for shareable memory with hardware coherency and "Non-cacheable memory ... in an implementation that does support hardware cache coherency" is a caveat (S5 B2.12.2) [read]; `mmu.c` is not edited |
| **R-UART-RX-DAMAGE** | one more reading if a capture runs past 3.5 minutes; rule "long captures only when needed" respected by the stop times |
| **R-PROBE-FWREV** | V5 (his statement) |
| **R-SMP-ASYNC**, **G-GIC** | untouched (no interrupt unmasked; the GIC is not built) |
| **R-HOST-STACK**, **R-HOST-ASM**, **R-CORES-INSTR/-NOLTO** | untouched; R-CORES-INSTR's trigger (`T_P` near 90,000) cannot be read in C: the ratio is the proxy |

## 8. ADR-0082 or an amendment

**Recommendation: a new short ADR-0082** (R0539's choice, same reasons): the flip changes what the shipped images are (Manifest 6.3) and amends or annotates at least these ratified clauses: **ADR-0079 D2.11** (the default OFF "until both sittings pass"), **ADR-0080 D1.4/D2.5** ("with `AM_CORES` undefined ... default images byte-identical" - now true of the *OFF-built* images), **ADR-0081 D6** (the option's default and D6.4's "C ... not sat"), **ADR-0081 D17 / A-Q2 (a)** (the inventory of the shipped image), **ADR-0081 A1.D18.4** (R-FQ-BOARD), **ADR-0078 D1/D2** (what "default" means for the hash and probe images) and **ADR-0072 D9** (the inventory, by declaration). It also has its own decisions to ratify: the computed default, the pass rule and its two numbers, the V-rules, row (7d). An Amendment A2 to ADR-0081 would carry the first four; it would not be the natural home of the benchmark rule or of the build-system change. Gate 1 drafts it; Gate 2 reviews it blind; Francesco ratifies.

## 9. Escalation decision (rule 13), recorded once

The flip introduces **no new architecture and no new CPU state**: it turns on a mechanism ratified in ADR-0079/0080/0081 and sat in H, W and K, by one CMake default; the new decisions (a computed default, a pass rule, a check row) are of the proven shapes R0539 had (a default flip with a benchmark rule) and R0542 had (a view row). **Gates 0-5 stay on Sonnet.** `gate-deep-investigation` (Fable) is reserved, as rule 13 says, for **a named Gate 4 finding** (a tier-3 result; a `FATAL` whose cause is machine behaviour). The blind Gate 2 review of ADR-0082 on Sonnet is a deviation from the `gate-architecture-review` agent's Opus default, recorded and **put to Francesco** (Q12), as R0539 did.

## 10. Smallest correct scope (recommendation)

In: `src/hal/rpi4/CMakeLists.txt` (the computed default and nothing else; the refusals' texts untouched); the declared hunk and the amended pins (`check_smp_flip.sh`, `check_smp_barrier.sh`); `tools/check_rpi4_boot_image.sh`'s `.bss` bound; `tests/check_component_observation.sh` row (7d) and comments; R0541's identity script's `ks` line; in R0543's own `tests/`: the default-form test (the 22-configuration matrix as a check), the identity script (7 equal + `ks` = C), the C-kind grammar checker, the rule script with `--selftest`, mutants and a second reader, the image build script; the run sheet in `NEXT_BENCH_SITTING.md`; ADR-0082; the register. One sitting. Out: the Reference speedup sitting (named, not decided, ADR-0081 (xlix)); a pixel hash for C; a synthetic-ROM image; a `cores:` block in C; anything in `src/machine`, `include/`, `main.c`, `guest.c`, `mmu.c`; the GIC; the Roadmap and the Manifest; the host default. **Merge discipline:** the flip lives on a branch (`r0543-gate3`) until the sitting reads PASS - ADR-0079 D2.11 ("no unvalidated default on `main`") - and merges at the freeze by his decision.

## 11. Unverified, stated

1. Whether image C boots on the board: not booted (hard rule); the coverage argument is code identity plus K and H.
2. The prediction `ratio_F >= 99`: derived from K's `T_P`; the layout of C is its own lottery.
3. Whether the card's `wbtest.adf` after a C boot equals the card's file after an S boot, byte for byte: expected (the emulated writes are deterministic) but never compared; the sitting's rule uses the walker and the host's `gen` = 26, not a file hash, to be safe.
4. The longest step of titles other than the three (no tool); *Bubble Bobble* and *MonkIsla* never ran with cores on the board.
5. Pixels and sound with cores: nothing but Francesco's eyes.
6. `code_identity` compares a subset of functions; the others differ in link-time addresses I did not normalise beyond `<sym+off>`.
7. The A72 TRM PDF is not on this machine; S1 passages are the repository's R0533/R0536 excerpts, whose provenance headers I read but whose PDF I did not re-open.

## 12. What the Gate 1 session inherits

The answers to Q1-Q12 (Release Document), the prototype patches and scripts in `docs/sources/`, and the list in 7.1. Nothing has been built into the tree.
