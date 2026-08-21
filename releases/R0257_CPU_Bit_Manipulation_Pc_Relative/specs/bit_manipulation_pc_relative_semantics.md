# Technical Specification — BTST PC-Relative Semantics
Release: R0257_CPU_Bit_Manipulation_Pc_Relative

## Objective
Derive the encoding, base-address computation, and CCR effects of
`BTST Dn,(d16,PC)` / `Dn,(d8,PC,Xn)` / `#<data>,(d16,PC)` /
`#<data>,(d8,PC,Xn)` precisely enough to implement and test them
without ambiguity, per Manifest Sec 4.2 ("Historical Accuracy Over
Convenience").

## Why BTST alone

PC-relative addressing (`(d16,PC)`, `(d8,PC,Xn)`) is READ-ONLY on real
68000 hardware — the processor computes an address relative to its
own program counter, a location a program is never expected to write
back to as part of normal execution. `BCHG`/`BCLR`/`BSET` always write
their destination (that is the entire point of a bit-modify
instruction); `BTST` alone only reads it. Confirmed directly from
Musashi's own `btst,8,r`/`btst,8,s` reference handlers: both are
generic templates the reference emulator instantiates across every
valid addressing mode, including PC-relative. No equivalent
instantiation exists for `bchg`/`bclr`/`bset`'s own handlers. This
Release's scope is therefore BTST-only.

## Encoding: mode/register field reused verbatim from LEA/PEA

Mode field `111`, register field `010` (PCDI) / `011` (PCIX) — the
same split already established by `AM_CPU_OPCODE_LEA_PCDI`/`LEA_PCIX`
(R0241) and `PEA_PCDI`/`PEA_PCIX` (R0242). The offset from the Dn-form
base is `(0b111 << 3) | reg`, i.e. `0x3A` (PCDI) / `0x3B` (PCIX).

Applied to the register-bit-number form's own Dn base (`0x0100`):
`MATCH = 0x013A`/`0x013B`, `MASK = 0xF1FF` (only the bit-number source
register, bits 11-9, is wildcarded — there is no address-register
field for a control addressing mode).

Applied to the immediate-bit-number form's own Dn base (`0x0800`):
`MATCH = 0x083A`/`0x083B`, `MASK = 0xFFFF` (fully fixed — the
immediate form has no register field of its own at all, matching its
own AI/DI/IX/AW/AL siblings' own `MASK = 0xFFFF` for AW/AL
established at R0256).

## PC-relative base address: LEA's/PEA's own formula, reused verbatim

`base = cpu->pc + 2u` — the address of the extension word actually
used for the displacement/index calculation, NOT the opcode address.
This is the exact formula `handle_lea_pcdi`/`handle_lea_pcix` and
`handle_pea_pcdi`/`handle_pea_pcix` already established at R0241/
R0242. No new addressing mechanism is introduced by this Release.

## The register form: base = pc + 2, no bit-number extension word

The bit number comes from a Dn register (`(opcode >> 9) & 0x07`), so
there is no bit-number extension word to read first. The FIRST (and
only) extension word is the displacement (PCDI) or brief index word
(PCIX), sitting at `cpu->pc + 2u` — exactly matching LEA's/PEA's own
`pc += 4` total (opcode word + one extension word). This is a direct,
unmodified reuse of LEA's/PEA's own R0241/R0242 finding — no new
derivation was needed here.

## The immediate form: base = pc + 4, re-derived from Musashi, not assumed

The immediate form's own bit-number extension word is read FIRST, at
`cpu->pc + 2u` — the ordering `BTST`'s own R0255/R0256 Memory `<ea>`
forms already established (bit-number word always precedes any
addressing extension word). This means the displacement/brief index
word — the SECOND extension word — sits at `cpu->pc + 4u`, not
`cpu->pc + 2u`. Naively reusing the register form's own `base = pc +
2u` for the immediate form would be WRONG: it would compute the
PC-relative offset from the bit-number word's own address instead of
the displacement word's own address, silently corrupting every
immediate-form PC-relative access.

This was confirmed BEFORE any code was written by reading Musashi's
own `m68ki_get_ea_pcdi`/`m68ki_get_ea_pcix`:

```c
static inline uint m68ki_get_ea_pcdi(void)
{
    uint old_pc = REG_PC;
    m68ki_use_program_space();
    return old_pc + MAKE_INT_16(m68ki_read_imm_16());
}
```

`old_pc` is captured at the moment this function is CALLED — and in
Musashi's own `btst,8,s,.` handler, `OPER_I_8()` (the immediate
bit-number read) executes and advances `REG_PC` past the immediate
word BEFORE the `<ea>` computation (`M68KMAKE_GET_OPER_AY_8`, which
invokes `EA_PCDI_8()`/`EA_PCIX_8()`) is ever reached. So `old_pc` at
that point already points past the bit-number word — i.e. at the
displacement/brief word itself. This directly confirms `base = cpu->pc
+ 4u` for the immediate form, giving `pc += 6` total (opcode word +
bit-number word + displacement/brief word) for both `IMM_PCDI` and
`IMM_PCIX`.

## Bit number modulo 8, Z from the pre-modification bit — unchanged from every prior BTST form

Re-confirmed unchanged from R0243/R0244/R0253-R0256: bit number is
taken modulo 8 (a single destination byte, not a 32-bit register); Z
is set from the tested bit's own value BEFORE any modification (moot
here since BTST never modifies its destination, but stated for
consistency with the rest of the family); N/V/C are unaffected.

## Failure paths

Register form: if the displacement/brief extension-word read fails,
or the subsequent destination byte read fails, the cpu is left
completely unchanged and `pc` is not advanced. Immediate form: if the
bit-number extension-word read fails, the cpu is left completely
unchanged before any addressing computation is even attempted
(matching R0255's/R0256's own established idiom); if the destination
byte read fails afterward, the cpu is likewise left completely
unchanged.

## Proactive collision check: ZERO collisions found

`grep`'d the entire header/source tree for `0x013A`/`0x013B`/`0x083A`/
`0x083B` before writing any code.

## MILESTONE: Bit Manipulation is now complete in its entirety

With this Release, `BTST`/`BCHG`/`BCLR`/`BSET` support both bit-number
sources across every data-alterable destination mode (R0243/R0244,
R0253/R0254, R0255/R0256), and `BTST` alone additionally supports its
own PC-relative control addressing. No further Bit Manipulation gap
remains.
