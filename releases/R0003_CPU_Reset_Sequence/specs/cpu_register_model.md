# Technical Specification — CPU Register Model
Release: R0003_CPU_Reset_Sequence

## Objective
Define the MC68000 register file introduced by this Release, and why
its shape is what it is.

## Register file

```c
typedef struct am_cpu {
    int initialized;

    uint32_t d[8];    /* D0-D7 */
    uint32_t a[7];    /* A0-A6 */
    uint32_t usp;      /* User Stack Pointer */
    uint32_t ssp;      /* Supervisor Stack Pointer */
    uint32_t pc;       /* Program Counter */
    uint16_t sr;       /* Status Register: system byte + CCR low byte */
} am_cpu_t;
```

Source: Motorola MC68000 Family Programmer's Reference Manual —
Authorized Technical Ground Truth per Manifest Sec 4.3.1.

## Why `a` has 7 entries, not 8

A7 is not a physical register distinct from USP/SSP on the MC68000: it
is an alias. When the Supervisor bit (`S`, bit 13 of `SR`) is set, "A7"
refers to the Supervisor Stack Pointer; when clear, it refers to the
User Stack Pointer. Storing both `usp` and `ssp` explicitly, and
leaving `a[]` at 7 entries (A0-A6), models this correctly instead of
inventing an eighth address register that would need to be kept in
sync with two other fields.

## Why no `am_cpu_get_a7`/`am_cpu_set_a7` accessor exists yet

Nothing in this Release addresses A7 logically: the RESET sequence
(see `reset_exception_sequence.md`) sets `ssp` directly from the reset
vector and never touches "A7" as a general operand. Adding accessor
functions now, with no caller and no test that needs them, would be
speculative complexity ahead of actual need (Manifest Sec 4.6) and
would smuggle a second concept into a Release whose one architectural
concept (Roadmap Sec 10) is the RESET sequence. They are added by the
Release that decodes instructions and genuinely needs to resolve A7 at
runtime.

## Status Register layout

```
Bit 15  T   Trace
Bit 13  S   Supervisor
Bits 10-8  I2-I0  Interrupt Priority Mask
Bits 7-0   CCR (X N Z V C, from bit 4 down to bit 0)
```

Named as `#define` masks over a plain `uint16_t`
(`AM_CPU_SR_TRACE`, `AM_CPU_SR_SUPERVISOR`, `AM_CPU_SR_IPL_MASK`,
`AM_CPU_SR_IPL_SHIFT`), not C bitfields — bitfield layout and bit
order are implementation-defined by the C standard, which would
conflict with this project's determinism and reproducibility
requirement (Manifest Sec 4.4) on a preservation project.

CCR bit masks (X/N/Z/V/C) are deliberately not yet defined: no
instruction in this Release sets or reads them (RESET does not affect
the CCR bits — see `reset_exception_sequence.md`). Defining unused
constants now would be a speculative constant ahead of need (Manifest
Sec 4.6); they are added when an instruction that actually manipulates
them is implemented.

## Why fixed-width `<stdint.h>` types, not `int`/`unsigned long`

`int` and `long` have platform-dependent width in C. A preservation
project modeling a processor with precisely defined 8/16/32-bit
registers must use types whose width is guaranteed identical on every
host and every target platform (Manifest Sec 4.4, Sec 13.6 platform
portability) — `uint32_t`/`uint16_t` guarantee this; `int`/`unsigned
long` do not.
