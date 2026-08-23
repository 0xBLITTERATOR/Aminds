# R0346 — Technical Specification: Table 8-10 JMP/JSR/LEA/PEA Timing Data

Release: R0346_CPU_Instruction_Timing_Jmp_Jsr_Lea_Pea
Authority: ADR-0014 (Accepted, R0326) — no new decision. Decision 1
(`EXACT`) and Decision 5's Class **P** for the one new exception-list
entry. R0326 Sec 8.3's quarantine is what defers MOVEM.

## 1. Objective

Attach Table 8-10's JMP, JSR, LEA and PEA rows — 28 forms — leaving
MOVEM to its own Release.

## 2. Exact scope

Seven control addressing modes per mnemonic: `ai`, `di`, `ix`, `aw`,
`al`, `pcdi`, `pcix`. No `(An)+`, no `−(An)` — the table prints "—"
there and no handler exists. 4 x 7 = **28 rows**.

## 3. The cells (transcribed complete, not composed)

| Mode | JMP | JSR | LEA | PEA |
|---|---|---|---|---|
| `(An)` | 8(2/0) | 16(2/2) | 4(1/0) | 12(1/2) |
| `(d16,An)` | 10(2/0) | 18(2/2) | 8(2/0) | 16(2/2) |
| `(d8,An,Xn)` | 14(3/0) | 22(2/2) | 12(2/0) | 20(2/2) |
| `(xxx).W` | 10(2/0) | 18(2/2) | 8(2/0) | 16(2/2) |
| `(xxx).L` | 12(3/0) | 20(3/2) | 12(3/0) | 20(3/2) |
| `(d16,PC)` | 10(2/0) | 18(2/2) | 8(2/0) | 16(2/2) |
| `(d8,PC,Xn)` | 14(3/0) | 22(2/2) | 12(2/0) | 20(2/2) |

**Table 8-10's cells already include the effective-address time.**
Nothing is composed with Table 8-1, so unlike every batch from R0328
onward there is no EA double-entry step here — the values are direct
transcriptions and the only verification that applies is against the
real bus (Sec 5).

## 4. Publication placement

Each publish call goes before the handler's **last** `return AM_OK` —
which is the success path. JSR and PEA push a 32-bit value and can end
in an Address Error; their trapped paths return earlier, and are
deliberately left unpublished because a trapped execution's cost is the
exception entry's, published centrally (X-C2/X-P5). Same rule R0345
applied to BSR.

## 5. Real access, measured across all 28 handlers

24 forms match their documented `r`/`w` exactly. Four do not:

| Entry | Form | Documented | Real | Difference |
|---|---|---|---|---|
| X-P11 | JMP `(An)` | 8(2/0) | (1/0) | −1 read |
| X-P11 | JMP `(d8,An,Xn)` | 14(3/0) | (2/0) | −1 read |
| X-P11 | JMP `(d8,PC,Xn)` | 14(3/0) | (2/0) | −1 read |
| X-P11 | JSR `(An)` | 16(2/2) | (1/2) | −1 read |

Uniform −1 read, writes identical, cause S-1's fetch-ahead: the
documented count includes a prefetch of the branch target this model
does not perform. One numbered entry covers all four, the same way
X-P7 covered TAS's seven memory forms.

LEA and PEA match at every mode — neither transfers control, so neither
has a target to prefetch. The existing `expect_recorded_difference`
helper is reused unchanged; its S-1 wording is correct here.

## 6. The JMP/JSR asymmetry: noted, deliberately not quarantined

The table prints JMP `(d8,An,Xn)` = 14(3/0) and JSR `(d8,An,Xn)` =
22(2/2). JSR does strictly more work than JMP yet documents **fewer**
reads. Same at `(d8,PC,Xn)`.

Gate 0 tested this against R0326 Sec 8.3's own quarantine criteria and
declined to flag it:

- the cell is arithmetically and semantically possible — the two
  mnemonics may account for prefetch differently, which is exactly what
  X-P11 shows the table doing for JMP;
- F-10, the Gate-2-reviewed research record, flagged **two** cells in
  this very table and did not flag this one.

Inventing a flag the primary-source record does not carry would be
fabricating suspicion (Manifest Sec 6.4). It rolls out as printed with
the asymmetry noted — the treatment R0326 itself prescribed for MOVE to
CCR beside MOVE to SR.

## 7. Why MOVEM is not here

R0326 Sec 8.3 quarantines two MOVEM cells and states they "may not be
attached by any batch until the User's Manual page image confirms them,
or — if the image is unobtainable — until the batch registers a
numbered convention with the proposed value". R0326's proof-set
exclusions further state that "MOVEM (its batch owns the flagged cells
and the mask-popcount formula)". Settling those cells is a
record-keeping act with its own weight, and MOVEM additionally carries
a register-count formula and a direction axis. Bundling it behind 28
fixed-cell rows would bury both. See the Release Document Section 2.

## 8. Error contract

Unchanged from ADR-0014.

## 9. Out of scope (disclosed)

Every item in the Release Document's Section 4 Excluded list.
