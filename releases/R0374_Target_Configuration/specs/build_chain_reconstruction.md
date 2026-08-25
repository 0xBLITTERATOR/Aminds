# R0374 — The bare-metal build chain, as it exists today

**Gate 0/1 artefact, required by the campaign brief §2.2, produced
BEFORE any file was modified.** Its purpose is to make it impossible to
mistake a build-system problem for a code problem and then "fix" the
code.

Everything below is **what is actually there**, read from composed
command lines and from the tools themselves — never inferred from a
comment or from an `add_compile_options` call.

## Gate §2.1 — the cross toolchain: **PRESENT**

At `$HOME/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin`,
which is the hardcoded default in `tools/rpi4-baremetal.toolchain.cmake`:

| tool | version |
|---|---|
| `aarch64-none-elf-gcc` | Arm GNU Toolchain 15.2.Rel1 (Build arm-15.86), **GCC 15.2.1 20251203** |
| `aarch64-none-elf-objcopy` | GNU objcopy 2.45.1.20251203 |
| `aarch64-none-elf-objdump` | GNU objdump 2.45.1.20251203 |
| `aarch64-none-elf-readelf` | GNU readelf 2.45.1.20251203 |

No `aarch64-none-elf-*` tool is on `PATH`; the toolchain file's absolute
path is the only way this build finds a compiler. That is worth knowing
before a machine migration, not after.

## The chain, stage by stage

```
src/hal/rpi4/CMakeLists.txt
  -> tools/rpi4-baremetal.toolchain.cmake
    -> aarch64-none-elf-gcc, flags AS COMPOSED (below)
      -> boot.S.obj, uart0.c.obj, main.c.obj
        -> link.ld  (ENTRY(_start), . = 0x80000)
          -> aminds_rpi4_boot.elf
            -> objcopy -O binary
              -> kernel8.img
                -> config.txt + SD boot partition + firmware -> 0x80000
```

## The composed compile line — verbatim

```
aarch64-none-elf-gcc -Wall -Wextra -Werror -ffreestanding -fno-builtin \
    -mgeneral-regs-only -MD -MT ... -o ....obj -c .../main.c
```

and the link:

```
aarch64-none-elf-gcc -nostdlib -T .../link.ld <objs> -o aminds_rpi4_boot.elf
```

**What is absent, and matters:**

- **No `-O` of any kind.** Confirmed from the composed line, exactly as
  the brief's §3.3(e) predicted. `src/hal/rpi4/CMakeLists.txt` also does
  not default `CMAKE_BUILD_TYPE`, unlike the root `CMakeLists.txt`
  (line 12), so nothing supplies one. **The current bring-up builds at
  `-O0`.**
- **No `-std=`.** See the finding below; this one is not in the brief.
- No `-mcpu` / `-march`: the build targets the generic AArch64 baseline,
  not Cortex-A72. Recorded, not changed — §8.
- No `-g`, no `-ffunction-sections`/`--gc-sections`.

## FINDING NOT IN THE BRIEF — the two builds compile different languages

| build | setting | `__STDC_VERSION__` |
|---|---|---|
| host (`CMakeLists.txt:8`, `CMAKE_C_STANDARD 17`) | C17 | `201710L` |
| bare-metal (no `-std=`) | GCC 15's default | **`202311L` — C23** |

55,096 lines of `src/machine` validated across 373 releases under C17
would be compiled as **C23** with `-Werror`. C23 is not a superset in
practice: `bool`/`true`/`false` become keywords, an empty parameter list
means `(void)`, and K&R declarations are gone.

**This is exactly the failure this gate exists to prevent.** Had the
model failed to compile and the cause not been understood, the obvious
"fix" would have been to edit `src/machine` — violating the campaign's
own §7 zero-diff requirement for a reason that is not in the code at
all.

**Resolution: the bare-metal build sets `CMAKE_C_STANDARD 17` to match
the host.** It is a build-file change, it is required by the port
(without it the target compiles a different language from the one every
prior release validated), and it touches nothing under `src/machine`.

## Measured: the model already cross-compiles clean

Run before designing anything, into a scratch directory, with the
repository unmodified — all six `src/machine/*.c` translation units,
with the bare-metal flag set plus `-I include`:

| configuration | result |
|---|---|
| default (C23), `-O2` | **6 compiled, 0 failed, zero warnings** |
| `-std=c17`, `-O2` | **6 compiled, 0 failed, zero warnings** |

This substantially de-risks §3.3(e). The brief expected new warnings at
an optimisation level this code has never seen, and cited R0364 as the
precedent for taking them seriously. **There are none** — at `-O2`,
under `-Wall -Wextra -Werror`, with GCC 15.2.1 rather than the host
compiler. That expectation is recorded as not borne out, rather than
quietly dropped.

## Measured: the undefined-symbol set is exactly three

From `nm` over the six cross-compiled objects, every undefined symbol
that is not another `src/machine` function:

| symbol | referencing objects |
|---|---|
| `memset` | 5 |
| `memcpy` | 1 |
| `snprintf` | 1 |

**That is the entire freestanding surface.** Nothing else in the machine
model reaches outside itself. The brief's §3.3(a) and §3.3(b) are
confirmed, and bounded.

## CORRECTION TO THE BRIEF — §3.3(b)'s "smaller half"

The brief states: *"The explicit sites are the smaller half. GCC emits
calls to `memset`/`memcpy` on its own … even under `-ffreestanding`,
and `-fno-builtin` does not prevent it."*

Measured by disassembling the six objects at `-O2`:

| symbol | explicit call sites in source | `bl` sites in the objects |
|---|---|---|
| `memset` | 6 | **6** |
| `memcpy` | 1 | **1** |
| `memmove` | 0 | **0** |

**At this optimisation level, with these flags, the compiler emitted no
calls beyond the explicit ones.** The explicit sites are not the smaller
half; they are the whole set.

The brief's architectural point still stands and is not weakened: a
freestanding environment must supply these regardless, the count is not
a contract, and it could change at a different `-O`. But the specific
claim is not true of this build, and the campaign says to record a
finding that is wrong rather than work around it.

*(The brief's table also lists seven rows for "seven explicit call
sites"; six of them are `memset` and the seventh is the `memcpy`. The
rows themselves are correct — every file and line number matches.)*

## CORRECTION TO THE BRIEF — §3.3(d)'s `.bss` figure

The brief says `.bss` grows "from nothing to 1.25 MiB", from
`am_machine_t` at 1,310,912 bytes.

`am_machine_t` is confirmed **exactly 1,310,912** bytes
(`am_memory_t` 1,310,744; `am_cpu_t` 92 — all three as stated). But the
six machine objects **already carry 131,080 bytes of `.bss` before any
machine instance exists**: ADR-0018's `g_dispatch_index`, 65,536 × 2
bytes, plus 8.

So the target `.bss` is on the order of **1.375 MiB**, not 1.25. Not a
problem on a 1 GB machine — but §3.3(d)'s whole point is that nobody has
looked, and looking found another 128 KiB.

## §3.3(d) — the `.bss` clear loop, checked as instructed

`link.ld` aligns `__bss_start` to 8 and places **no `ALIGN` before
`__bss_end`**, exactly as the brief says. `boot.S`:

```asm
bss_clear_loop:
    cmp     x0, x1
    b.ge    bss_clear_done
    str     xzr, [x0], #8
    b       bss_clear_loop
```

Analysed: with `__bss_end` not 8-aligned the loop **cannot under-clear**
— it keeps writing while `x0 < x1`, so the final store always covers the
last byte. It **can overrun by up to 7 bytes**.

What lies immediately after `__bss_end` is `ALIGN(16)` padding and then
the 16 KiB stack region, whose `_stack_top` is at the far end. The
overrun therefore writes zeros into the **deepest, unused end** of the
stack, at a moment when nothing is on the stack at all. Harmless in this
layout.

Harmless by accident is still harmless by accident. R0374 adds
`. = ALIGN(8);` before `__bss_end` so the property is a fact rather than
a coincidence — a `link.ld` change, which §3.5 lists as in scope.

## §3.3(c) — the floating-point guard, confirmed

`-mgeneral-regs-only` is in force, and `tools/check_rpi4_boot_image.sh`
fails the build on any FP/SIMD instruction. Re-verified independently:
**every `float`/`double` occurrence in `src/machine` is inside a
comment**, and a search for the identifiers outside comments returns
nothing. The guard is not weakened by this release; it is about to cover
55,096 lines more than it was written for.
