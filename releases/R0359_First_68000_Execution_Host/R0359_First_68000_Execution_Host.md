# Release R0359
## First 68000 Execution — Host-Side (Debian ARM64)

**Release ID:** R0359 · **Status:** FROZEN (Gate 5, 2026-08-24)
**Track:** validation of the completed CPU Architecture + Memory
System stack against REAL compiled MC68000 binaries, host-side only ·
**Manifest** 1.3 · **Roadmap** 1.3
**Authority:** Francesco's written release request of 2026-08-24
("Richiesta di Release — Prima Esecuzione 68000 su Aminds").
**Scope fence (from the request, restated):** no `src/hal/rpi4/`, no
physical Raspberry Pi 4 (a separate, later Release reuses these
binaries there); no Custom Chipset anticipation (no Paula, no
historical SERDAT); no changes to the ratified ADR-0016 map.

# 1. Gate 0 — the I/O channel decision (required by the request)

**DECIDED: TRAP #15 hostcall, serviced by the RUNNER.** The request
offered two options and asked for an explicit decision after seeing
the codebase, deferring to Francesco only if neither was clearly
preferable. The codebase inspection makes the recommended option
clearly preferable, so it is adopted and the reasoning recorded:

1. **Zero changes to src/machine.** The machine model does NOT learn
   about the host: the guest executes a REAL `TRAP #15` through the
   completed exception mechanism (frame push through the timed path,
   vector fetch at $BC, handler entry, `RTE` return), and the HOST
   RUNNER - a validation tool outside the machine model, exactly
   where Manifest Sec 15.7 wants it - observes the handler entry and
   services the call. The "dispatcher already writes to stdout"
   phrasing of the option is implemented as runner-side servicing for
   precisely this reason: host I/O inside the historical CPU model
   would be a compatibility hack under Sec 7.2.
2. **Every guest memory access flows through the ratified map** with
   real arbitration and timing. The MMIO alternative would intercept
   accessor calls in the runner binary (the --wrap lever), bypassing
   the model for those accesses and requiring a test-only scoping
   note against the just-closed map. Nothing of the sort is needed.
3. **Deep validation for free**: every printed character exercises
   TRAP entry + RTE - thousands of real exception round-trips driven
   by real compiled code.

The MMIO option is NOT adopted; no reserved address exists; the map
is untouched.

# 2. The hostcall micro-ABI (spec Sec 2, normative)

TRAP #15 = "emit the character in D0.B". Exit = `STOP #$2700` (the
historical instruction, already modelled - R0353), detected by the
runner as `cpu.stopped`. Vector 47 ($BC) is installed BY THE GUEST's
own startup code, pointing at the fixed stub $000FFC containing one
`RTE` - so even the vector write is real 68000 execution.

# 3. Toolchain (verified, then installed - the request's first step)

No m68k toolchain was present. The session has no root: the official
Debian trixie packages (`gcc-14-m68k-linux-gnu` 14.2.0, `binutils-
m68k-linux-gnu` 2.44, + deps) were downloaded with `apt-get download`
and extracted user-space (`dpkg -x`) into `~/m68k-cross/root/usr` - a
user-level install of distribution packages, recorded here as such.
The request's example name was `m68k-elf-gcc`; the Debian-native
equivalent `m68k-linux-gnu-gcc` is used with `-m68000 -ffreestanding
-nostdlib` and a project linker script, which makes the libc/ABI
difference irrelevant. **libgcc is deliberately NOT linked**: its
default multilib may contain 68020+ encodings; the 32-bit mul/div
helpers gcc emits calls to (`__mulsi3`, `__udivsi3`, ...) are provided
by the release's own pure-C shift-add `runtime68k.c`, so every byte of
guest code is compiled -m68000 from sources in this repository.

# 4. The attachment, disclosed

`cpu_test_suite.c` was referenced as attached but did not reach the
filesystem (searched: repo, home, /tmp, Downloads). Rather than block,
the suite was RECONSTRUCTED faithfully from the request's own
specification - 11 arithmetic/algorithmic tests over the 8 named
algorithm families (factorial x2, Euclid x2, sieve x2, quicksort, LCG,
Ackermann, 16.16 fixed point, Bresenham), golden values computed
independently and recorded in specs/, streaming per-test PASS/FAIL on
stdout, `uart_putc()` in the TRAP #15 form the request itself
prescribed for the recommended option. **If Francesco's original file
differs, it is a drop-in replacement** (same channel, same build
flags); the reconstruction is flagged here so the substitution is his
call, not silently assumed away.

# 5. Gate trail — executed

Gate 0: the channel decision above + toolchain verification and
user-space installation. Gate 1: specs/execution_semantics.md
(binding). Gate 2: N/A — no new machine architecture (the machine
model is UNTOUCHED; everything new is guest code and a host-side
validation tool, Sec 15.7 territory). Gate 3: main session; the
session model changed to Opus partway through at Francesco's own
`/model opus`, above the policy's default — recorded per rule 14.
**Gate 3 was SUSPENDED mid-flight** under the Concurrent Release
Protocol when the static decode audit found 46 undecoded instructions
in the first binaries; R0360 was opened, implemented and frozen, and
this Release then resumed against the extended decoder (its two
binaries were NOT rebuilt — same bytes, new decoder).
Gate 4: both guests built from source by the `execution68k` target and
executed inside `am_machine_t`; both outputs byte-compared against
their goldens by the target itself; `verify` PASS 118/118 with zero
warnings. Gate 5: frozen 2026-08-24. Target: N/A (explicitly — the
Raspberry Pi 4 repetition is its own future Release, and Bare-Metal
Target Validation remains Francesco's alone).

# 6. Results — the first 68000 execution in Aminds

**Program 1 (smoke):** `AMINDS 68000 OK` on the process stdout, after
85 instructions and **757 CCK** of modelled machine time. Sixteen
characters, sixteen real `TRAP #15` exception entries and `RTE`
returns through the completed exception mechanism.

**Program 2 (the suite):** **11/11 PASS**, byte-identical to the
golden report, after **224,517 instructions** and **1,026,552 CCK**
(≈0.147 s of A500 time at 7.09 MHz PAL). Every golden value was
computed independently of the guest implementation and recorded in
specs/ before the first run.

```
AMINDS 68000 CPU TEST SUITE
TEST 01 factorial-iter-12: PASS      TEST 07 quicksort-checksum: PASS
TEST 02 factorial-rec-10: PASS       TEST 08 lcg-1000: PASS
TEST 03 gcd-1071-462: PASS           TEST 09 ackermann-3-3: PASS
TEST 04 gcd-240-46368: PASS          TEST 10 fixed16.16-muldiv: PASS
TEST 05 sieve-count-1000: PASS       TEST 11 bresenham-0-0-11-7: PASS
TEST 06 sieve-sum-100: PASS          RESULT: 11/11 PASS
```

What that exercises end to end: the historical reset sequence through
the ROM overlay (R0357), vector fetches on the timed bus (R0352), the
ratified address map with per-window access classes (R0355/R0356),
deep recursion on a real stack (Ackermann(3,3) = 61), 32-bit multiply
and divide through compiled helper routines, ~15,000 TRAP/RTE pairs,
and the CCK master clock counting every bus cycle of it (R0325).

# 7. Disclosures

1. **The runner services the hostcall, not the CPU model.** `TRAP #15`
   is executed for real; `am68k_host_run` observes the handler stub's
   pc and performs the I/O. No host knowledge exists inside
   src/machine (Sec 15.7, Sec 7.2).
2. **The toolchain is a user-space install** of official Debian trixie
   packages (no root available): `apt-get download` + `dpkg -x` into
   `~/m68k-cross/root/usr`. CMake finds it through the cached
   `M68K_TOOLCHAIN_ROOT`; without a toolchain the `execution68k`
   target simply is not defined and everything else builds unchanged.
3. **libgcc is not linked**; `runtime68k.c` provides `__mulsi3`,
   `__udivsi3`, `__divsi3`, `__umodsi3`, `__modsi3` as plain
   shift-add/shift-subtract C, so every guest byte is compiled
   `-m68000` from sources in this repository.
4. **`verify` is deliberately NOT extended** with `execution68k`: the
   mandatory gate must not depend on a toolchain outside the
   repository. The execution check is its own target.
5. **The attached suite was reconstructed** (Sec 4) — flagged for
   Francesco's substitution, not assumed away.
