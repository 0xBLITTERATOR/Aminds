# R0546 *Flip Core*, Gate 4 finding B1-HANG, option A, the last round: the diagnostic kernels D6 (timing only) and D7 (D2's layout, breadcrumbs, core 3's watchdog), and the combined run sheet

**Model in force:** Opus 5.5 (`claude-opus-5-5`), the model the orchestrating session assigned to this step. `.claude/settings.json` carries no model pin. ADR-0084's Q10 puts Gate 4 on Sonnet and names Fable for a named Gate 3/4 finding, so running this step on Opus is a **recorded deviation** (Concurrent Release Protocol rule 14), as it was for the finding and the first two rounds. It is not a stalled step.

**Scope:**
- Two more diagnostic kernels, their recipe and checks, and the combined Italian run sheet `docs/run_sheet_final_diag.md` (the probe, the recalibration, D7, D6).
- The board was not touched, and no sitting was simulated.
- No ROM, ADF or firmware bytes were copied. The Kickstart ROM was read in place by CMake; the diskette is only a name in the image; of the firmware copy in `aminds-target-images/fw-2026-10-06/` only names, sha256 and build-id fields are recorded (section 9).
- The scratch work ran in `/home/francesco/projects/r0546-diag3-scratch/`, outside every work tree, and is deleted afterwards. Nothing was left running.

## 1. The decision, recorded

Addendum 2 of `docs/gate4_finding_b1_hang.md` (B5, B6) put the next step to Francesco. Option (a) was put to him as **"un'ultima seduta di diagnosi, D6 e D7, insieme alla sonda e alla ricalibrazione"**, and he answered with the single word **"a"** (2026-10-17), recorded verbatim.

**Core 3.** D7's watchdog runs on core 3, which ADR-0084 D1.1 keeps idle ("core 3 idle"). This departure was disclosed to him with option (a), for this diagnosis only, so his "a" covers it. It is recorded here as a deviation (section 8), and no product image carries it: the branch out of `smp_idle` for core 3 exists only under `AM_CORES_FLIP_DIAG_WATCH`, which only `-DAMINDS_FLIP_DIAG=D7` defines.

## 2. Why these two kernels

Addendum 2 B3 found the bisection's confound: the four images that stop (F, D1, D2, D5) share one `.bss` layout, every image that runs (M, D3, D4) has another, and D4 changed both the layout and core 0's timing. So the evidence could not tell "the cut's code" from "the data layout the cut's code produces", nor D4's survival by timing from its survival by layout.

- **D6 = D2 + D4's print cost as a busy-wait, D2's layout.** If D6 stops, timing is not what let D4 run (the layout is implicated); if D6 runs, timing is enough to mask the stop.
- **D7 = D2 + core 0's breadcrumbs + core 3's watchdog, D2's layout.** If D7 stops like D2, core 3 prints where core 0 was, at what counter value, and the words and memory around the suspects. If D7 does not stop, its own small perturbation masked it, which itself says "timing".

**Both keep D2's `.data`/`.bss` layout byte for byte.** Section 5 proves it with `nm`, symbol by symbol, on the kernels as built from the commit. D2's layout is what hangs.

## 3. The kernels as built

They were built from commit `acc0cd23` on branch `r0546-gate3` by `tests/target/build_diag_images.sh`, from a clean clone, into the work tree's ignored `build-*` directories. The table is also in `tests/target/diag_images_r0546.txt`. The full output is `docs/gate4_diag3_evidence/build_diag_images_acc0cd23.out`: **ALL CHECKS PASS, 85 PASS lines, no FAIL.**

| kernel | directory | kernel8.img bytes | kernel8.img sha256 | ELF bytes | ELF sha256 |
|---|---|---|---|---|---|
| D6 | `/home/francesco/projects/r0546-gate3-wt/build-r0546-diag-d6` | 933,052 | `338b792ff2b8c6b74d830af444484d0705d036b589095ae5303c959a8d60d607` | 1,076,536 | `d0e1aec1fb9a77da245dcb85b62cd74554aaa63fd7cd95d825a2ec598961fdb4` |
| D7 | `/home/francesco/projects/r0546-gate3-wt/build-r0546-diag-d7` | 933,052 | `a31280f72a657453ab3fc4e699c5126b2f3d8dc7b7d44e99915fd913feb7499f` | 1,077,776 | `155a13fc2e4db0a44b9cf1cd46951b98863d5475f4f9c9cce602f40a367c7dee` |

**D1-D5 were rebuilt by the same run, and each is byte for byte its committed row** (D1-D3 from `eb88800e`, D4-D5 from `ff610562`; kernel8.img and ELF, sizes and sha256; the script checks this). The kernels booted in the earlier rounds are therefore still what the tree builds; their directories were overwritten with identical files.

**The banners:**
- D6: `r0546-diag-d6 [... smp=on smp-cores=on flip-core=on flip-cut=on flip-diag=D6 disk=State of the Art (Spaceballs).adf]`
- D7: the same with `r0546-diag-d7` and `flip-diag=D7`.

Both print `[R0546] flip core: started (nbuf=5 cut=1 phi=0 m=1000)`, as D2 does, and both hand core 2 D2's numbers (the build's differential read-back: `0x2ee0` once, `0x132b`/`0xecd5` absent).

**The mechanism** is the first two rounds': `AMINDS_FLIP_DIAG` gains the values **D6** and **D7** in `src/hal/rpi4/CMakeLists.txt`.
- It is still `OFF` by default, set by no recipe, and the sixteenth deny term of the cores default: a diagnostic recipe must type `-DAMINDS_SMP_CORES=ON`, and without it refusal (15) fires (`computed-default-refuses-d7`).
- **Refusals (21):** the value test admits `OFF|D1|D2|D4|D5|D6|D7`; a new row refuses **D6 or D7 without `AMINDS_FLIP_CUT=ON`**; the rows "no flip core" and "the calibration image" stand.
- **Definitions:** D6 and D7 define `AM_CORES_FLIP_DIAG_HG12` and `AM_CORES_FLIP_DIAG_PHI0` (D2's numbers); D6 also `AM_CORES_FLIP_DIAG_PACE` and the unit `flip_diag_pace.c` (`-fno-lto`); D7 also `AM_CORES_FLIP_DIAG_WATCH` and the unit `flip_diag_watch.c` (`-fno-lto;-Os;-fno-tree-loop-distribute-patterns`).
- The banner token is ` flip-diag=D6|D7`; the configure line `R0546 flip diag: <D> …` appears only when the input is set.
- **All new code is under `AM_CORES_FLIP_DIAG_*` macros or in the two new units**, so `tests/r0542_frozen_view.py` and `check_component_observation.sh`'s views resolve it OFF.
- **Frozen checks amended where they live (annotated):** R0546's declared CMake patch (`tests/host/declared/src__hal__rpi4__CMakeLists.txt.patch`, exactly `git diff 62c53946 -- src/hal/rpi4/CMakeLists.txt`) is re-cut, and its pin in `tests/r0542_frozen_view.py` moves from `71910e4f…` to `3f9e1a26f4d3c0e1671225497847061a47b73f2da9ee5d79d4cc78af883f12a3`, with the old value recorded.
- **The source edits:** `main.c` (D6's four sites; D7's include, the descriptor fill before the release, the arm in `fc_start`, eleven crumb sites), `am_fb_rpi4.c` (D7's marker crumb), `guest.c` (D7's two step crumbs), `smp_entry.S` (D7's core-3 branch), and the four new files. D7's descriptor fill sits **before** the existing descriptor fills in `kernel_main`, because `check_cores_board_structure.sh --selftest` anchors on `g_den_ctx.cores = …` being immediately followed by the release.

## 4. The designs

### 4.1 D7: the breadcrumbs

**The area.** A fixed physical area at **`FDW_BASE` = 0x0100_0000 (16 MiB), 8 KiB**, outside `.data`/`.bss` (`src/hal/rpi4/flip_diag_watch.h` holds the layout):

| offset | writer | what |
|---|---|---|
| 0x000 | core 0 | the magic (0 until `fc_start` arms the recorder) |
| 0x008-0x068 | core 0, once, in `kernel_main` before the release | the pointers core 3 reads: `&g_machine.timing.frame`, `&g_fc_active`, `&g_fb_mbox_closed`, `&g_fc_last_tail`, `&g_fc_stall_fields`, `&g_fc_fstall`, `&g_fc_said_stall`, `&g_fb` and its size, `&g_flip_shared` and its size, `offsetof(am_fb_rpi4_t, fc)`; at 0x068 the counter at the arm |
| 0x080 | core 0 | the crumb count: the progress word core 3 polls, alone on its cache line |
| 0x100-0x4FF | core 0 | the ring: 64 entries of 16 bytes, `{id << 32 | machine field, CNTPCT}`, entry `count % 64` |
| 0x500-0x5FF | core 0 | the last of each kind: 16 entries, entry `id` (every event but the two step events) |
| 0x1000-0x1FFF | core 3 | core 3's stack (core 0 never touches it) |

**Why the address is unused (the memory map).**
- Everything the image places ends at `_stack_top` (`link.ld`: `.bss`, then core 0's 16 KiB stack). In D7 that is 0x00a1_1000, as in D2, below 0x0100_0000 (the build checks it).
- No code forms a RAM address of its own outside the linked image except the firmware's spin table at 0xD8 (`smp_layout.h`); a grep of `src/hal/rpi4` for fixed RAM addresses finds nothing else.
- The VideoCore's memory (the framebuffer, its firmware) is at the top of the ARM's 1 GiB, far above 16 MiB; no DMA engine is pointed at this range (the PWM DMA's control blocks, the mailbox buffers and the SD buffers are in `.bss`).
- `mmu.c` maps 0-3 GiB as Normal write-back inner-shareable memory, so the area is coherent between core 0 and core 3 exactly as `.bss` is.
- The firmware may have left anything there at power-on (or the DTB, which nothing reads): core 0 zeroes page 0 before it releases the secondaries (`am_fdw_reset`), so the recorder is off and core 3 waits until `fc_start` arms it.

**The events** (ids in `flip_diag_watch.h`):

| id | event | where |
|---|---|---|
| 1 | field start (core 0's side) | `ks_field`'s entry, the HAL's field hook after the step that closed the field |
| 2 | the marker | `fb_on_frame`, before the call through the cut hook (inside the step's drain) |
| 3, 4 | `ks_cut` entry, exit | after its `g_fc_active` guard; before it returns |
| 5 | the governor's cut branch | `gov_present_gated`'s cut branch entered |
| 6, 7 | the publication's entry, exit | around `am_fb_rpi4_fc_publish_closing` |
| 8 | `fc_field` returned | the branch about to return |
| 9, 10 | the drain's entry, exit | `ks_drain` (the HAL's drain: the audio producer, the input, the UART) |
| 11, 12 | the status line's entry, exit | `ks_on_status` (added: B5 listed it) |
| 13, 14 | each step's start and end | `guest.c`, around `am_machine_step` (ring only) |

The presentation log's own drain (the sinks' rows at a step's end) runs inside `am_machine_step`, in `src/machine`, which this release does not change: it is bracketed by events 13 and 14, and the marker and the cut (2-4) are inside it. B5's "each cores wait in and out" are in `src/machine` (`cores_spin`) and are not instrumented for the same reason; their own deadline already prints `FATAL cores-stall` (none was ever printed).

**The recorder.** Assembly in `.text.boot` (`flip_diag_watch.c`). A call site is **one instruction, `bl am_fdw_crumb_<id>`**; the entry puts the id in x16 and branches to the recorder, which saves x0-x3 on core 0's stack, reads the magic, the field through the pointer and `cntpct_el0`, writes the entry (and the table), then the count, restores and returns. It clobbers x16, x17 and x30 only, and writes nothing but the area and its own saves. **Why one instruction:** with the first form (`mov x16, #id; bl`) the data layout moved, fifteen small `.bss` objects with `g_sd_wait_hook` behind the others (D5's first-build shift, `docs/gate4_diag2_kernels.md` section 5); bisecting the call sites showed it was the compiler's size estimate of main.c's callbacks crossing an LTO partition boundary, not any one site. With one instruction per site the layout is D2's.

**The cost to core 0 (an estimate, not a measurement).** About 25 instructions a crumb, with two dependent loads and one counter read. The step crumbs dominate: two per step, and a step is one 68000 instruction, one interrupt entry, or one colour clock while the 68000 is stopped (`am_machine.h`). At about 1 million steps a second that is roughly 2-7 % of core 0's time; while the 68000 is stopped it would be more. **This is a timing perturbation of the same kind D6 measures.** If D7 runs past t = 80 s and D2 does not, D7's own cost is the first suspect, and D6 tells whether timing alone masks the stop.

### 4.2 D7: the watchdog on core 3

- **Entry.** `smp_idle` (`smp_entry.S`), under `AM_CORES_FLIP_DIAG_WATCH` only: `cmp x21, #3; b.eq am_fdw_core3`, after the core-1 and core-2 branches. `am_fdw_core3` sets sp to 0x0100_2000 (the area's page 1) and calls `am_fdw_watch_main`. That is the minimal change to core 3's loop; every other image keeps core 3 in the `wfe` loop.
- **Polling.** It waits for the magic, then reads the crumb count every 10 ms (a `yield` spin on the counter, no `wfe`, no memory traffic but that one word).
- **The trigger.** If the count has not moved for **500 ms**, core 3 prints one dump, polled, straight to the PL011 (`fdw_putc`: wait for `FR.TXFF` clear, at most 10 ms, then write `DR`), then the same dump **every 10 s** while the count stays still. If the count moves again, core 3 goes silent and watches again.
- **The dump** (every line starts `[R0546 WD] `; about 200 lines, about 10 KB, about 0.9 s on the wire):
  - `stall ms=<ms without a crumb> k=<dump number> n=<crumb count> t=<CNTPCT now> a=<CNTPCT at the arm>`;
  - `pc: not readable`: core 0's PC/ELR **cannot be read from another core** (no architectural register of one core is readable by another; the Cortex-A72's external-debug PC sample register exists in the architecture's external debug interface, but its BCM2711 address and access conditions are in none of the Authorized Ground Truth, so D7 does not try it, and an interrupt to core 0 would not be taken, its DAIF being masked);
  - `r <crumb number> e=<id> f=<field> c=<CNTPCT>`: the last 64 crumbs, oldest first;
  - `l <id> e= f= c=`: the last crumb of each kind that occurred;
  - `w fc_active= mbox_closed= last_tail= stall_fields= fstall= said_stall=`: core 0's flip words, read through the pointers;
  - `D <addr>: …`: the draw-buffer state `g_fb.fc` (64 bytes: head, d, closing[6], nclosing, nbuf, cdrop, fcut);
  - `K <addr>: …`: `back` (core 2's word, tail << 32 | busy);
  - `A <addr>: …`: `g_fc_active`'s 128-byte cell with the cells before and after it (B3's 0x164a00 neighbourhood);
  - `S <addr>: …`: `g_flip_shared` with 128 bytes on each side (B3's 0x164d80 neighbourhood after it);
  - `B <addr>: …`: `g_fb` with 64 bytes on each side;
  - `end dump k=<n>`.
- **What core 3 writes.** Its own stack (the area's page 1) and the PL011's data register, nothing else: no `.data`, no `.bss`, no area word core 0 writes. It follows a pointer only inside [0x80000, 0x0100_0000). `check_core3_watch.py` checks this on the machine code (section 6).
- **No data object.** `flip_diag_watch.c` has no `.data`, `.bss` or `.rodata` byte (the build checks the object's sections). Its strings are in `.text.boot`.
- **Where its bytes go.** The recorder, core 3's entry, the strings and the larger functions are in `.text.boot`, which `link.ld` places at 0x80000 before `.text`, and `.text` is 2,048-aligned at 0x80800: they fill the gap after boot.S's `_start` (`.text.boot` is 0x704 = 1,796 bytes of the 2,048 before 0x80800, boot.S's 216 included). The small printing helpers are in plain `.text`, which `link.ld`'s `*(.text) *(.text.*)` places after every other unit's `.text` and before `smp_entry.S`'s `.text.smp`, in the gap before the 2,048-aligned vectors. `.rodata`, `.data` and `.bss` start where D2's do.

**The UART shared between core 0 and core 3, and the residual risk.** Core 3 writes the PL011 only after 500 ms without a crumb. By then core 0's last bytes have left the 32-byte FIFO (32 bytes take 2.8 ms), so a dump cannot cut into the middle of a byte core 0 queued. The residual risks:
- **Core 0 merely paused for more than 500 ms** and then resumed: core 3 stops at its next 10-ms poll, but a dump in progress finishes (up to about 0.9 s) while core 0 prints again, so the two outputs can interleave on the wire, and core 0's own printing can wait on a FIFO core 3 keeps full (core 0 reads `FR.TXFF`, which core 3's bytes set). No such pause exists in a running Kickstart image: the status lines never filled the 4 KB ring (`tx_max_fill` ≤ 2,608, `tx_stalls` = 0 in every capture), and the only bounded waits are 100 ms. The sheet's reading treats any `[R0546 WD]` block followed by more status lines as such a pause.
- **Core 0 stopped inside the UART driver with its ring still holding bytes:** those bytes are never sent (core 0 alone drains its ring); core 3's dump does not include them.
- **A FATAL on core 0** (its vectors print on their own and halt): its lines could interleave with a dump if they take more than 500 ms after the last crumb; no FATAL was printed in any stop so far.

### 4.3 D6: D4's print cost without the prints

**What it waits, and where** (`src/hal/rpi4/flip_diag_pace.h`, from machine field 3,700, D4's first traced field):

| site | when | wait | D4's bytes it replaces |
|---|---|---|---|
| 0, the marker (`ks_cut`, after its guard) | field 3,700 only | 8,681 us busy | the S line into an empty FIFO, then `[R0546 TR] m`, `k`, `K`, `M\r\n`: (115 - 32) + 12 + 1 + 1 + 3 = 100 byte times |
| 0, the marker | every field | `uart0_tx_flush()` | D4's first flush after each status line waited there for the status line (about 1,015 bytes) to leave the ring; on every other field the ring is empty and it returns at once, as D4's 17-byte line went into the FIFO without a wait |
| 1, the governor before the publication | fields ending in 0 | 9,896 us busy | the F line (116 bytes on the wire) behind the marker line's 17, then `[R0546 TR] g` and `p`: (17 + 116 - 32) + 12 + 1 = 114 byte times |
| 2, after the publication | fields ending in 0 | 87 us busy | `P`, 1 byte time |
| 3, after `fc_field` | fields ending in 0 | 260 us busy | `G\r\n` into a full FIFO, 3 byte times |
| 3, after `fc_field` | other fields | 174 us busy | 17 + 17 = 34 bytes against the FIFO's 32: 2 byte times |

**The measurement behind the numbers** (`logs/r0546_d4_sota.log`, read in the scratch directory):
- the byte time is 86.806 us (115,200 baud, 10 bits a byte); the PL011's FIFO holds 32 bytes;
- D4's lines on the wire: the marker line 17 bytes and the governor line 17 (11,696 and 11,697 of them), the F line 115.9 bytes on average (1,169 clean lines, 115-117), the S line 115;
- **the one interval D4's capture times directly confirms the model:** from the S line's counter to the F line's at field 3,700 is 0x713CE ticks = 8,590 us at 54 MHz, against the model's 8,681 us for the same bytes;
- the after-status-line stall shows in D4's audio: `lead_min_us` 3,509 at t = 70 (before the trace), then -68,998 at t = 80 and -69,185 to -87,164 through t = 305, against D2's -1,823 at t = 75. That is the status line's 88 ms on the wire minus the field's slack, which `uart0_tx_flush` at the marker reproduces with the status line itself.

**One difference from D4, recorded.** D4's waits ran the UART's TX-wait hook (`hal_wait_cb`: the audio producer and the input poll, R0453). D6's busy-waits (sites 1-3 and the S line) do not: `hal_wait_cb` and `g_audio` are statics of `main.c`, and calling them would put code in `main.c`, which moved the layout (below). So core 0 spends D4's time in the same places, but the audio producer's work inside those windows (at most 9.9 ms, on one field in ten) runs after them instead. The marker's flush is the UART's own and runs the hook as D4's did.

**How it is built so that the layout stays D2's.** A first D6 put the waits in `main.c` (static functions, inlined, then `noinline`): the layout moved (`g_fc_active` from before `g_flip_shared` to after it, M's and D3's neighbour, and the fifteen small objects). The built D6 has the waits in `flip_diag_pace.c`, compiled without LTO, and `main.c` changes by four one-instruction sites, each `bl am_fdp_<n>` with the field in x16; the entry saves every general register and calls `am_fdp_pace`. `flip_diag_pace.c` has no data object. Core 3 stays in `smp_idle`.

## 5. The layout identity, proved

The build compares D6 and D7 with D2 **of the same run** (`docs/gate4_diag3_evidence/layout_d6_vs_d2.out`, `layout_d7_vs_d2.out`; the check is in `build_diag_images.sh`):

| | D2 | D6 | D7 |
|---|---|---|---|
| data symbols (`nm` types b, B, d, D) | 86 | 86, **0 differ** in name, address or size | 86, **0 differ** in name, address or size |
| `.text.boot` | 0x80000, 0xd8 | 0x80000, 0xd8 | 0x80000, **0x704** (the recorder, core 3's entry, the strings, the larger functions) |
| `.text` | 0x80800, 0x968e0 | 0x80800, 0x968e0 | 0x80800, 0x968e0 |
| `.rodata` | 0x1170e0, 0x4cbd1 | the same | the same |
| `.data` | 0x163cb4, 8 bytes | the same, **the same 8 bytes** | the same, **the same 8 bytes** |
| `.bss` | 0x164000, 0x8a9000 | the same | the same |
| `.rodata` symbols (r, R) | 86 | 86, 0 differ | 86; one compiler switch table renamed, `CSWTCH.61` → `CSWTCH.69`, at the same address (0x117678) and size (40): a name only |

**A second, literal proof:** the `nm -n -S` listing of the data symbols, filtered to types b, B, d, D, is **byte-identical** in the three kernels (86 lines, sha256 `069a6f0abe630e10d4fcfd8e045e4d85bdd5db8bc20163cb4763ab8ce3d7fac6` for each; `docs/gate4_diag3_evidence/nm_data_d2.txt`, `nm_data_d6.txt`, `nm_data_d7.txt`). The `.data` section's 8 bytes (`g_clean_stride`, `g_fc_virt_req`) are the same in the three images.

So every neighbour Addendum 2 B3 names is where D2 has it: `g_fc_active` alone at 0x164a00, `g_flip_shared` at 0x164a80, `g_fb_mbox_closed` … `g_fc_said_stall` on line 0x164d80, `g_fb` at 0x164310.

**What it took** (recorded so nobody repeats it):
- **D7, first form:** `.text.boot` grew to 2,520 bytes, past the 2,048 before `.text`, so `.text` moved to 0x81000, `.data` to 0x1644b4 and `.bss` to 0x165000 (every data symbol by a uniform 0x1000, the relative layout intact). The strings were shortened and the small helpers moved into plain `.text` (the gap before the vectors, 964 bytes in D2).
- **D7, second form:** with the crumb sites as `mov x16, #id; bl`, fifteen small `.bss` objects moved (`g_sd_wait_hook`/`_ctx` behind the input models, D5's first-build shift). Bisecting the sites in a scratch copy: the step crumbs alone left the layout intact, either half of the other twelve sites alone left it intact, and all of them together moved it. A size threshold, not a site. With one instruction per site (`bl am_fdw_crumb_<id>`), the layout is D2's.
- **D6, first form:** waits in `main.c` (static, inlined) moved 41 objects, among them `g_fc_active` to after `g_flip_shared` (M's and D3's neighbourhood); `noinline` did not help. The waits moved to a unit without LTO, with one-instruction sites.
- **The lesson for reading the boots:** the data layout of these images follows small changes of code through LTO's partitioning, exactly as Addendum 2 B3 found. D6 and D7 hold D2's layout because the build checks it, not because their changes are small.

## 6. The checks

Per kernel, everything the first two rounds checked, unchanged (`docs/gate4_diag3_evidence/build_diag_images_acc0cd23.out`):
- the machine diff, empty; the `src/hal` files changed, all in the declared list (five added, section 8);
- the configure witnesses; the banner tokens present and absent, the name and `disk=`; `-Wall -Wextra -Werror`;
- `tools/check_rpi4_boot_image.sh` (41 PASS each);
- **the F scan** `check_flip_worker.sh` F1-F10 and `--selftest` (25 mutants); **the W scan** W9, `check_den_worker.sh` kind C (9 rules) and `--selftest` (18 mutants); `check_cores_board_structure.sh` (10 rules, among them S1: no `wfe`/`wfi` outside the allowed routines, which D7's core-3 code satisfies with `yield`) and `--selftest` (16 mutants);
- the numbers core 2 is handed (D2's), read back from the linked image;
- the trace and the call: no `[R0546 TR]` in D6 or D7, and `fb_on_frame` keeps D2's call through the hook (D7 loads the hook word twice, once for the NULL test and once after the crumb's memory clobber).

New for this round:
- **the layout against D2** (section 5);
- **the diagnostic object:** `flip_diag_pace.c.obj` has `.text` 424 bytes and no `.data`, `.bss` or `.rodata` byte, and its one undefined symbol is `uart0_tx_flush`; `flip_diag_watch.c.obj` has `.text` 412 and `.text.boot` 1,580 bytes, no data byte and no undefined symbol (so no `memset` was generated);
- **D6:** one call of each of `am_fdp_0`..`3` (the marker; before and after the publication; after `fc_field`); no `am_fdw_` symbol and no `cmp x21, #3` in `smp_idle` (core 3 stays idle);
- **D7:** `_stack_top` = 0xa11000 below the area; `.text` still at 0x80800; each of the 14 recorder entries called from core 0's code (21 call sites: the compiler duplicated the step-end site on six return paths and inlined `ks_drain` in two places);
- **the scan of core 3's code, `tests/target/check_core3_watch.py`** (new; `docs/gate4_diag3_evidence/core3_scan_d7.out`), on the linked ELF:
  - C1 the chain from `am_fdw_core3` is closed: `am_fdw_core3`, `am_fdw_watch_main`, `fdw_dec`, `fdw_entry`, `fdw_hex`, `fdw_lbl`, `fdw_mem`, `fdw_nl`, `fdw_putc`, `fdw_puts`, `fdw_sleep`, `fdw_tag`;
  - C2 every store in it is on sp, except one 32-bit store in `fdw_putc` through the register built with `movk #0xfe20, lsl #16` (the PL011's data register);
  - C3 no `msr`, `wfe`, `wfi`, `sev`, cache, TLB, exception, indirect, exclusive or atomic instruction;
  - C4 every `adrp` targets `.text.boot`'s page (its strings), no data symbol;
  - C5 one way in, a `b.eq` in `smp_idle` after `cmp x21, #0x3`;
  - C6 sp = 0x0100_0000 + 0x2000 before the one `bl`;
  - C7 core 0's recorder stores exactly its two saves on sp, the table entry, the ring entry and the count, with x17 = 0x0100_0000; the 14 entries are each `mov x16, #n; b`, and nothing branches into the recorder but them.

  With `--selftest`, 7 mutants (a call to `uart0_putc`; a store not on sp; a `wfe`; an `adrp` of `.bss`; a second branch to `am_fdw_core3`; the stack not set; a recorder store elsewhere): each fails its rule and no other, and the identity case passes (`core3_scan_selftest_d7.out`).
- **`tests/host/check_diag_options.sh`**, 19 configure rows (`docs/gate4_diag3_evidence/check_diag_options.out`, DIAG OPTIONS OK): the recipes D1-D7 accepted (D3 as D2 with the cut off); OFF typed on the shipped recipe gives the shipped configuration; the F recipe unchanged; the computed default refuses D1 and D7; refusals (21): the values D3 and D8, no flip core, the calibration image, and D4, D5, D6, D7 each without the cut.

## 7. The identity proofs

- **The OFF identity** (`tests/host/off_identity.sh acc0cd23`, `docs/gate4_diag3_evidence/off_identity_acc0cd23.out`): **OFF IDENTITY OK, 17 rows.** Every image built from `acc0cd23` with the flip options off is cmp-identical to the base `62c53946`, kernel8.img and ELF: the shipped image (`ks`, 919,784 bytes, `13fb0bde…`), the bench variants, H, W and K, and the `pin` row's pre-existing C4 defect (kernel8.img alone, as before). Every recipe that does not set `AMINDS_FLIP_DIAG` is byte-identical.
- **F, G and the calibration image unchanged** (`build_flip_images.sh` with `ARMS="cal F G"` at `acc0cd23` into the scratch directory, `build_flip_images_calFG_acc0cd23.out`: ALL CHECKS PASS). The rows for cal, F on *State of the Art*, *Capricorn One* and *Workbench 1.3*, and G are byte for byte the rows of the committed table `tests/target/bench_images_r0546.txt` (built from `14cceab0`), kernel8.img and ELF (`flip_images_vs_committed_acc0cd23.out`; F *State of the Art* is `3ad0408d…`, 933,076 bytes).
- **The calibration image of this sitting**, the rebuild from `66d4240f` in `build-r0546-restart/build-r0546-cal`, is still `87f1d3c43de095cb718801bbf0d32cc54969533e26c0515c6a46f49dac9bfb52` (`restart_cal_sha256.out`); nothing here touched it. The probe image `build-r0534-probe-rpi4/kernel8.img` is still `e08a9850…`, 615,372 bytes.
- **D1-D5 unchanged:** section 3 (their rows reproduce the committed table byte for byte).
- **`-Werror`:** D1-D7 built under `-Wall -Wextra -Werror` (the build script checks the flags of each).
- **The host `verify` on a clean clone of `acc0cd23`** (`git clone --no-hardlinks`, detached, status clean; `cmake -B build-verify -S . -DCMAKE_BUILD_TYPE=Release && cmake --build build-verify -j3 --target verify`, `TMPDIR` in the scratch directory; `verify_acc0cd23_summary.out`): **exit 0, `=== RESULT: ALL CHECKS PASSED ===`, in one run.** 47,110 lines, 32,264 `[PASS]` lines (the same count as part B's run at `14cceab0` and the earlier rounds'), and the 20 lines that print `[FAIL]` are the mutant runners' quoted expected failures, the same 20 as `ff610562`'s once the numbers are normalised. Among the checks that read the files this round edits: `check_cores_default.sh`, `check_smp_release.sh` (smp_entry.S), `check_smp_flip.sh`, `check_smp_barrier.sh`, `check_flip_mbox.sh`, `check_interlace_gating.sh`, `check_component_observation.sh` (main.c, guest.c, am_fb_rpi4.c), each also run by name before the first commit.
- **Run by name, outside `verify`**, because `ks_cut`, `fb_on_frame`, `kernel_main` and the governor's branch gained lines: T-CUT against the clean clone's host library (`t_cut_acc0cd23.out`: 14 PASS, every expectation holds; `t_cut_mutants_acc0cd23.out`: all 6 mutants killed), `mutate_interlace_gating_r0546.sh` (every mutant killed) and `check_flip_mbox.sh --selftest` (every row as declared).

## 8. The deviations, and what is judged

- **Outside ADR-0084's numbers by design**, as D1-D5 were: D6 and D7 carry D2's `H_guard` (12,000 us) and phi (0), not annotation A-1's. A-1's own rule makes a number changed after a capture of sitting (b) exists a finding, not an edit; these kernels are that finding's instruments, and A-1 stays suspended since the firmware changed (`docs/gate4_sd_restart.md` section 4).
- **Core 3 used** (ADR-0084 D1.1, "core 3 idle"): for D7's watchdog only, disclosed to Francesco with option (a) and covered by his "a". No other image branches core 3 out of `smp_idle` (`check_core3_watch.py` C5 checks D7's one branch; the build checks that D6 has none).
- **D7 prints from core 3 when core 0 has stopped**, which ADR-0084 D7.4 (nothing but core 0 prints) does not allow in a product image; a diagnostic kernel only.
- **The declared HAL list gains five files** (`guest.c`, `flip_diag_pace.c/.h`, `flip_diag_watch.c/.h`), a recorded deviation from SPEC 12.1's list for research images: every line they add is under `AM_CORES_FLIP_DIAG_PACE` or `AM_CORES_FLIP_DIAG_WATCH`, or in a unit only D6 or D7 compiles.
- **Option (a)'s sitting reads no D12.4 row.** Nothing is judged on D6 or D7: whether each reaches t = 120 s, where D7's core 0 stopped, and what core 3 printed only locate the defect. What follows (a fix, the cut kept off, options B-F) is Francesco's decision.
- **`AMINDS_FLIP_DIAG` stays in the tree until that decision**, OFF everywhere; its removal or retention is settled at the freeze together with the declared patch's re-cut (D8.5).

## 9. The firmware copy (names and fields only)

`/home/francesco/aminds-target-images/fw-2026-10-06/` holds the two files Francesco put on the new card:

| file | bytes | sha256 |
|---|---|---|
| `start4.elf` | 2,298,912 | `560ead37044d849325755d3684ac1f74654b3ce6450604a42df6dd832cda9ede` |
| `fixup4.dat` | 5,510 | `d181d5055daebac22513d6904fa9ce21d1e99b852cc391af095ade6f0b45c400` |

`start4.elf`'s build-id fields: `VC_BUILD_ID_TIME: Sep 14 2026 14:49:30`, `VC_BUILD_ID_VERSION: a86983925695a7e63166327d7c002d64040ed31d (clean)`, `VC_BUILD_ID_VARIANT: start`, `VC_BUILD_ID_PLATFORM: raspberrypi_linux`, `VC_BUILD_ID_BRANCH: HEAD`. The new card's captures print `sd: fw=1789397370`, which is 2026-09-14 14:49:30 UTC: the same build. ("del 6 ottobre" is the file's date on his PC, not the build.) Whether its stub still matches `raspberrypi/tools` `fc0e73c1` is the probe's to say, at boot 1.

## 10. The run sheet

`docs/run_sheet_final_diag.md`, in Italian, for Francesco. It covers:
- the card as it is: the new card, the 6 October firmware (2026-09-14 build), `config.txt` from `main`, no `armstub*.bin`;
- **boot 1, the probe** `r0534-probe` (`e08a9850…`), capture `r0546_f1_probe.log`, stop at `*** R0374 PASS` or 30 s of silence; a hanging probe stops the sitting;
- **boot 2, the calibration**, sitting (a) repeated with the rebuilt `87f1d3c4…` image from `build-r0546-restart/build-r0546-cal` (checked by sha256 today), three photos per step 1-20 into `logs/r0546_r_foto/`, step 0's six screens noted, capture `r0546_f2_cal.log`;
- **boot 3, D7**, *State of the Art* to t = 120 or the stop, and **after a stop 15 s more before powering off** for core 3's dump, capture `r0546_f3_d7_sota.log`;
- **boot 4, D6**, *State of the Art* to t = 120 or the stop, capture `r0546_f4_d6_sota.log`;
- the questions: which boots, for each kernel the stop and its t, the picture and the music, whether `[R0546 WD]` lines came, step 0's screens, the firmware.

Nothing is judged.
