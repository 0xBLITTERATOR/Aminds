# OR.B Dn,(d16,An) / OR.W Dn,(d16,An) — Semantics

## Encoding

```
OR.B Dn,(d16,An): 1000 DDD 100 101 AAA + one 16-bit displacement word
OR.W Dn,(d16,An): 1000 DDD 101 101 AAA + one 16-bit displacement word
```

From R0191's own byte/word read-direction `MATCH = 0x8028`/`0x8068`,
the write direction is at the established `+0x100` opmode step —
cross-checked against AND's own actual `AM_CPU_OPCODE_AND_B_DN_DI_MATCH
= 0xC128` / `AM_CPU_OPCODE_AND_W_DN_DI_MATCH = 0xC168`.

## Execution (byte)

```
ext_word = Memory16[pc + 2]              (fallible operation #1)
displacement = sign_extend_16_to_32(ext_word)
address = An + displacement
src = D[Dn] & 0xFF
dst = Memory8[address]                   (fallible operation #2)
result = src | dst
Memory8[address] = result                (fallible operation #3)
N/Z set from the byte result (sign-extended for N); V/C unconditionally
cleared; X NEVER touched
pc += 4
```

## Execution (word)

```
ext_word = Memory16[pc + 2]              (fallible operation #1)
displacement = sign_extend_16_to_32(ext_word)
address = An + displacement
src = D[Dn] & 0xFFFF
dst = Memory16[address]                  (fallible operation #2)
result = src | dst
Memory16[address] = result               (fallible operation #3)
N/Z set from the word result (sign-extended for N); V/C unconditionally
cleared; X NEVER touched
pc += 4
```

## Extension-word-first read-modify-write ordering at narrow width

Confirmed by direct inspection of AND's own `handle_and_b_dn_di`/
`handle_and_w_dn_di`: the extension word is read first, the effective
address is computed, THEN the destination is read and written at that
same address. THREE fallible Memory operations per size. On ANY
failure, `cpu` is completely unmodified and `pc` is NOT advanced.

## No A7 exception

Displacement addressing has no auto-modify side effect at all,
re-verified fresh for OR's own write direction.

## Shared bounds check

In this project's own flat Memory model, a single read and the
subsequent write at the SAME address share one bounds check.

## CCR reused unchanged from R0180's own byte/word write-direction formula

N/Z data-dependent (from the narrow result, sign-extended for N), V/C
unconditionally cleared, X never touched.
