# R0374 — The Target Configuration

**Status:** **FROZEN — VALIDATED ON HARDWARE 25/08/2026.**
**Date:** 2026-08-25 — **New ADR:** none.

## 1. What this closes

`aminds_machine` had **never been compiled for bare-metal AArch64, let
alone executed on the reference platform.** R0123 validated a PL011 UART
echo loop on 2026-08-18; the **250 releases since** all carry
`target/NOT_APPLICABLE.md`, while the model grew from a reset sequence
to 55,096 lines with a timed bus and a historical memory map.

R0374 links the machine model into `kernel8.img`, boots into the final
execution environment, and runs `am_machine_init`, `am_memory_load_rom`
and `am_machine_reset` on the target.

## 2. Gate results, before anything was modified

**§2.1 — the cross toolchain is present.** Arm GNU Toolchain 15.2.Rel1
at the hardcoded path: GCC 15.2.1 20251203, binutils 2.45.1. Nothing is
on `PATH`; that absolute path is the only way this build finds a
compiler.

**§2.2 — the chain was reconstructed first**
(`specs/build_chain_reconstruction.md`). It found something the brief
did not name:

> The host build sets `CMAKE_C_STANDARD 17`. The bare-metal build set no
> `-std=` at all, and **GCC 15 defaults to C23**. 55,096 lines validated
> across 373 releases as C17 would have been compiled as a different
> language under `-Werror` — and the obvious "fix" for the resulting
> errors would have been to edit `src/machine`, violating §7's zero-diff
> for a reason that is not in the code at all.

That is precisely the failure mode the gate exists to prevent, and it
was found by reading the composed command line rather than the
`add_compile_options` call.

## 3. Two corrections to the brief, measured

**§3.3(e) expected new warnings at `-O2`. There are none.** All six
`src/machine` translation units compile clean under
`-Wall -Wextra -Werror` with GCC 15.2.1, at `-O2`, in both C23 and C17.
The brief cited R0364 as the precedent for taking such warnings
seriously; the expectation is recorded as not borne out rather than
quietly dropped.

**§3.3(b)'s "the explicit sites are the smaller half" is not true here.**
Disassembled at `-O2`: 6 `memset` and 1 `memcpy` call sites, against 6
and 1 explicit in the source. The compiler emitted none of its own. The
architectural point stands — a freestanding environment must supply them
regardless — but the count does not.

**§3.3(d)'s `.bss` figure was low.** `am_machine_t` is exactly
1,310,912 bytes as stated, but the machine objects carry **131,080 bytes
of `.bss` before any instance exists** (ADR-0018's dispatch index).
Measured in the linked image: **1,453,592 bytes**, ≈1.39 MiB, not 1.25.

## 4. The freestanding surface is exactly three symbols

Measured with `nm`, not assumed: `memset`, `memcpy`, `snprintf`.
Nothing else in the machine model reaches outside itself.

All three live in `src/hal/rpi4/freestanding.c`, **so that
`am_cpu_dump_state` compiles and links unchanged.** The brief's v2
offered three options for `snprintf`, two of which modified
`src/machine`; supplying the function is the only one compatible with a
literal zero-diff, and the brief's own v2.1 correction says so.

`snprintf` was checked against the host's, on the exact format
`am_cpu_dump_state` uses: **byte-identical across 20,000 random CPU
states, and identical truncation semantics and return values across
buffer sizes 0–80.** An unsupported directive returns −1 and emits
`<?fmt>` — loud, never plausible.

## 5. The execution environment

`boot.S` gained exactly one thing: settling the exception level. It
reads `CurrentEL`, reports it, and drops EL2→EL1 when needed, enabling
EL1 access to the generic timer on the way through because EL2 is
unreachable afterwards.

Everything else — translation tables, memory attributes, MMU and caches
— is built in C in `mmu.c`, where it is far more legible and where
assembly buys nothing once `.bss` is clear and a stack exists.
`specs/execution_environment.md` is normative.

**The claim the release rests on was verified first.** Arm's own
*"AArch64 memory attributes and properties"* v2.0: *"When the MMU is
disabled, all memory accesses are treated as Device-nGnRnE memory
type"*, and *"The data cache has no effect when the MMU is disabled."*
It does not contradict §3.2; it states it more directly than §3.2 did.

Francesco approved adding the **Arm Architecture Reference Manual for
A-profile (DDI 0487)** and **BCM2711 ARM Peripherals** to Manifest
§4.3.1 as host-platform ground truth, with a normative boundary: they
carry no authority over Amiga or MC68000 behaviour.

## 6. The result is designed to be unmistakable

With no ROM loaded, the reset vectors read zero, every register prints
`00000000`, and **a machine that did nothing at all would look almost
the same**. So the release loads a synthetic ROM image and prints
`SSP=00071234 PC=00FC5678` — values that can only have arrived by
running the reset through the timed bus, the overlay and the ROM window
— alongside `cck=20`, `am_machine_reset`'s documented deterministic end
state.

Three outcomes that would otherwise look alike are now distinguishable,
and the validation report states all of it **before** the run.

## 7. Verification

- Bare-metal image checks: **14 of 14 `[PASS]`**, including three new
  ones — `.bss` size and alignment, `_stack_top`, and that `memset`,
  `memcpy` and `snprintf` resolve locally and do not call themselves.
- **Zero undefined symbols in the linked image.**
- **§7 zero-diff: `git diff` on `src/machine/` and `include/aminds/` is
  literally empty.**
- Host floor held: **25,446 PASS, zero FAIL**, Release configuration
  clean with zero warnings, MCL68 at `ALL_DONE` on 1,611,724
  instructions.

## 8. Registered, not done

- **One linker warning**, `LOAD segment with RWX permissions`. `link.ld`
  uses one flat segment, which is what a bare-metal image with no loader
  wants. Separating them is not required by the port (§8).
- **No `-mcpu=cortex-a72`.** The build targets the generic AArch64
  baseline. Recorded; changing it is a performance decision with its own
  measurement, not something to bundle here.
- **`-O2`, not `-O3`.** Raising it further is a separate, later
  decision.

## 9. Bare-Metal Target Validation: **PASSED**

Performed by Francesco on physical Raspberry Pi 4 hardware, 25/08/2026.
The full capture is in `target/validation_report.md` §6. Every checkbox
carries `[PASS]`, and the "anything unexpected" box is **empty**.

Observed, and matching the expectations this release wrote down *before*
the run:

```
[BOOT] 1-2 entry reached, .bss cleared; firmware entry EL=2, running at EL1
[BOOT] 4 MMU and caches ENABLED - this line came through the new mapping
[BOOT] 6 am_machine_init  -> AM_OK
[BOOT] 7 am_memory_load_rom -> AM_OK
[BOOT] 8 am_machine_reset -> AM_OK
USP=00000000 SSP=00071234 PC=00FC5678 SR=2700
cck=20  hpos=20  vpos=0  frame=0
*** R0374 PASS ***
```

**What each of those lines actually establishes**, since the point of
the synthetic ROM was to make them mean something:

- **`EL=2`, running at EL1** — the firmware entry level was a fact to
  establish, not to assume. It is now established and recorded: the Pi 4
  firmware enters at **EL2**, and `boot.S`'s drop worked.
- **Marker 4 printed** — the MMU and both caches came on and *output
  survived the change of translation regime*. The PL011 window at
  `0xFE000000` is correctly Device-nGnRnE. This was named in advance as
  the single most likely way for the release to produce silence.
- **`SSP=00071234`, `PC=00FC5678`** — these values could only arrive in
  those registers by the CPU performing its two reset vector fetches as
  real timed bus cycles, through the overlay, through the ROM window, on
  the target. Without the synthetic ROM every register would have read
  `00000000` and a machine that did nothing would have looked the same.
- **`cck=20  hpos=20  vpos=0  frame=0`** — `am_machine_reset`'s
  documented deterministic end state, reached on hardware exactly as on
  the host.

**251 releases after the model began, and 250 after the only previous
target validation, `aminds_machine` has run on the reference platform.**
