# R0382 — Which Word Cycle a Faulting Long Access Reports

**Status:** FROZEN — **Date:** 2026-08-25 — **New ADR:** none.

## 1. The question, narrowed

A 68000 has no 32-bit bus. **A long access is two word cycles**, and a
group-0 frame reports the address of one of them. Our access address was
short by exactly **+2** in 1,694 cases — ADDX.l 797, SUBX.l 791,
MOVE.l 106 — never any other value, never the other direction.

The brief §4.4 predicted this would be *"a narrower question than the one
R0371 could not answer"*. It is, and unlike R0371 it **yields a statable
rule**.

## 2. The rule, measured

Taken over the corpus's transaction logs on **non-faulting** cases, so
the access order is observed directly rather than inferred from where a
fault landed:

| long access at `-(An)` | first word cycle | measured |
|---|---|---|
| ordinary **read** | `An−4` (base) | MOVEA.l 160/160, CLR.l's read half 234/234 |
| ordinary **write** | `An−2` (base+2) | CLR.l's write half 234/234 |
| **ADDX/SUBX** — both reads *and* the write | `An−2` | 344/344 each |

**A group-0 frame reports the address of the first word cycle
attempted.**

ADDX and SUBX are multiprecision instructions and transfer the **low
word first**, which is why even their reads start where an ordinary read
does not.

## 3. That one rule explains every observation

| family | first cycle | reported | we agreed? |
|---|---|---|---|
| CLR.l, NEG.l, NOT.l, NEGX.l at `-(An)` | read at `An−4` | `An−4` | **yes** — their read comes first |
| MOVE.l to `-(An)` | write at `An−2` | `An−2` | no — we reported `An−4` |
| ADDX.l, SUBX.l | everything at `An−2` | `An−2` | no |

The read-modify-write families were **never wrong**, and that is why the
divergence was confined to three families rather than to every long
predecrement form — a fact that nearly derailed this release and is what
forced the measurement of access **order** rather than of fault
addresses.

## 4. The change

Two wrappers, `data_read32_low_word_first` and
`data_write32_low_word_first`, which raise the Address Error at
`address + 2`. Used in exactly three places:

- `handle_addx_l_pd` and `handle_subx_l_pd` — all six long accesses.
- `ea_write`, for a long write at mode 4 only.

**Everything else keeps `data_read32`/`data_write32`**, whose reported
address is the base — correct for an ordinary read and for every
non-predecrement mode.

## 5. Result

| | before | after |
|---|---|---|
| access address divergences, whole corpus | 1,694 | **0** |

**47,389 of 47,389 — 100%.** ADDX.l 797/797, SUBX.l 791/791,
MOVE.l 1468/1468, CLR.l 971/971.

## 6. ADR-0019 is not resurrected

The brief §4.4 requires this said plainly: **ADR-0019 is Withdrawn and
stays withdrawn.** This release does not touch the side-effect commit
question, which R0371 investigated and R0381 confirmed is one phenomenon
with R0381's own subject. What R0382 settles is a different thing
entirely — not *when* state is committed, but *which of two bus cycles a
frame names*.

## 7. Registered, not resolved: the 135 different-SSP cases

§4.4 asks whether the 135 frames landing at a different SSP share this
cause. **They do not** — the figure is unchanged at 135 before and after
this release, so it is untouched by the access-address rule. It stays
registered as its own question.

## 8. Verification

- `verify`: **25,446 PASS, zero FAIL.** MCL68: `ALL_DONE` at 1,611,724.
- Before/after measured with R0378's instrument over all 127 families.
- Untouched: the instruction register, the program counter, the eleven
  undefined SSW bits.
