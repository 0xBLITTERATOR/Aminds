# OR.B Dn,(xxx).L / OR.W Dn,(xxx).L — Semantics

## Encoding

```
OR.B Dn,(xxx).L: 1000 DDD 100 111 001 + 32-bit absolute-address extension
OR.W Dn,(xxx).L: 1000 DDD 101 111 001 + 32-bit absolute-address extension
```

From R0203's own byte/word READ-direction `MATCH = 0x8039`/`0x8079`,
write is opmode `100`/`101` (`MATCH = 0x8139`/`0x8179`) via the
established `+0x100` write-opmode step. `MASK = 0xF1FF` for both
(identical to R0201's own mask — the low 3 bits remain the fixed
sub-mode selector at every opmode).

## Execution (byte shown; word identical shape at 16 bits)

```
address = Memory32[pc+2]               (fallible operation #1, single
                                         big-endian read, no
                                         sign-extension needed)
dst = Memory8[address]                 (fallible operation #2)
src = (uint8_t)(D[Dn] & 0xFF)
byte_result = src | dst
Memory8[address] = byte_result         (fallible operation #3)
N/Z set from byte_result (sign-extended for N); V/C unconditionally
cleared; X NEVER touched
pc += 6
```

Word direction is identical in shape: `Memory16` read/write for the
destination, `0x0000FFFF` mask for the source, `int16_t`
sign-extension for N. As with R0203's own read direction, the 32-bit
ADDRESS itself is never sign-extended at either size.

## A7 aliasing: NOT APPLICABLE at either size

Absolute Long has no register operand at all, the same construction
reason established at R0197/R0201/R0203, re-confirmed for the WRITE
direction too.

## Shared bounds check

Reused from every prior OR write-direction Release's own equivalent
finding: read and write at the identical address share one bounds
check in this project's own flat Memory model, so a genuinely separate
"read succeeds, write fails" scenario does not exist.

## Release granularity

WRITE direction, both sizes bundled into one Release, mirroring AND's
own R0171/OR's own R0184/R0188/R0192/R0196/R0200 precedent. This
Release closes Absolute Long entirely at every size and direction.

## Non-collision

Confirmed against OR.L (xxx).L,Dn (R0201, opmode `010`), OR.L
Dn,(xxx).L (R0202, opmode `110`), OR.B Dn,(xxx).L (this Release's own
read-direction sibling, R0203, opmode `100`), OR.B Dn,(xxx).W (R0200,
mechanism sibling), OR.B/W Dn,(An) (R0180), OR.B/W Dn,Dn (R0019, mode
`000`), and DIVU.W's own opmode-011 shape. Word direction additionally
confirmed non-colliding against this Release's own new byte-direction
row.
