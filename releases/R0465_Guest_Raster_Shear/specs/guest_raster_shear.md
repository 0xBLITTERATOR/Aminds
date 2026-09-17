# R0465 — Gate 1 specification: the fetch stop rounds up to the DDFSTRT block

**Authority.** ADR-0026 **Amendment A1, revision 5, RATIFIED by Francesco
2026-09-17** (*"Ratifico A1 rev 5"*). Where this specification and A1 disagree,
A1 wins (Manifest §11.1) — fix this document, do not work around it.

**Gate 0:** `docs/research_gate0.md`. **Gate 2:** four blind attempts,
`docs/gate2_review_attempt{1,2,3,4}.md` with their dispositions.

---

## 1. The change, in one function

`bpl_ddf_window` in `src/machine/am_chipset.c` (today `:3956-3987`).

**Today**, after masking and clamping:

```c
last = stop;
if (hires && (uint16_t)(stop + w.unit) <= AM_CHIPSET_DDF_MAX) {
    last = (uint16_t)(stop + w.unit);
}
w.end = (uint16_t)(last + w.unit);
```

**Specified**, inserted between the CC-15 early return and the line `last = stop;`
— **after** the inverted-window return, never before it:

> In a window still valid after the clamp, the masked-clamped DDFSTOP is first
> **rounded up to the DDFSTRT-anchored 8-CCK block grid** — to
> `masked-clamped DDFSTRT + ⌈(masked-clamped DDFSTOP − masked-clamped DDFSTRT)/8⌉ × 8`
> — **unless the rounded stop would exceed the `$D8` clamp, in which case the stop
> stands unrounded.** The existing rule then runs unchanged on that stop.

**Everything else in Decision 3 is untouched**, and the implementation must keep
it so: the `$F8`/`$FC` masks, the `$18`/`$D8` clamps, the 8-CCK lores and **4-CCK
hires** units, the DDFSTRT anchor, the even anchor, the cell tables, the theft
model, CC-14, CC-15, CC-16 and SRC-1.

**In lores the rounding is provably a no-op** — `$F8` makes the span a multiple of
8 and both clamp bounds are multiples of 8 — and the implementation must not need
a `hires` test to achieve that. Gate 3 may gate it on `hires` for clarity; the
acceptance suite proves the no-op either way.

## 2. What changes behaviourally, and what must not

| quantity | change |
|---|---|
| hires windows with clamped span ≡ 4 mod 8, away from the clamp | **+1 word per plane per line** fetched |
| claimed colour clocks on those lines | **+`min(BPU, 4)`** — +1/+2/+3/+4 at BPU 1/2/3/4, **+2 at Kickstart's own BPU 2**; **not** a flat 4 |
| which cells | odd cells only at BPU ≤ 2 (F-AG3 slots the CPU never had); **even cells too at BPU 3–4**, where it is CPU-timing-visible |
| **lores, any window** | **nothing** |
| inverted windows (CC-15) | **nothing** — the early return precedes the rounding |
| the `$D8` clamp's effect | `last ≤ $D8` and `end ≤ $DC` still hold, so **Decision 2's `$DB` bound stays true**. This is load-bearing and must be asserted |

**Measurement comparability (declared):** at BPU 2 the Kickstart workload gains
about 512 fetches per frame, so readings taken across this change are **not
comparable** under the identical-workload rule. The RTF-3 stage is unaffected:
its guests are `tests/execution/busy.c:191-192` and `busy_real.c:182-183`, both
`$0038`/`$00D0` — span 152 ≡ 0 mod 8 — with `busy_real.c:186` setting
`BPLCON0 = $1200`, no HIRES bit.

## 3. The acceptance suite — six sites, and why the oracle is one of them

`tests/machine/test_bitplane_dma.c` does **not** take its expectation from the
model, deliberately (`:51`: *"A test that took its expectation from
`am_chipset.c` would prove nothing"*). It transcribes the rule, so the figure and
the oracle move together or group 5 fails against itself.

| # | site | change |
|---|---|---|
| 1 | `:270-285` `ddf_units` | transcribe the amended rule, with the rounding after the CC-15 return |
| 2 | `:244-254` | the header comment stating the rule the oracle transcribes |
| 3 | `:46-51` | the file-level description of the oracle's independence |
| 4 | `:288-297` `ddf_end` | derives from `ddf_units`; feeds groups 1 and 3 at `:490` (lores `$38/$D0`) and `:734` (hires `$3C/$D4`), whose figures **do not move** — but the oracle must be coherent |
| 5 | `:949` | group 5's row: `39u` → **`40u`**, source relabelled from *"F-BP2's own relation"* to **I-8** |
| 6 | **new** | **a HIRES inverted-window case for CC-15** |
| 7 | **new** | **a HIRES `$3C/$D8` case for the `$D8` guard.** *(Added at Gate 3, 2026-09-17: §2's last row requires `last ≤ $D8` and `end ≤ $DC` to be **asserted**, and this table listed no site that carries it. The existing `$18/$D8` case (`:1433-1454`) cannot: its span is ≡ 0 mod 8, so the rounding there is a no-op and it would pass whether or not the guard exists. `$3C/$D8` is the window where the round-up wants `$DC` and is suppressed — A1's own dissent-class-B example — so it is the case that actually holds Decision 2's `$DB` bound in place.)* |

**Site 6 is not optional.** The inverted window is the **one hazard this
amendment creates**: read without its scoping clause, the rounding would pull an
inverted window into validity. The existing CC-15 case is **lores**
(`:1456-1466`, via `default_setup`, which sets `hires = 0` at `:385`), where the
rounding is a provable no-op and which therefore guards nothing. The new case
must use `hires = 1` with DDFSTRT > DDFSTOP — `$3C/$38` is the worked example —
and assert **zero claims**, as the lores case does.

### The seven-case table, after

| case | figure |
|---|---|
| lores `$38/$D0` | 20 |
| hires `$3C/$D4` | 40 |
| lores `$18/$D8` | 25 |
| hires `$18/$D8` | 49 |
| lores `$30/$D0` | 21 |
| **hires `$3C/$D0`** | **40** *(was 39; source **I-8**, not the relation)* |
| hires scroll `$38/$D4` | 41 |

Two of those figures are **derived, not printed**: node0089 prints `DDFSTRT =
$0030` and no count; node008C prints neither register nor number. The suite's
labels must say so — `docs/analysis/ddf_rule_check.c` already does, and its
committed output is regenerated from the binary, never hand-edited.

## 4. What Gate 3 must not weaken

Every existing assertion in `test_bitplane_dma.c` stands, and the five groups
that do not concern the stop must pass **unchanged**: the slot map in both
resolutions and both parities, the >4-plane theft, pointer and modulo arithmetic,
per-slot enable semantics, the vertical gate, BPLxDAT contents, the CPU wait
patterns through the trace, and determinism. The two consumers of
`bpl_ddf_window` — `am_chipset.c:4097` and `:9562` — follow the rule
automatically and need no change of their own; that they remain the **only two**
is itself an invariant (§16.3, single-spelling).

## 5. The bar — a host half AND a board half

> **Corrected 2026-09-17, on Francesco's question: "non è prevista una seduta di
> scheda per A1?"** This section originally named the host run alone. That was a
> defect of mine: Gate 0 concluded the release *"does not need the board to
> **start**"*, and I carried "to start" all the way to Gate 4 without re-opening
> it. R0465's own Gate 3 reached the same conclusion independently, recording the
> board validation as owed. Three reasons, and any one would suffice:
>
> 1. **The result of this release is a screen.** The proof that Workbench is
>    drawn correctly is visual by nature, and Francesco inspects bare-metal
>    captures himself (ADR-0058's own practice, `:331`). A host PNG is not the
>    Pi 4's HDMI output.
> 2. **A1 declares a real-time cost** — `min(BPU, 4)` more claimed colour clocks
>    per line, and Kickstart's screen is exactly such a window at BPU 2 — while
>    **RTF-3 has just been measured at 104 against its 1.15× criterion**
>    (`releases/R0467_Drive_Tick_Cost/docs/evidence/uart_rtf3_before.txt`). Adding
>    claimed slots without re-measuring is the very defect R0467 exists to repair.
> 3. **Board items are already owed and unspent** — R0462's §7.5 and D4.6 — and
>    Francesco's rule is that a sitting is the project's scarcest resource, so one
>    session should discharge as much as it honestly can.

### The host half

**§7.2's run repeated, and Workbench's screen drawn within 6,000 PAL frames** —
the budget R0462's Gate 4 fixed by measurement. Gate 0 measured the screen
correct at **frame 3,500** with the clause changed, so the bar has margin.

### The board half (Francesco's alone — never attempted, never simulated)

- **The §7.2 run on the Pi 4**, `Wb13_1.adf` in DF0, with **Workbench 1.3's
  screen drawn correctly within 6,000 PAL frames** and the capture **inspected
  pixel-wise by Francesco** before any VERIFY is discharged. This is the first
  time the project will render a guest's own screen correctly, and it is the
  thing the release exists for.
- **RTF-3 re-read on the standard image**, against the 104 now recorded. A1's
  cost does **not** touch that stage — its guests are `$0038/$00D0`, span ≡ 0
  mod 8, no HIRES bit — so the expectation is **unchanged from 104**, and a
  change would itself be the finding.
- **Serialisation, stated:** this sitting should be designed **together with
  R0467's**, which needs the same image class and whose own bar is RTF-3. R0462's
  §7.5 and D4.6 are owed and can travel with it. **The run sheet is written
  against the code, never against this specification** — R0454's lesson.

**Note for whoever writes the Gate 4 run sheet:** the Release-configured host
library runs 700 frames in 1.9 s, so the 6,000-frame bar is cheap. R0462's
"~60 s per 500 frames" came from a different build configuration and **must not**
be used to size this run.

## 6. Register rows this release carries

| id | what | trigger | owner |
|---|---|---|---|
| **I-8** | the fetch stop on windows the AHRM never prints: no consulted primary source states a stop mechanism, and node0072's relation is falsified by node0085 at its own printed extreme | a Visual-derived or logic-analyser trace of BPL1DAT slots on a hires `$3C/$D0` line contradicting 40 words | Platform Output |
| **I-8 narrowing** | node0092 prints the H3 clause for DDFSTOP as well as DDFSTRT; under this rule DDFSTOP's H3 stops changing the count at DDFSTRT `$3C`. The narrowing is *respected in the mask* ≠ *changes the count*, and it is **not removable** — `$3C/$D4` = 40 is printed, so keeping H3 operative at `$3C` forces `$3C/$D0` ≠ 40 | the same trace, comparing `$3C/$D0` against `$3C/$D4` | Platform Output |
| **I-8 dissent A** | 49 hires windows where the rounded stop lands on `$D8`: a literal emulator reading fetches **one word more**, through F-BP9's clause this amendment does not touch | the same trace, on any such window | Platform Output |
| **I-8 dissent B** | 24 hires windows where the rounding is suppressed by this amendment's own `$D8` guard: **two words**, including `$3C/$D8`. **New with this amendment**, and the declared price of keeping Decision 2's `$DB` bound true | the same trace, on `$3C/$D8` against `$3C/$D4` | Platform Output |

All four go to the **active** register, `PLATFORM_INPUT_MILESTONE_STATE.md`, at
Gate 5 — not to the closed milestone files that hold CC-14/CC-15/CC-16/SRC-1.

## Status

**Gate 1 CLOSED 2026-09-17.** Next: Gate 3 (implementation and acceptance),
ordinary escalation — the fourth blind Gate 2 recorded that no further model
escalation is needed.
