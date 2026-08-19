# AND.B Dn,(d16,An) / AND.W Dn,(d16,An) — Semantics

## Encoding

```
AND.B Dn,(d16,An): 1100 DDD 100 101 AAA   MASK 0xF1F8, MATCH 0xC128
AND.W Dn,(d16,An): 1100 DDD 101 101 AAA   MASK 0xF1F8, MATCH 0xC168
```

From R0158's own byte/word read-direction `MATCH = 0xC028`/`0xC068`,
the write direction is at the established `+0x100` opmode step,
cross-checked against ADD's own actual
`AM_CPU_OPCODE_ADD_B_DN_DI_MATCH = 0xD128` /
`AM_CPU_OPCODE_ADD_W_DN_DI_MATCH = 0xD168`.

## Execution (byte)

```
ext_word = Memory16[pc+2]           (fallible operation #1)
displacement = sign_extend_16_to_32(ext_word)
address = An + displacement
a = D[Dn] & 0xFF
b = Memory8[address]                (fallible operation #2)
result = a & b
Memory8[address] = result           (fallible operation #3, SAME address)
N/Z set from the byte result (sign-extended for N); V/C unconditionally
cleared; X NEVER touched
pc += 4
```

## Execution (word)

```
ext_word = Memory16[pc+2]           (fallible operation #1)
displacement = sign_extend_16_to_32(ext_word)
address = An + displacement
a = D[Dn] & 0xFFFF
b = Memory16[address]               (fallible operation #2)
result = a & b
Memory16[address] = result          (fallible operation #3, SAME address)
N/Z set from the word result (sign-extended for N); V/C unconditionally
cleared; X NEVER touched
pc += 4
```

## Extension-word-first read-modify-write ordering at narrow width

Combines R0157's own `.L`-size three-fallible-operation shape with
R0147's own narrow-width write-direction idiom, confirmed by direct
inspection of ADD's own `handle_add_b_dn_di`/`handle_add_w_dn_di`: the
extension word is read FIRST, the effective address is computed, THEN
the destination is read and written at that same address.

## Shared bounds check

Reused from R0145's/R0147's/R0149's/R0151's/R0153's/R0155's/R0157's
own equivalent finding — a genuinely separate write-only failure case
does not exist.

## No A7 exception at either size

Displacement has no auto-modify side effect at any size, re-confirmed
independently for the WRITE direction too (not merely assumed to
transfer from R0158's own READ-direction finding).

## CCR reused unchanged from R0147's own byte/word write-direction formula

N/Z data-dependent (from the narrow result, sign-extended for N), V/C
unconditionally cleared, X never touched.

## Milestone

With this Release, AND's own Displacement mechanism is 100% complete
at every size and direction — the FOURTH of AND's own ten mechanisms
to reach that full state.
