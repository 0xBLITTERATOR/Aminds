# OR.L (d16,An),Dn — Semantics

## Encoding

```
1000 DDD 010 101 AAA + one 16-bit displacement extension word
```

Same shape as OR.L (An),Dn (`MATCH = 0x8090`), only the ea-mode field
(bits 5-3) changes from `010` (Address Register Indirect) to `101`
(Displacement). `AM_CPU_OPCODE_OR_L_DI_DN_MASK = 0xF1F8`,
`MATCH = 0x80A8`.

## Execution

```
ext_word = Memory16[pc + 2]              (fallible operation #1)
displacement = sign_extend_16_to_32(ext_word)
base = An
address = base + displacement
b = Memory32[address]                    (fallible operation #2)
a = D[Dn]
result = a | b
D[Dn] = result
N/Z set from result; V/C unconditionally cleared; X NEVER touched
pc += 4
```

## OR's own first mechanism with an extension word

Confirmed by direct inspection of AND's own `handle_and_l_di_dn`: the
16-bit displacement extension word is read FIRST, at `pc+2`,
sign-extended to 32 bits; the effective address is `An + displacement`;
only THEN is the destination read. TWO fallible Memory operations
(extension word, then effective address) — on EITHER failure, `pc` is
NOT advanced and nothing commits, even if the extension word had
already been successfully read.

## No A7 exception

Displacement addressing has no auto-modifying side effect, so A7
aliasing applies only in the ordinary sense (usp/ssp selection per
privilege mode) — no stack-alignment exception arises.

## CCR reused unchanged from OR.L (An),Dn (R0177)

N/Z data-dependent, V/C unconditionally cleared, X never touched.
