# R0361 — Technical Specification: the Effective-Address Layer

Binding on Gate 3. Authority: ADR-0017 (Accepted subject to
ratification). This document specifies the LAYER, independently of
MOVE, because the layer outlives MOVE's adoption of it.

Where this document and the ADR disagree, the ADR governs. Where both
are silent, the existing 62 MOVE handlers govern — they are the
behaviour being preserved.

## 1. Signatures

```c
typedef struct ea_out {
    uint32_t ext_bytes;   /* extension bytes this operand consumed */
    int      trapped;     /* ADR-0011 Address Error was raised     */
} ea_out_t;

static am_status_t ea_read (am_cpu_t *cpu, am_memory_t *memory,
                            uint8_t mode, uint8_t reg, uint8_t size,
                            uint32_t ext_pc, uint32_t *out_value,
                            ea_out_t *out);
static am_status_t ea_write(am_cpu_t *cpu, am_memory_t *memory,
                            uint8_t mode, uint8_t reg, uint8_t size,
                            uint32_t ext_pc, uint32_t value,
                            ea_out_t *out);
```

`ea_out_t` carries NO pending register side effect (ADR-0017 D1/D4).
`ea_read`'s doc comment must state in its FIRST sentence that the
function may modify an address register.

`size` ∈ {1,2,4} is the OPERAND width in bytes. It is not the
extension-word width (§3).

## 2. Mode/register decode — and the field-order trap

The 68000 encodes MOVE's two operands with the fields in OPPOSITE
order. This is the classic MOVE implementation bug and is stated first
for that reason:

```
 15 14 | 13 12 | 11 10 9 |  8 7 6  | 5 4 3 |  2 1 0
   0 0 |  size | dst REG | dst MODE| src MODE | src REG
```

- **Source:** mode = bits 5-3, register = bits 2-0.
- **Destination:** register = bits 11-9, **mode = bits 8-6** — reg
  before mode, the reverse of the source.

Size field: `01` = byte, `11` = word, `10` = long.

Mode 7 uses the register field as a sub-mode: `000` = `(xxx).W`,
`001` = `(xxx).L`, `010` = `(d16,PC)`, `011` = `(d8,PC,Xn)`,
`100` = `#<data>`.

**Canonical EA index** = the encoding order itself: modes 0-6 in
order, then 7/0, 7/1, 7/2, 7/3, 7/4. This is also the row order of
Tables 8-2/8-3, so the manual-to-code correspondence is positional.

## 3. Extension bytes (verified against all 62 handlers, 0 mismatches)

| Mode | ext_bytes |
|---|---|
| `Dn`, `An`, `(An)`, `(An)+`, `-(An)` | 0 |
| `(d16,An)`, `(d8,An,Xn)`, `(xxx).W`, `(d16,PC)`, `(d8,PC,Xn)` | 2 |
| `(xxx).L` | 4 |
| `#<data>` | **2 at byte AND word**, 4 at long |

The byte immediate consuming a FULL extension word (low byte
significant) is the R0057 rule and is the single most likely inference
error from `size ∈ {1,2,4}`.

## 4. Address computation

- `(An)`: address = An.
- `(An)+`: address = An; side effect An += size, **A7 at byte size
  += 2** (R0031).
- `-(An)`: address = An − size, **A7 at byte size −= 2** (R0035, whose
  reasoning for two separately-named helpers is preserved); the side
  effect sets An to that same computed address.
- `(d16,An)`: address = An + sign-extended 16-bit displacement at
  `ext_pc`.
- `(d8,An,Xn)`: brief extension word at `ext_pc` — bit 15 selects
  A/D register file, bits 14-12 the register, bit 11 the index size
  (0 = word, sign-extended to 32 bits; 1 = long), bits 7-0 the signed
  8-bit displacement (R0041). Address = An + index + displacement.
- `(xxx).W`: address = **sign-extended** 16-bit word at `ext_pc`.
  Never zero-extended.
- `(xxx).L`: address = the 32-bit value at `ext_pc`.
- `(d16,PC)` / `(d8,PC,Xn)`: **base = `ext_pc`**, NEVER `cpu->pc + 2`.
  The two coincide for MOVE because a PC-relative mode is not
  alterable and can only be the source; they diverge the moment a
  family with a non-first `<ea>` adopts the layer. R0053's Musashi
  cross-check for this base is preserved.
- `#<data>`: the operand is the extension word(s) at `ext_pc`; at byte
  size the low byte of a full word.

## 5. Access routing (ADR-0011, applied by the layer)

- Word and long accesses at a COMPUTED address → `data_read16/32`,
  `data_write16/32` (raise Address Error on an odd address).
- Byte accesses at a computed address → `am_memory_read8/write8`
  directly; hardware imposes no byte alignment.
- Extension-word and immediate reads → `am_memory_read16/read32`
  directly; their addresses are even by construction because
  `am_cpu_execute_instruction` rejects an odd pc before dispatch.

On `out->trapped != 0` the caller returns `AM_OK` immediately, without
publishing a timing cell and without committing anything further: the
Address Error has published its own CONVENTION cell.

## 6. Side effects — the one rule

**A mode's register side effect is committed by the layer immediately
after its own memory access succeeds, and is never rolled back by a
later failure in the same instruction.**

Consequences that are normative, not incidental:
- A failure or trap BEFORE the access leaves the register untouched.
- `MOVE.L (An)+,(An)+` leaves the source increment standing when the
  destination write fails (R0360's frozen assertion).
- `MOVE.L Dn,-(An)` leaves An undecremented when the write fails
  (R0034's frozen assertion).
- **The source operand is fully evaluated, side effect included,
  before the destination's effective address is computed.** This
  determines every same-register aliasing case and is the reason
  `MOVE.L (A3)+,(A3)+` nets +8 while `MOVE.L A3,-(A3)` stores A3's
  original value.

## 7. Register operand widths

- **Reading `Dn` at byte/word:** the low 8/16 bits.
- **Writing `Dn` at byte/word — the MASKED-PRESERVE idiom:** overwrite
  ONLY the low 8/16 bits; the upper bits survive untouched. A
  zero-extending write breaks every byte and word form.
- **Reading/writing `An`:** always the full 32 bits (An has no partial
  width). `An` is illegal as a source at byte size.

## 8. Flags are NOT the layer's business

`ea_read`/`ea_write` never touch `cpu->sr`. The caller sets flags,
using the **widen-for-flags-only idiom**: N and Z derive from the
operand sign-extended to 32 bits from its OWN width, never from the
stored register, and the stored value is NOT sign-extended (R0009).

## 9. pc

The layer never advances `pc`. The caller computes
`pc += 2 + ext_bytes(src) + ext_bytes(dst)` and applies it **only
after both operands have succeeded** — because
`am_cpu_raise_address_error` pushes `cpu->pc` verbatim into the Group-0
frame, so advancing `pc` between operands would push a different PC on
a destination fault. Minimum 2, maximum 10.
