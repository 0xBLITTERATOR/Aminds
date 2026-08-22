# R0299 — CHK.W <ea>,Dx Memory Forms Semantics

## Encoding

Base `0x4180` (`Dy,Dx`, R0298), `+0x10`-per-mode ladder identical to
CMPA's own (R0263):

| Form | MASK | MATCH |
|------|------|-------|
| CHK.W Dy,Dx | 0xF1F8 | 0x4180 |
| CHK.W (An),Dx | 0xF1F8 | 0x4190 |
| CHK.W (An)+,Dx | 0xF1F8 | 0x4198 |
| CHK.W -(An),Dx | 0xF1F8 | 0x41A0 |
| CHK.W (d16,An),Dx | 0xF1F8 | 0x41A8 |
| CHK.W (d8,An,Xn),Dx | 0xF1F8 | 0x41B0 |
| CHK.W (xxx).W,Dx | 0xF1FF | 0x41B8 |
| CHK.W (xxx).L,Dx | 0xF1FF | 0x41B9 |
| CHK.W (d16,PC),Dx | 0xF1FF | 0x41BA |
| CHK.W (d8,PC,Xn),Dx | 0xF1FF | 0x41BB |
| CHK.W #imm,Dx | 0xF1FF | 0x41BC |

An-direct is never valid as a CHK source — no MASK/MATCH pair exists
for it.

All eleven forms sit at `0x4180`-`0x41BC`, safely below LEA's own
adjacent opmode `111` range (`0x41D0`-`0x41FB`).

## Semantics

Identical to R0298's own `Dy,Dx` form: `value` = the signed low word
of `Dx`; `bound` = the signed low word of the source operand (now
read through whichever addressing mode the opcode selects, instead of
always being a second data register). The bounds-check-and-trap
decision itself is byte-for-byte the same, now factored into a shared
helper:

```c
static am_status_t chk_check_bounds(am_cpu_t *cpu, am_memory_t *memory,
                                     int16_t value, int16_t bound,
                                     uint32_t pc_after_operand)
```

Each of the eleven handlers computes its own `address`/reads its own
`bound_word` per its own addressing mode, then delegates the entire
decision (in-bounds no-op vs. trap with the correct `N` value vs.
full-atomicity restore on a raise-exception failure) to this shared
function, passing `pc_after_operand` as the address `pc` must reach in
either outcome (the same value used for both the no-trap advance and
the trap's own "push the next instruction" address).

## CCR and Atomicity

Unchanged from R0298 — see that Release's own `chk_semantics.md` for
the full N/Z/V/C resolution table and the full-atomicity discussion.
