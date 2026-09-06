# R0439 — Gate 2 Architecture Review (blind, attempt 1)

- **Model:** Opus 5 (`claude-opus-5`), invoked through the
  `gate-architecture-review` subagent, whose frontmatter carries
  `model: opus`. This is the rule-13 escalation the release document
  decided at Gate 0 ("Opus for Gates 2 and 3, as R0433"), recorded here
  under rule 14. **The Machine Timing design-phase override does NOT
  apply** — that milestone and its phase closed 2026-08-24 (`CLAUDE.md`,
  the retained section); this Gate reverts to the frontmatter default.
  No `model: fable` invocation was attempted and no fallback was
  observed, so nothing is owed under rule 14's no-silent-escalation
  clause beyond this statement.
- **Date:** 2026-09-06.
- **Kind:** blind — attempt 1. The Denise owner's review of an
  amendment to a ratified ADR (ADR-0042 D3'), per ADR-0042's own
  "Design owner" clause and the Concurrent Release Protocol's
  "Gate ordering for new-architecture ADRs".
- **Under review:** `docs/adr/0042-denise-quiescence-gate.md` (the
  amendment: header bullet, D2's DIWSTRT/DIWSTOP row, D3's sentence,
  D3', the R0439 addendum to D5);
  `releases/R0439_Denise_Out_Of_Window_Fast_Path/specs/denise_out_of_window_fast_path.md`;
  `.../docs/research_gate0.md`;
  `.../R0439_Denise_Out_Of_Window_Fast_Path.md`.
- **Authority checked against:** ADR-0047 D2/D5 and its A3 erratum
  (ratified 2026-09-06); ADR-0037 D3/D8; ADR-0038 D4/D5; ADR-0039 D3
  (C-CX1) and ADR-0042 D1's C-6; ADR-0015 Decision 4; conventions
  C-DN1, C-DN2, C-DN8, C-DS4, C-DS7, C-DS9, C-CX1 in
  `CUSTOM_CHIPSET_MILESTONE_STATE.md`;
  `research/Platform_Output_Cost/pmu_profile.md` session 2;
  `docs/guides/GATE0_RESEARCH_PROTOCOL.md`; the AHRM node cache; and
  the code itself (`src/machine/am_chipset.c`,
  `tests/check_denise_structure.sh`,
  `tests/machine/test_denise_quiescence.c`, `tests/execution/busy.c`).
- **Method:** re-derived, not accepted. Every quotation was checked
  against the cached node; every code claim against the file at the
  line cited; the Gate 0 sweep was re-run; a register-name sweep was
  run as a control; the two decoded figures were opened; the golden
  suite's structure and the structural-check script's own idioms were
  read to judge implementability.

---

## VERDICT

**FAIL** — 3 blocking, 9 conditions, 10 minor.

None of the three blockers is a design fault. The decision D3'
transcribes is faithful to ADR-0047 D2 (Finding "verified", §A below),
the equivalence holds as written when re-traced against the code, and
the shape is the right one under §7.3 and §6.5. The three blockers are
**false statements in the Gate 0 and Gate 1 artifacts**: a corpus
silence that the corpus contradicts (B-1), a structural check whose
stated expected count is wrong for the code the same spec mandates and
would therefore fail at Gate 3 (B-2), and a golden scenario whose
stated purpose its own register values cannot serve, with two mutations
attributed to the wrong artefact (B-3). Under this project's own
standard — ADR-0047's attempt 1 FAILed on exactly this class, and
Francesco's ratification note R2 forbids downgrading a claim a document
does not carry — each is blocking wherever found, regardless of whether
it bears weight on the decision. All three are repairable by editing
the Gate 0 record, the spec §3 and the D5 addendum; **no redesign, no
change to what is computed, and nothing that needs to go back to
ADR-0047.** Attempt 2 should be short.

Presented as a recommendation for Francesco's approval; this review
does not pass the Gate.

---

## Blocking findings

### B-1 — The Gate 0 record asserts a corpus silence the corpus contradicts (A-v, §6.4)

**Evidence.** `docs/research_gate0.md:173-176` (A-v, third bullet):

> "The sources do not say whether collisions register outside the
> window. **Adjacent statement: none in the corpus** — R0429 recorded
> C-CX1 as a convention over a silence, with a hardware-capture
> trigger."

The corpus carries an adjacent statement, and it is the one the
project's own ratified code weighs. `node015B` (7 / Collision Detection
/ How Collisions are Determined), read in full from the cache:

> "The video output is formed when the input data from all of the
> bitplanes and the sprites is combined into a common data stream for
> the display. **For each of the pixel positions on the screen**, the
> color of the highest priority object is displayed. Collisions are
> detected when two or more objects attempt to overlap in the same
> pixel position."

`src/machine/am_chipset.c:7325-7327`, the ratified comment above
`den_collide`'s `!in_window` return, quotes precisely this and
adjudicates it: *"node015B's 'on the screen' qualifies its DISPLAY
sentence, not its collision sentence, which carries no window qualifier
at all."* `node015A` adds a second adjacent sentence ("to keep a moving
object within specified **on-screen** boundaries").

So the corpus is not silent adjacent to the question; R0429 read what
it does say and decided against the narrower reading's alternative.
A-v exists for exactly this ("never writes 'the sources do not state X'
without stating what they DO state adjacent to X" — the R0407
corrective), and the window half of this release's predicate is
load-bearing *on C-CX1* (F-OW3), so the claim sits on the critical path
of the release's own proof.

**Fix (exact).** Replace the A-v bullet with:

> - The sources do not say whether collisions register **outside the
>   display window**. What they DO say adjacent to it: node015B —
>   "For each of the pixel positions **on the screen**, the color of the
>   highest priority object is displayed. Collisions are detected when
>   two or more objects attempt to overlap in the same pixel position"
>   — and node015A's "keep a moving object within specified **on-screen**
>   boundaries". R0429 weighed exactly these and resolved them into
>   C-CX1 (ADR-0039 D3): the "on the screen" qualifier governs the
>   display sentence, not the collision sentence, and the narrower
>   window-gated rule was adopted as a convention over the remaining
>   silence, with a hardware-capture trigger. This release **reopens
>   nothing** (Family B, B-iv): it preserves whatever C-CX1 decides by
>   reproducing `den_collide`'s own early return (F-OW3), and weighs no
>   source on that point.

Add node015A and node015B to the A-ii table (disposition: consulted,
the adjacent statements of the C-CX1 silence, resolution inherited from
R0429).

---

### B-2 — The sixteenth structural check's stated count is wrong for the code the spec itself mandates; it would fail at Gate 3

**Evidence.** `specs/denise_out_of_window_fast_path.md:145`:

> "`den_in_window(` occurs exactly **three** times: the definition and
> two calls, both inside `den_tick`;"

and `docs/adr/0042-denise-quiescence-gate.md:521-523` (D5 addendum):

> "`den_in_window(` has exactly **two call sites**, both inside
> `den_tick`"

The code the same spec mandates contains **four** occurrences of
`den_in_window(`, on four distinct lines:

1. the definition (spec §1.1, line 23 of the spec's own snippet);
2. the predicate's first call, `2u * timing->hpos` (spec §1.2);
3. the predicate's second call, `2u * timing->hpos + 1u` (spec §1.2);
4. step 4's per-period call (spec §1.3).

The predicate is one *statement* but two *call expressions*; the ADR's
"two call sites" is the loose reading of the same fact, and the spec
converts it into a number that is wrong by one. `check_denise_structure.sh`
counts with `grep -cE` over `$code` (line counts — see checks (3), (10),
(12), (14)), so the check as specified computes 4 and compares against 3:
**the check fails on a correct implementation.** Gate 3 would then
either report a failure it cannot fix without changing the ADR, or
adjust the expected number silently — the second being precisely the
class of silent adjustment the script's own header exists to prevent.

**Fix (exact).** In the spec §3, second bullet:

> - `den_in_window(` occurs exactly **four** times — the definition, the
>   two calls of the predicate's single statement, and step 4's
>   per-period call — and every occurrence other than the definition is
>   inside `den_tick`;

and in the D5 addendum, replace "has exactly two call sites, both
inside `den_tick`" with "is called from exactly **two statements**
inside `den_tick` — the predicate (two call expressions, one per lores
position) and step 4's per-period test — i.e. **three call
expressions**, and no call anywhere else".

Prefer occurrence counting to line counting for this check, since the
predicate's two calls may or may not share a line:
`n=$(printf '%s\n' "$code" | grep -oE '[^a-zA-Z_]den_in_window\(' | wc -l)`.

---

### B-3 — Scenario (x)'s window cannot exercise the right edge it exists to exercise, and two mutations name the wrong artefact

**Evidence, in three parts.**

*(a) The register value.* `docs/adr/0042-denise-quiescence-gate.md:533-537`
and `specs/...:124-127`: scenario (x) is "the same display at a second
window with both horizontal edges on the OTHER period pair (an even
HSTART, an odd HSTOP — e.g. DIWSTRT `$3C70`, DIWSTOP `$1CD1`) **so the
fast predicate's two lores positions are each exercised at both
edges**". Decoding against `am_chipset.c:7561-7562` and
`bpl_vertical_open` (`:3616-3623`):

- DIWSTRT `$3C70` → VSTART 60, HSTART 112 (**even** ✓);
- DIWSTOP `$1CD1` → V half `$1C`, bit 7 clear so V8 = 1 → VSTOP 284
  (window lines 60–283, inside the 313-line frame ✓);
  HSTOP = `$D1` + 256 = **465** (odd ✓).

A 227-colour-clock PAL line has 454 lores positions, 0–453
(`am_chipset.c:7556-7559`, F-DN8: "A window may legally extend to lores
position 511, past the 454 positions a 227-colour-clock line has.
Nothing clamps it"). With HSTOP = 465 **every position on the line from
112 to 453 is in-window: the right border does not exist in scenario
(x)**, on any line of the frame. The scenario's stated purpose is half
unmet, and the half it loses is the one the "odd HSTOP" was chosen for.

*(b) The mutation attribution.* D5 addendum, mutations
(`:561-562`): "the `2·hpos+1` position dropped (**x**: the odd-HSTART
edge period wrong for one period per line)". Scenario (x) has an
**even** HSTART (112) — it has no odd-HSTART edge at all. Working the
arithmetic through `p = 2*hpos + (q >= 2)` (`am_chipset.c:7717`):

- dropping the `2·hpos+1` term makes `fast` fire when p0 is out and p1
  is in — which happens only at an **odd HSTART** (p0 = hstart−1,
  p1 = hstart);
- dropping the `2·hpos` term makes `fast` fire when p0 is in and p1 is
  out — which happens only at an **odd HSTOP** (p1 = hstop).

Scenario **(ix)**, the busy guest's own `$2C81`/`$2CC1`, has HSTART 129
(odd) and HSTOP 449 (odd) — verified against `tests/execution/busy.c:175-176`
— so it produces exactly one split colour clock at each edge of every
open line (hpos 64 and hpos 224). **(ix), not (x), is the artefact that
catches both position-drop mutations**, and (x) as specified catches
neither.

*(c) The consequence.* The D5 addendum's mutation table is the
instrument ADR-0042 D5 obligation 10 exists to make honest. As written,
Gate 3 would record "caught by (x)" for a mutation (x) cannot catch.

**Fix (exact).** Two edits, either of which needs the other.

1. **Give (x) an HSTOP that exists on the line** — HSTOP ≤ 453, i.e. a
   DIWSTOP low byte ≤ `$C5`. Recommended: **DIWSTOP `$1CB0`**
   (HSTOP = `$B0` + 256 = **432**, even, with a ~11-colour-clock right
   border), and restate (x)'s purpose honestly:

   > (x) the same display at a second window with **both horizontal
   > edges on colour-clock boundaries** — an even HSTART and an even
   > HSTOP (DIWSTRT `$3C70`: VSTART 60, HSTART 112; DIWSTOP `$1CB0`:
   > VSTOP 284, HSTOP 432) — so no colour clock is split by either edge:
   > the control that the predicate fires on exactly the right clock and
   > not one early or late, and the second DIWSTRT setting ADR-0047 D2's
   > per-line comparison requires. The **split**-clock cases at both
   > edges are (ix)'s, whose `$2C81`/`$2CC1` has an odd HSTART (129,
   > split at hpos 64) and an odd HSTOP (449, split at hpos 224).

   If the addendum prefers to keep an odd HSTOP in (x), **DIWSTOP
   `$1CB1`** (HSTOP 433, odd, on the line) is the alternative — but then
   the even-HSTOP control is unexercised anywhere and the text must say
   so.
2. **Re-attribute the two position-drop mutations to (ix)**, naming the
   clock:

   > the `2·hpos+1` position dropped — **(ix)**, hpos 64 of every open
   > line: p0 = 128 out, p1 = 129 in, so the mutated predicate fires on
   > a clock whose periods 2 and 3 are inside the window (colour, code
   > and CLXDAT diverge); the `2·hpos` position dropped — **(ix)**, hpos
   > 224: p0 = 448 in, p1 = 449 out, the mirror case. Under (x)'s
   > aligned window neither mutation has a witness, which is what makes
   > (x) the boundary control and (ix) the edge witness.

---

## Conditions (precise, applicable without redesign)

### C-1 — "spelled ONCE in the file" is not true of the file, and check (16) must use check (6)'s own exclusion

`docs/adr/0042-...:277-280` says the helper carries the window compare
"spelled ONCE **in the file**". `src/machine/am_chipset.c:8015-8030`
(`am_ep_den_class`, the research-only per-class PMU classifier under
`#ifdef AM_ENGINE_PROFILE`) already spells the same rule twice more:

```c
    if ((p0 >= hstart && p0 < hstop) || (p1 >= hstart && p1 < hstop)) {
```

with its own `hstart`/`hstop` derivation at `:8018-8019`. The exact
composite expression D3' quotes (`vertical_open && p >= hstart && p <
hstop`) is indeed unique — which is why I have not classified this
blocking — but the *rule* is not, and check (6) already carries a
recorded test-layer deviation for precisely this duplication
(`tests/check_denise_structure.sh:291-302`; the register row in
`CUSTOM_CHIPSET_MILESTONE_STATE.md:679`).

**Fix.** (a) In D3' and in the spec §1.1 comment, write "spelled once in
the **model** code — the research-only classifier `am_ep_den_class`
carries its own copy of the horizontal compare under
`#ifdef AM_ENGINE_PROFILE`, the same test-layer exclusion check (6)
already records". (b) Have check (16)'s first bullet count over
`model_code` (check (6)'s `awk` exclusion), not over `$code`, so the
check and the claim mean the same thing — today it passes over `$code`
only by the accident that the classifier names its locals `p0`/`p1`,
which no rule protects.

### C-2 — Check (16) is under-specified against the script's own idioms

Four gaps, each with the script's existing answer:

- **Multi-line statements.** `fast = ...` spans four lines in the spec's
  own snippet; `grep -cE 'fast = '` sees one line and the operand test
  ("its statement contains `den_pf_quiet`, `den_spr_quiet` and
  `den_in_window`") cannot be run on that line alone. Use the script's
  existing idiom — `grep -A3` around the assignment, as checks (4) and
  (8) do with `-A2`/`-A4`.
- **One-line helper body.** The `p >= hstart && p < hstop` count is a
  line count; the check silently reads 0 if the body is ever wrapped.
  State that `den_in_window`'s body is one line, or count occurrences
  (`grep -oE ... | wc -l`).
- **Function attribution.** The awk idiom
  (`/^[a-zA-Z_].*\(/ { fn=$0 }` then
  `sed -E 's/.*[^a-zA-Z_](den_tick)\(.*/\1/'`) needs `den_in_window`
  added to the alternation, or the helper's own definition line prints
  raw and the `sort -u` comparison fails.
- **Position test.** "textually before `for (q = 0u; q < 4u; q++)`" —
  name the mechanism: `sed -n '/^static void den_tick/,/^}/p'` (check
  (12)'s) and compare line numbers of the two matches.

Also state, as check (6)'s block does, WHY check (16) exists in one
sentence: the violation (a second spelling, or a per-period predicate)
is silent, plausible and wrong — the script header's own standard.

### C-3 — Scenario (xi): the two added Copper entries are in the wrong list order, and one landing clock is misidentified

`specs/...:120-124`. Two defects.

- **Order.** The busy guest's list (`tests/execution/busy.c:117-132`) is
  a straight sequence of WAITs at lines `$40`, `$50`, … `$F0`, ending in
  the wait-forever pair; the Copper restarts from COP1LC at each
  vertical blank. Appending "a WAIT at line `$60`… ; a WAIT at line
  `$20`…" in that textual order makes the line-`$20` WAIT unreachable
  for ever: the beam is past line 32 by the time the list reaches it,
  and the list is reloaded before it comes round. **Fix:** state the
  list order explicitly — the line-`$20` WAIT/MOVE pair **first**, then
  the existing `$40`…`$F0` run with the line-`$60` pair inserted between
  `$50` and `$70`, then the wait-forever pair.
- **The border clock.** "(line `$60`, hpos `$E0` — **past HSTOP/2**)" is
  arithmetically wrong. HSTOP is 449 lores, i.e. 224.5 colour clocks;
  hpos `$E0` = 224 is the **split** clock (p0 = 448 in window, p1 = 449
  out), not a border clock. **Fix:** use hpos ≥ 225 (e.g. `$E2` = 226,
  the last clock of a 227-CCK line) and state where the MOVE actually
  lands given the Copper's own fetch cycles after the WAIT is satisfied
  — the scenario's entire point is per-colour-clock granularity, so the
  landing clock, not the WAIT clock, is the datum.

### C-4 — Scenario (xii) rests the playfield flag on the wrong ground, and omits DMACON

`specs/...:129-131`: "BPU 0 (**playfield quiet by F-DN17**)". F-DN17 is
node0068's *display* statement ("Shows only a background color; no
playfield is visible") and says nothing about `den_pf_quiet`. The flag
is 1 in this scenario because `den_load` never runs — no BPL1DAT write,
and `bpl_tick`'s gate excludes BPU 0 — so nothing clears it from its
reset value (ADR-0042 D1/D2; `check_denise_structure.sh` (15)). **Fix:**
say that, and state DMACON for the scenario explicitly (if it inherits
(ix)'s DMAEN|BPLEN|COPEN the argument needs the BPU-0 fetch gate; if it
does not, say so). Also make the expectation's units unambiguous:
"`den_spr` bit 0 set for the sixteen lores positions from 40" is
**thirty-two consecutive `den_spr` entries**, the buffer being per
period.

### C-5 — The `den_sprites`/`den_collide` mutation contradicts its own claimed outcome

D5 addendum `:566-569`: "`den_sprites`/`den_collide` **called in the
fast branch** (no golden fails — the figure regresses; check (10)/(12)
still pass…)". If the calls are added *in* the fast branch there are two
call sites and checks (10) and (12) **fail** — their counts are exactly
1 (`check_denise_structure.sh:381,416`). The mutation that leaves both
checks green is the one where the calls are **moved out of the branch**
— one site, executed on both paths. **Fix:** reword to "the two calls
moved OUT of the else branch, so they run on the fast path too (one call
site each: checks (10) and (12) still pass, no golden fails, the host
figure regresses — a performance-only mutation caught by obligation
14)", and add, as a separate row, "the calls **duplicated** into the fast
branch — caught by checks (10) and (12)".

### C-6 — Scenario (ix) is defined two different ways, and the harness can implement only one

D5 addendum `:530-534` calls (ix) "**the frozen busy guest itself**, run
one PAL frame after its display opens". The spec §2.1 defines it as a
register-driven reconstruction (DIWSTRT/DIWSTOP/DDF/BPLCON0/one
bitplane/Copper list/DMACON). The harness makes the ADR's reading
unavailable: `tests/machine/test_denise_quiescence.c:601-620` has two
drivers, MODE_REGISTER (per-clock records) and MODE_PROGRAM, and
MODE_PROGRAM loads a **hand-assembled listing array** (`load_listing(m,
k_lores, 68u)`, `:1350-1355`) and records **once per scan line only** —
it cannot load the `tests/execution/busy.c` image, and it would drop
every per-clock field (clxdat, den_hold, den_units, spr_out,
spr_sr_left) that ADR-0042 D4's golden is made of. Under §11.1 the ADR
outranks the spec, so as it stands Gate 3 is instructed to do the thing
the suite cannot do.

**Fix.** In the D5 addendum, define (ix) as "a MODE_REGISTER
reconstruction of the busy guest's display — the guest's own DIWSTRT
`$2C81`, DIWSTOP `$2CC1`, DDFSTRT `$38`, DDFSTOP `$D0`, BPLCON0 `$1200`,
BPL1MOD 0, its Copper list, and its audio channel if DMACON is to match
— **not** the guest binary, which this suite has no driver for; the
guest binary's own bit-identity is covered separately by the frozen busy
golden the spec §2 step 2 already names". Then either add AUDEN|AUD0 to
the spec's §2.1 (ix) DMACON or drop "one audio channel" from the ADR —
today they disagree, and audio changes nothing in the Denise record.

### C-7 — ADR-0037 D8's own placement clause for a horizontal twin is not addressed

D3' and the spec cite "ADR-0037 D8's discipline" as the authority for
moving the compare into a helper. D8's text
(`docs/adr/0037-denise-playfield.md`, Gate 3 bounds, second bullet) says
more than the discipline: *"one spelling: the helper `bpl_vertical_open`
already exists and `den_tick` calls it — no refactor is needed …;
**if a horizontal twin is written it lives beside it**, and every
existing suite stays byte-identical."* `den_in_window` is that
horizontal twin (plus the vertical conjunct), and the spec places it
beside `den_tick` (`am_chipset.c` ~:7516), not beside
`bpl_vertical_open` (:3616). The citation is not false — D8 does carry
the discipline — but it is incomplete on the one clause that speaks to
this exact case. **Fix:** name the clause in D3' and justify the
placement in one sentence (the helper is Denise's own composite test, it
takes `vertical_open` as an argument precisely so it adds no
`bpl_vertical_open` caller — check (6) stays at 2 — and it is not shared
with `bpl_tick`), or move it beside `bpl_vertical_open`. Either is
defensible; silence is not.

### C-8 — The A-i sweep is a phrase sweep only; the registers the release decides on were never swept by name

`docs/research_gate0.md:70-80` shows one sweep, over display/border/
background **phrases** plus the literal `COLOR00`. The protocol's A-i
requires "a search of its name (and its documented aliases) across the
ENTIRE node corpus" **for every register/signal/mechanism the release
decides on** — here DIWSTRT, DIWSTOP (the predicate's own registers) and
CLXCON/CLXDAT, SPRxPOS/SPRxCTL (the registers of the two steps it
skips). I ran that control:

```
LC_ALL=C /bin/grep -a -i -E '(DIWSTRT|DIWSTOP|CLXCON|CLXDAT|SPR[0-9x]POS|SPR[0-9x]CTL)'
```

over the flattened 746-node cache returns **37 nodes, 17 of them with no
disposition in the record**: node0011, node0025, node0026, node003F,
node0040, node00A5, node00B9, node00BA, node00BB, node00C7, node00CC,
node00CD, node00CE, node015C, node015D, node023F, node027F. I read all
seventeen. **Sixteen change nothing** — Appendix-A register-summary
tables (0025 CLXCON, 0026 CLXDAT, 003F SPRxCTL/POS, 0040
SPRxDATA/DATB), the sprite data-structure sections (00B9–00BB, 00CC–00CE),
manual-mode (00C7), ECS SuperHires (00A5, out of Roadmap §12 scope), and
three index/TOC nodes — all already ratified ground at R0428/R0429. The
**seventeenth pair, node015C/node015D, is where the sweep would have
surfaced B-1's node015B neighbourhood.** ("A node in cache with no
disposition recorded is NOT a consulted source, full stop.")

**Fix.** Show the register-name sweep command and its 37 hits, and add
the 17 dispositions (16 of them "consulted, irrelevant — ratified
register-summary/data-structure ground of R0428/R0429, no emission or
window rule"; node015B/015C/015D per B-1). Note in the record that this
condition is bookkeeping, not a hole: the nodes were read at this Gate 2
and none changes a finding.

### C-9 — Gates 0 and 1 on Fable is a rule-13 deviation and is not labelled as one

`docs/research_gate0.md:12-15` states the model in force honestly
(project `.claude/settings.json` carries `permissions` only — verified;
the session on Fable 5.1 by Francesco's own `/model`). But rule 13's
third bullet is explicit: *"Gates 0, 1, and 5 stay on Sonnet even in an
escalated release."* ADR-0042's own header sets the precedent for the
right wording: *"Gates 0–3 configured on Opus … — a rule-13 deviation
for Gates 0 and 1, recorded under rule 14."* **Fix:** add the same
clause to the release document's model-policy sentence and to the Gate 0
record: Gates 0 and 1 ran on Fable 5.1, a rule-13 deviation, recorded
under rule 14, at Francesco's own session-start-class choice; Gate 5 to
be stated when it runs.

### C-10 — F-OW9's widening follow-on has no row in the live register

D3' `:354-361` and F-OW9 record the follow-on ("widening the predicate
to `den_spr_quiet && out-of-window`") with an owner (the RTF track) and
a trigger (Gate 4's `den:border` figure short of the class). The
standing rule is that every disclosed residual carries owner and trigger
**in the live register**, not only in the ADR body. **Fix:** add the row
to `CUSTOM_CHIPSET_MILESTONE_STATE.md` §3d at Gate 5, with the same
owner and trigger, and cross-reference F-OW9 and D3'.

---

## Minor findings

- **m-1 — the dead store on the fast branch.** `in_window = 0;` (spec
  §1.3) has no reader: after step 5c nothing consults `in_window`
  (`am_chipset.c:7718-7772`; step 6 reads `merged`, `code`, `present`,
  and the hold reads `rgb`). It is harmless and it documents the
  constant, but §7.2 asks for the reason to be stated. Say "kept as the
  documented constant of step 4, though no kept step reads it", or drop
  it.
- **m-2 — the file's first `static inline`.** `src/machine/am_chipset.c`
  contains zero `static inline`; every local helper, `bpl_vertical_open`
  included, is plain `static`. Prefer `static int den_in_window(...)`
  for consistency with the helper it sits beside in the same file
  (§6.5); the header's `static inline` accessors are a different layer.
- **m-3 — the COLOR00 read is per period in the shape actually
  specified.** D3''s bullet "*One COLOR00 for the four periods*" and
  F-OW1's parenthetical "(or once per tick — F-OW4 shows the four reads
  see one value)" invite a reader to think the read was hoisted. The
  spec keeps `rgb = chipset->den_color[0];` **inside** the loop, so
  C-DN1's per-period timing is satisfied structurally and F-OW4 is a
  supporting argument about why per-CCK granularity is exact (against
  A3's per-line sweep), not a licence. Strike the parenthetical or mark
  it "not what this release implements".
- **m-4 — golden weight is unstated.** `tests/machine/frozen/` is 24 MB
  today; the per-line records are run-length encoded and compress to
  nothing on a **live** display line (908 distinct entries × three
  arrays). One PAL frame per scenario at per-clock granularity is
  ~71,000 clock records plus 313 uncompressible line records: (ix) and
  (x) together plausibly add several MB. Within ADR-0042 D4's length
  bound ("two PAL frames per scenario"), but new in kind. State the
  expected artifact size in the D5 addendum so Gate 3 is not surprised.
- **m-5 — 5.24 % vs 5.23 %.** F-OW6 cites `pmu_profile.md` session 2 for
  the border class at "5.24 %"; the file prints **5.23 %**
  (`pmu_profile.md:352`); ADR-0047's ratified table rounds to 5.24
  (`:101,126`). Say which number comes from which document.
- **m-6 — three inexact quotations.** All three claims are carried by
  their nodes, but the strings are not verbatim: node00B2 has "**an**
  object must be within the boundaries of the playfield display window"
  and "may not appear on **the** screen" (record: "the object", "on
  screen"); node0070 has `MOVE.W #$2C81,DIWSTRT(a0)` (record drops
  `(a0)`). Restore or mark the elisions.
- **m-7 — stale bookkeeping.** `CUSTOM_CHIPSET_MILESTONE_STATE.md:24`
  and the ledger row at `:904` still read "Gate 0 in progress" /
  "OPENED … Gate 0 in progress" after Gates 0 and 1 completed; and
  `tests/machine/test_denise_quiescence.c:21` still says "Twenty-three
  deterministic scenarios" where `k_scenarios[]` holds 24 (verified
  against the 24 goldens on disk). The suite header must be corrected to
  28 by this release anyway.
- **m-8 — one figure statement undispositioned.** A-iv-quater's
  disposition of Figure 3-24 (node02D0, opened — I opened the decoded
  image and confirm the record's reading: "Data Fetch 21 words" against
  "Display Window 320 bits (20 words)") omits the figure's own NOTE,
  "Fetching an extra word for scrolling will disable some sprites". It
  bears on DMA slots (R0410/R0428), not on emission, but A-iv-quater
  asks for per-figure content, not per-figure relevance. Add the
  sentence and its disposition. Figure 3-12 (node02CE) and the
  not-opened Figure 1-1 (node02CB, `Hard_Pics/1-1.pic`, undecoded in the
  cache) are dispositioned honestly and correctly.
- **m-9 — the diff will re-indent.** Enclosing step 4 through step 5c in
  an `else` branch re-indents ~70 lines including three large comment
  blocks. Unavoidable under the decided shape, but the spec's "not
  re-indented, not moved" (§1.3) refers only to step 6 and after. Say so,
  so Gate 4's bounds audit reads the diff correctly.
- **m-10 — D2's "no new call".** ADR-0047 D2's predicate paragraph says
  "no new call, no second spelling"; the release introduces a new helper
  with three call expressions. In context D2 plainly means no new
  `bpl_vertical_open` caller (its objection 1 says exactly that, "check
  (6) safe"), and check (6) does stay at 2 — but D3' should quote and
  interpret the phrase rather than leave a reader to reconcile it.

---

## What I verified and found correct

**The amendment's boundaries.** `git diff 847beb7 -- docs/adr/0042-denise-quiescence-gate.md`
shows exactly five hunks: the header bullet, D2's DIWSTRT/DIWSTOP row,
D3's "nothing moves above the loop" sentence, the new D3' section, and
the R0439 addendum to D5. **No ratified R0433 text was altered
anywhere else** — D1, D4, the alternatives (A)–(I), Consequences and
Future implications are byte-identical. The three in-place amendments
are marked and dated as ADR-0042's own convention requires, and the
header states plainly that "until R0439 freezes, the ratified text is
D1–D5 as they stand; D3' is a proposal inside them" — the right posture
under §11.1.

**A — fidelity of transcription: no drift, in either direction.** I
compared D3' clause by clause against ADR-0047 D2:

- *Predicate* — identical in substance and in operands
  (`den_pf_quiet && den_spr_quiet` and neither of `2·hpos`, `2·hpos+1`
  in `[HSTART, HSTOP)` with the vertical window open), and the code form
  matches `p = 2*hpos + (q >= 2)` at `am_chipset.c:7717` exactly: the
  two positions the predicate tests are precisely the two `p` values the
  four periods take.
- *Shape* — predicate hoisted, four-iteration loop kept, single guarded
  three-store block kept, single `den_hold = rgb;` kept, steps 4/5/5c
  computed only in the else branch, `den_sprites` and `den_collide` in
  the same textual order inside it. D2's five numbered objections
  (checks (6), (8), (11), (14), then (10) and (12)) plus check (15) —
  the seven the release document names — all survive, and I checked each
  against the script.
- *Grounds* — C-CX1 for collisions with the window half load-bearing on
  its own and the explicit "**NOT** because `code` and `present` are 0"
  (D1's C-6); `den_spr_quiet` load-bearing on its own via C-DS4;
  `den_color[]`'s two writers and ADR-0015 Decision 4's per-CCK order;
  per-CCK exact and per-line not (A3). Every one is transcribed, and
  none is strengthened or weakened.
- *Bound and projection* — ≤ 9.0 %, projection ~5.5 % explicitly "not a
  pass criterion". Correct, and correctly subordinated.
- *Register row* — restated as D2 instructed, and the restatement is
  **more** accurate than the ratified original: DIWSTRT/DIWSTOP are read
  once per colour clock into `hstart`/`hstop` (`am_chipset.c:7561-7562`)
  and it is the *compare* that is per period. The "not invalidated"
  conclusion still holds, because the predicate is recomputed from the
  live registers every tick.

**F-OW9 is true, and keeping the ratified predicate is the right
disposition.** I traced it in the code rather than accepting it. Step
4's else branch (`:7740-7743`) does not consult `den_pf_quiet`;
`den_colour` — the only consumer of `b`, `pf1`, `pf2` — is reachable only
under `in_window` (`:7719-7739`); `den_sprites`'s quiet return
(`:6986-6989`) and `den_collide`'s `!in_window` return (`:7336-7338`)
are likewise independent of it; and steps 1–3 sit **outside** the
proposed branch, so they keep running when the flag is 0. So the
equivalence of steps 4–5c needs only `den_spr_quiet` and the window
half. Keeping `den_pf_quiet` narrows the predicate — the fast path fires
strictly less often — so it is conservative in the safe direction and
cannot introduce a divergence. Implementing it as ratified is what
§11.1 requires; recording the finding, and recording that dropping it is
**not** a mutation any golden can or should catch, is exactly right and
protects Gate 3 from a false mutation row.

**C — the equivalence, re-traced against the code.** Under the
predicate, for each of the four periods:

- `in_window` is 0 for every period (the predicate's two positions cover
  all four `p` values);
- the else branch would give `code = 0`, `rgb = den_color[0]` — the fast
  branch's constants, read per period from the same array;
- `den_sprites` returns at its **first statement** with `*out_present =
  0` and `rgb` unchanged, reading and writing no sprite state
  (`:6986-6989`);
- `den_collide` returns before touching `clxdat` — its locals
  (`clxcon`, `mvbp`, `hits`, `cpf1/2`) are pure initialisations and the
  single `clxdat |=` is at `:7465`, after the return at `:7337`;
- step 6 stores `merged`, `code`, `present` under the unchanged
  `den_units` guard and `den_hold = rgb` at its one site — identical code
  on both paths;
- `b`, `pf1`, `pf2` keep their loop-top zeros and are read by nothing on
  the fast path; `p` is computed only in the else branch and is used
  nowhere else (`:7717`, `:7718`, `:7756` only);
- every value step 6 and the hold read — `merged`, `code`, `present`,
  `rgb` — is assigned on the fast branch before it is read.

The `hpos == 0` publication block runs *before* `hstart`/`hstop`/
`vertical_open` are computed (`:7528-7534` vs `:7561-7563`) and touches
`den_done_units`, `den_done_vpos`, `den_cur`, `den_units`,
`den_line_vpos` — none of which the predicate reads and none of which
the fast branch writes. **No interaction.** The two end-of-tick
re-derivations (`:7857-7878`) are each guarded on their flag being 0 and
the predicate requires both to be 1, so both are provable no-ops, and
`den_tick` remains a setter only (check (15) safe). Nothing in the loop
can invalidate `fast` mid-tick: `den_pf_quiet` is cleared only in
`den_load` and `den_spr_quiet` only in `am_chipset_custom_write`,
neither reachable from `den_tick`. **I found no divergence.**

**B — the helper is the right call.** Under §6.5 the alternatives are
worse: spelling the compare inline in the predicate is the second
spelling ADR-0037 D8 forbids; re-shaping the predicate into a
complement form (`!vertical_open || 2·hpos+1 < hstart || 2·hpos ≥ hstop`)
is a *third* spelling of the same rule and harder to check; computing
per-period defeats ADR-0047 D2's "once per tick". Moving the rule into
one helper with the per-period test as a caller is the change that
leaves the invariant checkable, and check (16) is the right instrument
for it. It does not disturb any existing check: (6) counts
`bpl_vertical_open(chipset` callers over model code and the helper takes
`vertical_open` as a parameter (still 2, and the V8 = /V7 complement
still spelled once file-wide); (8) and (11) count assignments the fast
branch does not make; (10) and (12) count call sites that stay at one
each, in order, inside `den_tick`; (14) is untouched because
`den_collide` is not called; (15) is untouched because no flag is
written. **Nothing counts `p >= hstart` today**, so check (16) is genuinely
new surface, and the two `den_in_window(...)` call expressions cannot
trip its first bullet (they do not contain the compare's text) and
comments cannot either (the script strips them with
`cc -fpreprocessed -dD -E` and fails loudly if the stripper is absent).

**E/F — the rest of Gate 0, and the citations.** I re-ran the record's
own sweep command: **55 of 746 nodes match**, exactly as claimed, and
**every one of the 55 is dispositioned** in the A-ii table — no "not
read" survives. A-iii's counts check out (746 `node*.html` in the cache;
the +1 against R0433's 745 is stated, not reconciled by assumption).
A-iv/bis/ter are satisfied by the sweep's own form (`LC_ALL=C
/bin/grep -a` on tag-stripped, newline-flattened text). A-iv-quater's
three figure dispositions are honest: I opened the two decoded images —
node02CE (Figure 3-12) does say "The background color shows through
where there are transparent sections of both playfields", and node02D0
(Figure 3-24) does show the display window (320 bits) inside the wider
fetch (21 words) — and node02CB (Figure 1-1) genuinely has no decoded
image in the cache, so "not opened, dispositioned by caption, and named
as the record's one open item" is the correct and disclosed answer.
Family B is answered by artifacts (B-i's convergences are of
discriminating passages, not a tally; B-ii's one disagreement is the
ADR-0047 A3 erratum, resolved in favour of the sources and the model;
B-iv leaves C-DS1's recorded outlier and C-CX1 alone).

On citations I checked every quotation in D3', the spec, the Gate 0
record and the release document against the cached nodes and the code.
**Every AHRM quotation is carried by the node it names** — node0067
("…is also displayed outside the defined display window, in the border
area" and Table 3-2's "background area and borders"), node004C ("only
the background color is displayed"), node0095/node0096 ("Color register
0 always defines the background color"), node006F ("You cannot display
objects outside of the defined display window"), node00B2/00B3/00B4,
node01CD verbatim, node002C ("the vertical bitplane DMA timing is
identical to the display windows"), node0068 ("Shows only a background
color"), node008F ("COLOR00, the color of the background"), node0169
("where the display actually starts … DIWSTRT"), node0070's
`MOVE.W #$2C81,DIWSTRT(a0)`, node0054's mid-frame COLOR00 reloads — with
only the three verbatim slips at m-6. **Every code citation in F-OW4 is
exact to the line**: `am_chipset.c:881` (`den_color[i] = 0u` in reset),
`:1541` (the COLORxx write case), `:3957`
(`cop_execute → am_chipset_custom_write_offset`). **Every convention
name is real and says what is claimed** — C-DN1, C-DN2, C-DS4
(window-independent presence), C-DS7, C-DS9, C-CX1 ("collisions register
only where the display window is open — a convention over a silence"),
C-DN8's amended trigger — checked against
`CUSTOM_CHIPSET_MILESTONE_STATE.md:632,633,647,650,652,656,639`. **Every
measured figure is carried by `pmu_profile.md` session 2**: 17.95 % /
23.86 % / 58.19 % of colour clocks at 70.1 / 73.6 / 194.0 net cycles
(`:333,350,352,354`), and the `none` busy ratio 125 (`:11`) — modulo the
0.01-point rounding at m-5. ADR-0015 Decision 4's per-CCK order is as
cited (timing, then every clocked participant, then the CPU's pending
access), and `check_denise_structure.sh` (1) independently pins the
Copper before `den_tick`, which is what makes F-OW4's granularity
argument true rather than plausible. The busy guest's own registers are
as the scenarios claim (`tests/execution/busy.c:175-176`, `:117-132`).
The `_Static_assert(sizeof(am_machine_t) == 1319016u)` the spec relies
on exists (`src/hal/rpi4/main.c:134`) and runs inside `verify` through
`tools/check_rpi4_driver_syntax.sh` (`CMakeLists.txt:2964`), so "no new
field, HAL figure untouched, stated not assumed" is a checked claim, not
an assumption.

**G — bounds and ownership.** The release document's scope, exclusions
and constraints match D3' and the spec, and nothing decided here exceeds
ADR-0047 D2. The three things R0439 decides on its own — the
`den_in_window` helper, check (16), and the scenario design — are
implementation- and test-layer, and none of them changes **what** is
computed or **when** a Display Representation line or a CLXDAT bit is
written: `den_line`/`den_code`/`den_spr` are still written four times
per colour clock at the same instants, and no collision bit is written
outside the window at all. Dossier §8's named §7.3 inversion is not
approached. The gate plan meets §7.5 (a decision of architectural
consequence recorded in an ADR, with alternatives, consequences and
future implications — carried by ADR-0047's own alternatives A1–A8 and
ADR-0042's (A)–(I), which D3' extends rather than reopens).

**Priority order (§7.3), applied.** Historical Fidelity first: the
change is an equivalence, proven step by step before it is measured, and
the two halves of the predicate are each shown load-bearing rather than
assumed. Architectural Correctness second: every single-site guard,
every producer and every layer boundary survives, and the one structural
novelty is pinned by a new check. Maintainability third: one spelling of
the window rule, a helper instead of a copy, no new field, no new
invalidation site. Reproducibility fourth: goldens generated from the
unmodified engine in commit 1 and reproduced byte for byte in commit 2,
the generator unchanged. Performance fifth, and explicitly last: the
bound is measured, the projection is labelled a projection, and Gate 4's
figure is recorded rather than made a criterion. **The order is
respected, including where it costs — F-OW9's cheaper predicate is left
unimplemented because the ratified text says otherwise.**

**Does this need a new ADR? No — and here is why, since "no new ADR" is
a conclusion to justify.** The architectural decision was taken and
ratified in ADR-0047 D2, whose own "Amends" clause says it "decides the
substance of an amendment to ADR-0042 … and defers only its
transcription into ADR-0042 to R0439". R0439 introduces no new CPU or
chipset state (the predicate is a function-local `int`; `am_chipset_t`
is unchanged and `sizeof(am_machine_t)` is asserted unchanged), no new
component relationship (no new caller, no new cross-engine call, no new
producer of presence or collision bits), no new convention (C-DN1,
C-DN2, C-DS4, C-DS7, C-DS9, C-CX1 are all preserved unchanged and none
is reopened), and no new boundary crossing (the change is entirely
inside `den_tick`'s per-period loop, in the engine layer, with the HAL
and the Platform Output side untouched — ADR-0047 D3 owns that side).
It amends exactly two ADR texts, both in place and both under decisions
whose owner is the Denise ADR family: ADR-0042's own D3 sentence and D2
row. **The correct instrument is the in-place amendment D3' as drafted,
and the count of new ADRs for this release is zero** — to be recorded as
such in the milestone state file at Gate 5, alongside the one new
structural check and the four new goldens.

**What would send this backward, and what would not.** Nothing here
needs to return to Gate 0's scope decision or to ADR-0047. B-1 is a Gate
0 record repair; B-2 and C-1/C-2 are spec §3 repairs; B-3, C-3 to C-6
are D5-addendum and spec §2.1 repairs. The release's scope, its
exclusions, its model policy and its gate plan stand as written.
