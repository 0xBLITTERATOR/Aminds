# AND.B/W Dn,(An) — Semantics

## Encoding

```
AND.B Dn,(An):  1100 SSS 100 010 AAA   MASK 0xF1F8, MATCH 0xC110
AND.W Dn,(An):  1100 SSS 101 010 AAA   MASK 0xF1F8, MATCH 0xC150
```

Same shape as AND.L Dn,(An)'s own R0145 `MATCH = 0xC190`, only the
opmode field (bits 8-6) changes: `100` (byte, step `-0x80` from `.L`)
/ `101` (word, step `-0x40` from `.L`) vs `110` (long).

## Execution (byte shown; word identical with 16-bit reads/writes)

```
address = An
src = D[Dn] & 0xFF (byte) / 0xFFFF (word)
dst = Memory8[address]             (fallible read #1) / Memory16 (word)
result = src & dst
Memory8[address] = result          (fallible write #2) / Memory16 (word)
N/Z set from result at the narrow width; V/C unconditionally cleared; X NEVER touched
Dn is NEVER written (it is the source)
An is NEVER written (no auto-modify)
pc += 2
```

## Narrow writes naturally preserve adjacent bytes

`am_memory_write8`/`am_memory_write16` touch only their own width -
no manual masking or read-modify-merge of surrounding bytes is
needed, confirmed by direct inspection of ADD's own
`handle_add_b_dn_ai`. Proven via a dedicated test placing distinctive
poison bytes immediately before and after the target address.

## Read-modify-write, shared bounds check

Reused unchanged from R0145's own finding, narrowed to byte/word.

## No A7 exception at this mechanism

Reused unchanged from R0144's/R0145's own finding.
