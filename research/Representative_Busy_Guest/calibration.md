# The representative busy-machine timed guest (busy_real / busyreal68k)

**Charge:** ADR-0049 D6 — Lever B's (Q-DN-COST) pre-code prerequisite,
authored in PARALLEL with R0441's Gate 3 and **NOT gating it**. This is a
Research activity with its own record (this file); it changes no shipped
code. It is outside R0441's D8 change bounds and improves every future
RTF measurement, not only Lever B's.

**Authoring session:** 2026-09-07, on the release branch
`release/r0441-display-16bpp` (co-located with R0441's Gate 3 for
convenience; it is a distinct, parallel deliverable). Host: Debian
aarch64, gcc 14.2.0 host / arm-gnu m68k cross toolchain
(`M68K_TOOLCHAIN_ROOT=/home/francesco/m68k-cross/root/usr`).

## What it is, and why

`tests/execution/busy_real.c` is `tests/execution/busy.c`'s sibling. The
existing busy guest (busy68k) opens a one-bitplane display but writes
`BPL1MOD = 0`: a lores line fetches 40 bytes (DDF $38..$D0 = 20 words) and
the pointer is never rewound, so from the fifth open line the fetches run
into zeroed chip RAM and the displayed playfield is **uniform COLOR00
(code 0)**. Denise's colour shortcut `den_pf_quiet` is therefore active
for most in-window periods (R0439 Gate 3, finding F-2). Every `den_tick`
cost measured on busy68k — including the **194 cyc/CCK** figure Lever B is
scoped against — was measured on that DEGENERATE playfield and
**understates a real bitmap** (ADR-0049 D6).

`busy_real.c` fixes exactly that, with the minimal change D6 names:

```
BPL1MOD = -40   (0xFFD8, two's complement)
```

A modulo of −40 rewinds the pointer by exactly one line's fetch every
line, so **every open line re-fetches the same 40 REAL bytes** of
`build_bitplane`'s pattern (`0xF00F ^ i*0x1111`, which carries code-1
pixels), instead of advancing into zeroed RAM. The playfield is a genuine
non-uniform bitmap on every open line, so `den_pf_quiet` does not engage
for in-window periods and Denise pays its real per-clock playfield cost —
the workload Lever B's in-window `den_tick` re-measure requires.

## The change is exactly one register value — verified, not asserted

Both guests were compiled (`-DDELAY_CAL=707470u`, the same
`M68K_CFLAGS`, the same crt0/runtime/link.ld) and their binaries
compared byte for byte:

```
cmp -l build/busy68k.bin build/busyreal68k.bin
  225   0 377      (offset 224: 0x00 -> 0xFF)
  226   0 330      (offset 225: 0x00 -> 0xD8)
```

**Exactly two bytes differ**, and they are the `BPL1MOD` immediate
`0x0000 → 0xFFD8` (−40). No other byte of the program changed: `busy_real`
is `busy.c` with precisely the intended one-register edit and nothing
else. (The source files differ in comments too; the compiled code does
not.)

## Calibration — DELAY_CAL unchanged, and why that is correct

`BPL1MOD` alters only the fetch ADDRESS, never which bus slots the
bitplane DMA steals: the fetch timing, the CPU-slot contention and
therefore the modelled colour-clock timeline are identical to busy68k.
`den_pf_quiet` is a HOST-CPU shortcut, not a timing difference — it never
changes the CCK count. So the same `DELAY_CAL = 707470` that busy68k uses
was expected to land the same twenty-line spacing, and it does, measured
on the model (build/, Debug/-O0, `am68k_timed_check`):

| | busy68k | busyreal68k |
|---|---|---|
| line interval (typical) | 7,093,686–7,093,708 cck | **identical** |
| 20-line total | 134,784,170 cck | **134,784,170 cck** |
| steps | 26,885,971 | **26,885,971** |
| within tolerance (±709) | yes (−104 centred) | **yes (−104 centred)** |

No recalibration was needed. The interval centres 104 CCK from two
seconds and the twenty-line total is 1,567 CCK (0.001%) from rulez.c's
134,782,603 — so the representative busy guest runs the SAME Amiga time as
the idle and (degenerate) busy guests, and their wall clocks compare
like-for-like.

## The golden

- **File:** `tests/execution/frozen/busyreal68k.golden` (committed).
- **sha256:** `5b1cb0db25e1c8dc5a911f3bf6c65f2dac0ee1038a9ad6c4d5f686dfbcbac7c8`
- It is the deterministic portion of the `am68k_timed_check` output (the
  twenty checkpoint lines + the summary line), excluding the
  host-dependent wall-clock/NOTE/RESULT lines — the same shape as
  `busy68k.golden`.
- **It is byte-identical to `busy68k.golden`.** That is expected and is
  itself the evidence that the change is timing-invariant: the two guests
  produce the same modelled timeline, and the ONLY difference between them
  — the real vs degenerate playfield — is invisible in the CCK count and
  visible only in the host/board cycles Denise burns per colour clock,
  which is precisely what Lever B measures.
- **CMake:** built by the `busyreal68k` target (mirrors `busy68k`),
  DELAY_CAL=707470, DELIBERATELY outside `verify` (it needs the m68k
  cross toolchain and ~a minute of wall clock, like busy68k/timed68k).

## What is done here, and what is explicitly NOT

**Done (D6's deliverable):** the guest is authored, its single-register
divergence from busy68k is verified, its DELAY_CAL is confirmed against
the frozen `am68k_timed_check` harness, and its golden is committed.

**NOT done, by design — Lever B's own next step, not this charge's and
not R0441's:** the QUANTITATIVE re-measure of `den_tick`'s in-window cost
(cyc/CCK) on this guest. D6 requires Lever B to stay **CLOSED TO CODE**
until that number exists; producing it is the first step of Lever B's own
ADR, and its authoritative form is the per-class PMU profile on the
reference Pi 4 — **Francesco's bare-metal session** (§34.5), which this
session cannot and does not perform. The `den_pf_quiet`-disengagement on
this guest is structurally certain (non-zero re-fetched bitplane, exact
one-line rewind), but its cost consequence is a measurement, and that
measurement is the board's. No number is guessed here.

## Status

Representative busy guest: **AUTHORED, CALIBRATED, GOLDEN COMMITTED.**
Lever B (Q-DN-COST): **remains closed to code** — its pre-code
`den_tick` in-window re-measure on this guest does not yet exist. B's ADR
is drafted only after that number is in hand.
