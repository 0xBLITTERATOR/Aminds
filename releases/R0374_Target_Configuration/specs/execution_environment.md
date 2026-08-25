# Specification — The Target Execution Environment

Normative for R0374 and for every later release that runs on the
reference platform.

## S-1 — Exception level

`boot.S` reads `CurrentEL`, preserves it in `x19` for reporting, and
**settles at EL1**. If entry was at EL2 it drops through `eret` after
setting `HCR_EL2.RW` (EL1 is AArch64), enabling `CNTHCTL_EL2.EL1PCTEN`
and `EL1PCEN`, zeroing `CNTVOFF_EL2`, and writing a **known**
`SCTLR_EL1` (`0x30D00800`: RES1 bits set, MMU, caches and alignment
checking all off).

Nothing is inherited from firmware. The entry level is reported over
UART; it is a fact to establish, not to assume.

The generic-timer configuration is done here and not later because EL2
is unreachable once the drop has happened. That is a constraint, not
anticipation.

## S-2 — Why the page tables are not optional

Arm, *"Learn the architecture — AArch64 memory attributes and
properties"* v2.0, verbatim:

> *"When the MMU is disabled, all memory accesses are treated as
> Device-nGnRnE memory type."*
> *"The data cache has no effect when the MMU is disabled."*

`am_machine_t` is 1,310,912 bytes. With the MMU off, every load and
store across it is non-gathering, non-reordering, unbuffered DRAM
traffic whatever `SCTLR_EL1.C` says. **The translation tables are the
mechanism by which the data cache becomes reachable at all**, not an
optimisation layered on top of it.

Host-platform ground truth is Manifest §4.3.1 as amended 2026-08-25.

## S-3 — The map (normative)

Flat identity: virtual equals physical everywhere. 39-bit VA through
`TTBR0_EL1`, 4 KiB granule, `TTBR1` walks disabled (`TCR_EL1.EPD1`).

| range | granularity | attribute |
|---|---|---|
| `0x00000000`–`0xBFFFFFFF` | three 1 GiB blocks | Normal, Inner/Outer WB, Inner Shareable |
| `0xC0000000`–`0xFDFFFFFF` | 2 MiB blocks | Normal, as above |
| `0xFE000000`–`0xFFFFFFFF` | 2 MiB blocks | **Device-nGnRnE**, PXN, UXN |

The fourth gigabyte is split into 2 MiB blocks because it contains both
RAM and the BCM2711 peripheral window, and a 1 GiB block cannot describe
both.

**`MMU_DEVICE_BASE` is `0xFE000000` and the PL011 is inside it.**
Getting that one boundary wrong is the single most likely way for this
release to produce silence, which is why the boot trace's marker 4 sits
immediately after the MMU enable: it is the first output produced
through the new attributes.

`MAIR_EL1` carries exactly two attributes — index 0 Device-nGnRnE
(`0x00`), index 1 Normal WB (`0xFF`). Every descriptor sets the Access
Flag; without it every access faults.

## S-4 — Cache maintenance before enabling

The data cache is **cleaned and invalidated** by set/way across every
level `CLIDR_EL1` reports, then TLBs and the instruction cache are
invalidated, before `SCTLR_EL1.M|C|I` are set.

Cleaned, not merely invalidated: the firmware loaded `kernel8.img` into
DRAM with its own caches on, so lines belonging to this image may still
be dirty. A bare invalidate would discard them and execute a partially
stale image.

## S-5 — The machine model is not modified, ever

`src/machine/` and `include/aminds/` are compiled unmodified. The
freestanding environment supplies what a `-nostdlib` link lacks:
**`memset`, `memcpy` and `snprintf`, and exactly those three** — the set
is measured with `nm`, not assumed.

`snprintf` supports only what `am_cpu_dump_state` asks for: zero-padded,
width-specified, uppercase 32-bit hexadecimal, and literals. It returns
the length that *would* have been written, because the caller checks
`written >= buffer_size`. **Any other conversion fails loudly** — a
`<?fmt>` marker in the output and a negative return, which the caller
turns into `AM_ERROR_INVALID_ARGUMENT`. It never prints something
plausible instead (Manifest §7.2).

## S-6 — Machine instances live in `.bss`

ADR-0016 C10, now linked rather than merely written: `g_machine` is
static storage. The 16 KiB stack `link.ld` reserves could not hold it.

`__bss_start` and `__bss_end` are both 8-byte aligned so
`bss_clear_loop` can neither overrun nor under-clear, and the image
checks assert both bounds and the size.

## S-7 — The boot trace is a deliverable

Eight stages announce themselves over UART0. **Where the output stops is
the diagnosis**, and the validation report carries a first action for
every stop point.

This replaces staging the work across configurations, which Francesco
struck out: a configuration built only to be measured and discarded
teaches nothing the architecture had not already settled, whereas a
final configuration that localises its own failures teaches exactly what
is needed.

One consequence is normative: **`AM_ERROR_ALREADY_INITIALIZED` from
`am_machine_init` means the `.bss` clear failed.** `am_machine_init`
cannot distinguish "genuinely already initialized" from "storage never
zeroed". Without that named in the diagnosis table, the subtlest failure
in the release would look inexplicable. The program prints the
explanation itself when it happens.
