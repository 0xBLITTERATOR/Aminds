# Gate 2 — Architecture Review (attempt 2) — R0431 / ADR-0040

**Reviewer:** Opus 5 (`gate-architecture-review`), blind and independent.
No sight of the drafting session. Every finding below was formed FIRST
from the code at HEAD, the ratified ADRs and the mirrored AHRM corpus —
my own greps, parses, arithmetic and string matches.
`gate2_review_attempt1.md` was opened only AFTER my own findings were
complete, and then solely to check its B-1..B-5 and C-1..C-13 item by
item against the revision (§7 below). No finding in §§1-6 is inherited
from it.

**Model in force:** Opus (`claude-opus-5`), this subagent's ordinary
frontmatter default. The Machine Timing design-phase override does not
apply — this is the **Custom Chipset** milestone and that phase closed
2026-08-24 (`CLAUDE.md`'s own override section). Escalation of Gates 2
and 3 to Opus is Gate 0's own dependency-analysis finding
(`CONCURRENT_RELEASE_PROTOCOL.md` rule 13), which I do not re-litigate.
**No fallback observed**; neither settings file carries a
`fallbackModel` key.

**Settings and effort, read rather than assumed (§7.2).** Both files
actually in force:
`/home/francesco/projects/Aminds/.claude/settings.json` carries a
`permissions` block and nothing else — no model pin, no effort key.
`/home/francesco/.claude/settings.json` carries `"model": "opus"`,
`"agentPushNotifEnabled": true` and a `permissions` block. **Neither
file carries an `effortLevel` key**, so `CLAUDE.md`'s statement that the
user file "already forces `effortLevel: max` globally" remains untrue of
the files as they stand (O-6). The user-level `opus` pin is what makes
Gates 0/1's rule-13 deviation real, and the revision now records it
correctly (attempt 1's B-4 — closed, §7).

**Date:** 2026-09-04. **HEAD:** `f70757d`. **Artifacts reviewed:**
`docs/adr/0040-interlace-timing.md` (Proposed, revised once);
`releases/R0431_Interlace_Timing/docs/research_gate0.md`;
`releases/R0431_Interlace_Timing/R0431_Interlace_Timing.md`.
**Context read:** `CLAUDE.md`; Manifest §4.1, §6.3-§6.5, §7.2-§7.5,
§11.1, §14.2-§14.3, §15.6-§15.7, §16.2-§16.3; Roadmap §12;
`docs/guides/GATE0_RESEARCH_PROTOCOL.md`;
`CONCURRENT_RELEASE_PROTOCOL.md` ("Gate Model Policy", rules 10-15);
`CUSTOM_CHIPSET_MILESTONE_STATE.md` (§1 opener; rows at 384, 402, 424,
473, 497; the historical narrative at 1438);
`CORRECTNESS_CAMPAIGN_STATE.md` (H-1's full text, line 346); ADR-0013
(D1, D3, Future implications), ADR-0015 (D1/E3, D4), ADR-0025 (D1, D4,
I-6, Alternatives C and E), ADR-0026 D6, ADR-0027 D7, ADR-0028,
ADR-0036 D7, ADR-0037 (D2, D8.1), ADR-0039.
**Code read at HEAD:** `src/machine/am_timing.c` (all 145 lines),
`include/aminds/am_timing.h`, `src/machine/am_bus.c` (the whole grant
path), `include/aminds/am_bus.h`, the relevant blocks of
`src/machine/am_chipset.c` (I-6, VPOSR, `cop_tick`, `cop_condition_met`,
`spr_tick`/CC-21, the VERTB/TOD wrap, the POT stage, `den_tick`) and
`include/aminds/am_chipset.h`, `include/aminds/am_memory.h`,
`src/machine/am_machine.c`'s step paths, `src/hal/rpi4/main.c`,
`tests/check_bus_discipline.sh`, and eight test suites.

---

## 0. What is genuinely new

Three things, all confirmed genuinely new rather than variations the
project has already resolved:

1. **The master clock acquires an input.** Since R0325 `am_timing_t`
   has been a pure generator: nothing outside the clock has ever written
   a field of it. D3 makes a participant's register bit flow *into* the
   clock. This is the new architectural surface.
2. **The frame length stops being a constant.** `frame_line_count`
   (`am_timing.c:42-48`) returns one of two `#define`s today; D2 makes
   it `base + lof`, and with it the public §15.7 query
   `am_timing_lines_per_frame` changes meaning from "this standard's"
   to "the current field's".
3. **The NTSC line-length mechanism changes shape.**
   `current_line_length` (`am_timing.c:31-37`) tests `vpos & 1`; D1/D2
   replace it with a free-running flop. This is the one finding that
   reshapes an existing mechanism, and it touches H-1.

New CPU state: none. New machine state: three `uint8_t` (24 → 32 bytes
of `am_timing_t`, verified: 4+4+8+2+2+4 = 24 packed).

**Priority order (§7.3), applied.** *Historical Fidelity* forces the
flop over parity — node004D's four-field pattern discriminates them and
I re-derived both models (§2). *Architectural Correctness* is where the
release still has repairs owed (B-2). *Maintainability* is served by
refusing a second spelling of "base + 1" (Alternative D, rightly
rejected) and is where B-3's stale sourced identities sit.
*Reproducibility* is unaffected (three deterministic scalars, zeroed at
init including the new tail padding, no allocation). *Performance* is
argued in D3 and weighed against the wrong precedent (C-3).
*Development Convenience* is invoked nowhere, correctly.

**Boundaries touched, explicitly.** §14.2 Layer Responsibility: the
clock keeps sole ownership of machine time; the new edge is
bus→chipset (read) and bus→clock (write), both inside the one component
that already holds both pointers non-const (`am_bus.c:187`, `202`).
§14.3 No Leakage: the clock never reaches the chipset (alternative (d),
rejected), the chipset never writes the clock (alternative (b),
rejected). §15.6 State Ownership: `lof` and `long_line` become the
clock's own; `lace` is a per-CCK mirror of chipset state and is the one
place §15.6 needs an argument the ADR does not yet make (C-10, O-1).
§15.7 State Visibility: `am_timing_field_is_long` joins the query pair;
the header's "**Both** leave `*out` unmodified on error"
(`am_timing.h:164-171`) becomes "all three" (C-11). §16.2/§16.3: one
bit, one named carrier, no global state, no implicit path — verified
against all four checks in `tests/check_bus_discipline.sh`, none of
which is tripped (O-7).

**New ADR?** No second ADR is required, and that is a conclusion, not a
default (§7.5). D1-D4 are one coherent decision set about one component;
every boundary they cross is either preserved or amended in place
through ADR-0040 itself. The two boundaries that move — ADR-0015 D4's
per-CCK order and ADR-0013's interlace pre-commitment — are now named
and amended in place (attempt 1's B-1/B-2, closed), which is the right
form: this repository's own practice (ADR-0026's Amends record, "a
Manifest §24.2 controlled redefinition", transcribed at
`am_bus.h:60-66`) is in-place dated amendment, not a superseding ADR.
ADR-0025 Decision 1 is a third such boundary and is **not** yet named
(B-2).

---

## 1. Mechanism — item-by-item verification of D1-D4

I re-derived each of these against the code at HEAD. **The mechanism is
correct.** Every blocker below is a bounds, sourcing or governance
defect, not a design defect.

### D1 — three flops, reset 0: VERIFIED CORRECT

- `am_timing_init` already `memset`s (`am_timing.c:65`), so init needs
  no new line; `am_timing_reset` (`am_timing.c:82-86`) assigns by name
  and needs three more, which obligation 9 requires. The five bytes of
  new tail padding are zeroed by the init `memset` in both instances of
  every cross-instance `memcmp` suite, so determinism is unaffected. ✔
- `lace` reset 0 is sourced: node0022, string-matched in the corpus —
  "LACE =Interlace enable (reset on power up)". ✔
- `lof` reset 0 is I-6's ratified reading, now corroborated by
  node0085's Table 3-13. ✔
- `long_line` reset 0 preserves H-1's observable content (see D2). ✔

### D2 — the lengths and the tick order: VERIFIED CORRECT

- **Line wrap.** The existing tick evaluates `current_line_length`
  *inside the `if` condition* (`am_timing.c:108`); toggling the flop in
  the branch body preserves "the length of the line being LEFT" by the
  same construction. ✔ (One mutation this leaves unnamed: toggling
  *before* the comparison — C-9.)
- **Field wrap.** `frame_line_count` is evaluated at `am_timing.c:113`
  with the old `lof`; `lof` is written after. C-IL1 ("the field keeps
  the length it began with") therefore holds *mechanically*, not by
  discipline: `lof` has exactly one write point. ✔
- **Invariant.** `vpos < frame_line_count()` after the wrap because
  `vpos` is 0 and every count is ≥ 262; away from the wrap `lof` cannot
  change. Both long→short and short→long transitions checked. ✔
- **LACE = 0 is bit-for-bit R0430.** A flop reset 0 and toggled at every
  line wrap gives line *k* the value `k & 1` — identical to
  `am_timing.c:33` — and 262 is even, so every NTSC frame starts short.
  F-IL3's indistinguishability argument is correct, independently
  re-derived. ✔
- **The four-field pattern.** I re-derived node004D's four entries from
  a free-running flop: writing *s* for the flop at a field's first line,
  a field of *N* lines ends at `s ^ ((N-1) & 1)` and the next begins at
  `s ^ (N & 1)`. The cycle 262/263/262/263 from *s* = 1 reproduces
  "short field ending on short line / long field ending on long line /
  short field ending on long line / long field ending on short line" and
  returns to *s* = 1. ✔ The parity model produces only two of the four
  and never "short field ending on short line". ✔
- **238,875.** 1050 lines over four fields, exactly 525 long and 525
  short: 525 × 455 = 238,875 ✔ = 2 × 525 × 227½ ✔. Parity model:
  524 × 228 + 526 × 227 = 238,874 ✔ — the record's "one CCK short per
  two frames" is exact.
- **70,824 / 59,605.** 312 × 227 ✔; 131 × 455 ✔.
- **"a 263-line field is 132/131 lines" (D6/C-10)** ✔ — ⌈263/2⌉ of the
  starting length.

### D3 — the input path: MECHANICALLY CORRECT, and the ordering argument holds

**Review question 1, answered.** *Is step (0) — a participant READ ahead
of the tick — compatible with ADR-0015 D4's "current by construction"
convention?* **Yes.** I verified the grant/settle order in the code, not
from the ADR:

- For the two non-ESYNC classes the caller "performs its own transfer
  immediately, at this CCK, and the cycle's two colour clocks become
  debt, paid before anything can observe the machine again"
  (`am_bus.c:457-462`), and the debt is paid by `settle_debt` at the
  *next* access (`am_bus.c:55-67`, `626`). So a CPU BPLCON0 write at
  machine position P lands before any tick that leaves P; the next
  `enter_one_cck` publishes and then ticks. ✔
- For the Copper the same holds by a different route: a MOVE executes
  inside `am_chipset_tick`, i.e. step (2) of P, still before the next
  `enter_one_cck`. ✔
- Therefore D3's exact wording — "the value any tick consumes is
  BPLCON0's LACE as of the instant before that tick — there is no
  latency" — is **right for both writers**, and its corollary ("a write
  on the field's last colour clock is seen by that field's wrap, because
  the next entry publishes first and its tick IS the wrap") follows. ✔
- Nothing observes the machine between (0) and (1), so D4's convention
  is not weakened: the read consumes a value that was final at the end
  of the previous colour clock, and it is consulted only at a wrap. ✔
- **The publication point is complete, not merely well-placed** (O-5):
  `am_timing_tick` has exactly ONE call site in `src/`
  (`am_bus.c:42`, inside `enter_one_cck`), and every machine-time entry
  — `am_bus_settle`, `am_bus_elapse`, the denial loop, the ESYNC wait,
  `am_machine_step`'s idle clause (`am_machine.c:351`) — routes through
  it. There is no bypass path a later release could accidentally use.

**Status handling and the per-line alternative (review question 3).**
Checking and propagating the setter's status is right and
well-precedented: `am_bus.c` contains **zero** `(void)`-discarded
statuses, and the one place in the machine that does discard
(`am_chipset.c:7290-7299`, the CIA e/tod ticks) argues the discard
structurally — "there is nowhere for a failure to go: `enter_one_cck`
has already advanced the clock". In `enter_one_cck`'s step (0) there
*is* somewhere for it to go, because nothing has advanced yet. ✔
Alternative (e) (publish once per line at `hpos == 0`) is correctly
rejected: a write after hpos 0 of a field's last line would reach the
clock one field late. ✔ The **stronger** anti-drift argument is not
made and would cost one sentence: a mirror refreshed unconditionally
every colour clock cannot diverge from its source, while a per-line
mirror has a divergence window exactly one line wide (O-2). The cost
argument is weighed against the wrong precedent (C-3).

### D4 — VPOSR bit 15 from the flop: VERIFIED CORRECT

- `am_chipset_beam_read` is status-returning and already propagates
  (`am_chipset.c:3121-3196`), so a query call with propagation fits its
  shape; the composition's `AM_CHIPSET_VPOSR_LOF` literal
  (`am_chipset.c:2921`, used at `3179`) is the only substitution. ✔
- **The flop already describes the new field when VERTB latches.** The
  wrap happens inside the tick; `am_chipset_tick` then runs at
  (hpos 0, vpos 0) and latches VERTB (`am_chipset.c:7315-7350`). F-IL8's
  protocol — read LOF after VERTB — works as written. ✔
- **Obligation 4's numbers.** 312 = $138: V8 = 1 ✔, V7-V0 = 56 ✔
  (`am_chipset.c:3151`).
- **Field parity of the R0427 harness.** `test_denise_playfield.c:726`
  targets `g_m.timing.frame + 2u`, evaluated at the same frame in which
  the VPOSR read at `:716` lands (no stepping between them), so the two
  assertions share a field parity and move together. D6's reasoning is
  correct. ✔
- **VPOSW/VHPOSW stay unclaimed** ✔ — the mechanism writes no counter;
  ADR-0025 D4's trigger narrows rather than fires, and both statement
  sites are named (`am_memory.h:406`, `test_agnus_skeleton.c:978`).

**Review question 2, answered.** *Is the ADR-0013 clause honestly
satisfied, is in-place amendment the right form, and is routing VPOSR
through the query consistent with precedent?* **Yes, yes, and defensibly
— with one thing to say out loud.** The interface is explicit in all
three directions (setter, re-documented `am_timing_lines_per_frame`,
new `am_timing_field_is_long`), and `lof` is not a hidden flag because
it has a public reader the *production* path uses. In-place dated
amendment is this repository's own established form for a ratified
clause the milestone has now reached (ADR-0026's Amends record is the
precedent). Routing the VPOSR composition through the query **does**
depart from the chipset's own precedent of reading timing fields
directly (`am_chipset.c:3151`, `3181` read `timing->vpos`/`hpos`) — but
the departure is the right call for a reason the ADR should state: if
the new query had no production consumer it would be exactly the defect
Alternative D is rejected for ("no consumer"), and the cost is one
status branch per VPOSR read, not per colour clock (O-3).

### The 313th line, checked end to end

- **No engine hard-codes a field length.** I swept `src/` for `312`,
  `262` and `LINES_PER_FRAME`: outside `am_timing.c` every occurrence is
  in a *comment*. Field length reaches the engines only through the
  wrap. This is the single most reassuring fact about the release, and
  it is why the blast radius is as small as D6 claims — but two of those
  comments carry sourced identities that go stale (B-3).
- **Display Representation:** `den_line_vpos`/`am_display_line_t.vpos`
  are `uint16_t`; the line buffers are double-buffered per line
  (`am_chipset.c:6961-6966`), not frame-sized, so 313 lines overflow
  nothing; the vpos-312 line is published. Obligation 8 is achievable ✔
  (window $2C81/$2CC1 = lines 44-299, so vpos 312 is border ✔).
- **Copper:** `cop_condition_met` (`am_chipset.c:3608`) masks
  `vpos & 0x00FF`, so vpos 312 aliases to VP 56 — faithful, and the same
  function already documents 44/300 (`am_chipset.c:3594-3596`). The
  COP1LC restart (`am_chipset.c:3837`) fires once per field of either
  length ✔.
- **Sprites:** CC-21's restart at (hpos 0, vpos 1)
  (`am_chipset.c:4156`) fires once per field of either length ✔.
- **CIA:** CIA-B TOD is per *line* (`am_chipset.c:7317`), so a long
  field yields 313 ticks — faithful and unnamed (C-7); CIA-A TOD and
  VERTB are per field ✔.
- **POT:** the one place a field length is load-bearing beyond the wrap
  — B-3.
- **`sizeof`:** 24 → 32, so `src/hal/rpi4/main.c:100`'s `1318992u`
  moves by 8 ✔; `rpi4/main.c` is the only such assertion in the tree ✔.

### Gate 0 record

- **The sweep reproduces exactly.** I re-ran the record's own regex with
  Python `re` on `corpus_flat.txt`: **52 of 745 nodes**, and every
  per-node hit count in the 52-row table matches, node for node, with no
  node in my sweep missing from the table and none in the table missing
  from my sweep. ✔ (A-i, A-ii satisfied.)
- **Dispositions spot-checked** on every USED row and on eleven
  CONSULTED rows: node025E's "263" is a page number ("register, 263")
  ✔; node0035's HCENTER is ECS ✔; node00A3's "LOF copperlist (/SHF if
  interlaced)" is graphics.library's term ✔; node00A6 is correctly
  *banked* under Roadmap §12 ✔; node01AD names Figures 2-1, 3-5, 3-6
  and node0069's body carries 3-5/3-6 inline ✔.
- **Quotations:** I string-matched every quotation in the record and
  the ADR. All of F-IL2, F-IL4, F-IL5, F-IL6, F-IL7, F-IL8 (under its
  declared normalisation rule) and F-IL9 verify exactly, including the
  two attempt-1 repaired sentences. Four renderings still differ from
  the corpus by punctuation or line-break handling — C-4.

---

## 2. Blockers

### B-1 — a second frozen suite runs the LACE = 1 listing, and D6 says "No other frozen suite changes"

`tests/machine/test_denise_sprites.c` (R0428, frozen) carries its own
copy of node02CD's hires listing — `k_hires[103]`, whose fifth word is
`0x9204u` written to `$0100` (`test_denise_sprites.c:2157`) — and runs
it as a real 68000 program in group 10
(`:2296`, "node02CD's hires_playfield.asm loads", then `:2298-2312`).
It is **absent from D6's bounds**, which state "**No other frozen suite
changes.**" (`0040:306`).

Three separate problems:

1. The suite's own group-10 header states the claim the release
   falsifies: "**the Display Representation is byte-identical to
   R0427's for the three listings**" (`test_denise_sprites.c:2120-2122`).
   R0427's hires picture is the LOF = 0 arm's ($20050, byte offset
   80 + 160j). Under R0431 the same program alternates arms, so the
   hires member of "the three listings" is byte-identical only on short
   fields. This is precisely the "PERMANENTLY / stays so until the
   interlace release" claim correction D6 *does* prescribe for
   `test_denise_playfield.c` — owed here too, and unnamed.
2. I checked the assertions themselves: the hires arm asserts only
   `no_sprite_anywhere` (`:2310-2312`), which is field-independent, and
   `step_to_completed_line(&g_m, 100u, …)` (`:2308`) is reachable in a field of
   either length — so the suite most likely stays green. "Most likely"
   is exactly what a bounds list exists to remove, and obligation 1
   promises "every pre-R0431 assertion unchanged", which cannot be
   asserted of a file the ADR has not looked at.
3. The file is reachable by D6's **own** term list — `interlac` hits
   `test_denise_sprites.c:1503` (node00B5's "changing the resolution or
   interlace mode of…"). So this is not a term-list gap; it is an
   enumeration gap, in a release whose previous attempt already blocked
   on the same class.

**Remedy (bounded):** add `tests/machine/test_denise_sprites.c` to D6's
bounds with the sentence named (`:2120-2122`'s byte-identity clause,
re-worded to "byte-identical to R0427's for the two non-interlaced
listings, and for the hires listing on short fields"), and state
explicitly which of its group-10 checks are field-independent and why.

### B-2 — ADR-0025 **Decision 1** carries a statement R0431 falsifies, and is not in the Amends list

`docs/adr/0025-agnus-skeleton.md:106-112`, Decision 1, the ratified
VPOSR composition:

> `VPOSR = (LOF << 15) | (chip_id << 8) | ((vpos >> 8) & 1)` … Bit 0 is
> V8 ("Allows PAL line counts (313)"; **the literal 313 is unreachable
> in a 312-line model — one line, stated**).

R0431 makes the literal 313 reachable, and changes where `LOF` in that
formula comes from. ADR-0040's Amends list names "**ADR-0025**
Interpretation I-6 …, Decision 4 and Alternative E"
(`0040:39-43`) — Decision 1 is not named. D4 correctly names the *code*
comment that repeats it (`am_chipset.c:3159`, attempt 1's C-13), but the
code comment is the transcription; the ADR clause is the ratified
statement, and §11.1's authority order puts the ADR above the code.

This is the same class as attempt 1's B-1 (a ratified Decision amended
without being named), which the drafting session accepted as a blocker.

**Remedy (bounded, one list entry plus one clause):** add "**ADR-0025
Decision 1** (the VPOSR composition's LOF source becomes the field flop;
the parenthetical 'the literal 313 is unreachable in a 312-line model'
goes false — 313 is reachable in a long PAL field)" to the Amends list,
and add `docs/adr/0025-agnus-skeleton.md` to D6's list of ADRs annotated
in place and dated.

### B-3 — D6's sweep terms cannot reach the release's own constants (312 / 262), and two live sourced identities go stale — one of them behaviourally

D6's term list is `interlac|LOF|LACE|313|263|long_line|vpos & 1|odd
vpos|long line|short line|long field|short field|parity|I-6`
(`0040:312-317`). It omits **312** and **262** — the two numbers D2
re-documents as "the SHORT field's" — and omits any BPLCON0-value term,
without which the repository's only two LACE = 1 writes ($9204, $1234)
are unfindable except by luck. (D6's own `test_copper.c:839` disposition
depends on a term the list does not contain.) I ran the missing terms.
Two live sites fall out, both in `src/machine/am_chipset.c`, both
outside D6's bounds:

1. **`am_chipset.c:4059-4060`** — convention CC-21's own reasoning:
   "a channel still ACTIVE at the wrap (**any VSTOP >= 312**, or VSTOP <
   VSTART) is reachable and the two clauses say different things about
   it". 312 there is the PAL *short* field's line count; in a long field
   VSTOP = 312 is a real displayed line, not a value only reachable past
   the wrap. Comment-only (no `312` exists in code anywhere in `src/` —
   I checked), so this is stale reasoning, not a defect — but it is
   exactly the "second spelling of a field length" the release exists to
   remove.
2. **`am_chipset.c:7405-7419`, the POT stage — and this one is
   behavioural.** The comment records a *sourced identity*: "the NTSC
   arithmetic closes node0186's own guarantee exactly: **262 - 7 = 255,
   the full 8-bit range, which is WHY the manual can promise the counter
   'cannot overflow within the span of a single screen'**", and again
   "the **262-7=255 identity** would stop being true of the model". The
   counter is `uint8_t pot_cnt[]`, incremented once per line while
   running, and for an OPEN input the increment is unconditional —
   `chipset->pot_cnt[i]++;  /* never crosses; wraps */`
   (`am_chipset.c:7438`). In a **263-line NTSC field** the running
   window is 263 − 7 = **256** lines: the counter reaches 256 and wraps
   to 0, where R0430's model saturated at 255 *by construction of the
   frame length*. R0431 therefore makes an AHRM guarantee — transcribed
   into the code as a sourced identity — false under interlace, in an
   engine the ADR never mentions.

   I take no position on whether the wrap is historically right (it
   plausibly is: the hardware counts lines, and node0186's promise is
   itself a non-interlaced statement). What the Manifest does not allow
   is for it to happen silently: §7.2 No Magic and §6.4 No Fabricated
   Knowledge both bite, and this repository's own rule is that a
   disclosed residual carries an owner and a reopening trigger.

**Remedy (bounded):** add `312` and `262` and a BPLCON0-value term
(e.g. `BPLCON0` plus a bit-2 check on the literals it is written) to
D6's sweep list; add both sites to D6's bounds with the sentence named;
and add one Consequences bullet disposing the POT case — either as a
faithful consequence with a hardware-evidence trigger, or as a
convention C-IL6 with an owner and trigger in the register. Obligation 1
is unaffected: under LACE = 0 the identity still holds.

---

## 3. Conditions

**C-1 — `test_timing_master_clock.c` has far more than "its two
comments".** D6 says "no assertion changes … its **two** comments that
describe the implementation as parity … re-worded"
(`0040:300-305`). The assertions indeed stay green (every one runs on a
bare `am_timing_t`, `lace` 0 forever — verified). But the parity is
stated as the *mechanism* in at least a dozen places, most of them
assertion **messages**, which in this project carry the reasoning:
`:21-25` (the H-1 header block), `:74` (the future-work line, named),
`:120` (the closed-form oracle's comment, named), `:486` ("Tick
semantics, NTSC (H-1 convention)"), `:497`, `:502`, `:506`, `:520`,
`:524`, `:528`, `:532`, `:547-548` ("261 is odd and therefore 228 CCK
long under the H-1 convention; this is the one place where H-1's phase
is load-bearing"), `:623`. Each stays *true of the outcome* and becomes
*false about the cause*. Name them, or state the rule ("every message
naming H-1 as the mechanism is re-worded to the flop with the same reset
phase") — a rule is acceptable here, an undercount is not.

**C-2 — obligation 3's well-foundedness claim is over-stated.**
`0040:337-341` says the starting point "is well-founded for ANY enabling
instant", resting on "every pre-enable NTSC field is 262 lines". That is
true of a *first* enabling from reset, and false after any prior
interlace episode: obligation 7's own scenario (LACE cleared during a
long field, which completes at 263) leaves the flop's field-start phase
inverted, and the first short field after a *re*-enable then ends on a
LONG line — the same cyclic pattern entered one position later. The
four-field pattern is unaffected; the *anchor* is not. Scope the claim
("for any first enabling from reset, and after any even number of
completed odd-length fields"), or state the phase condition directly.

**C-3 — the cost argument is weighed against the wrong precedent.** D3
cites `cpu_slot_is_eligible`'s macro choice (`0040:191-199`). The
*closer* precedent is the three bus-consumed chipset predicates —
`am_chipset_bitplane_claims`, `am_chipset_copper_claims`,
`am_chipset_blitter_claims` (`am_chipset.h:2515`, `2540`, `2573`) —
which are `static inline` in the header, read one recorded scalar, and
each carry the contract "`chipset` must be non-NULL — the bus's own
wire, established at `am_bus_init`". `am_chipset_interlace_enabled` is
the same shape of thing (one bit, read by the bus, once per colour
clock, on a path at least as hot as the denial loop). Either adopt that
shape, or say in one sentence why this bit differs from its three
siblings. **Either way state the NULL contract**: D3 specifies "BPLCON0
bit 2, nothing else" for a function that will be called unguarded on the
per-CCK path (the bus's wiring rejects a NULL chipset at
`am_bus.c:187`, which is what makes the contract safe — say so).

**C-4 — four renderings presented as verbatim are not string matches,
and the record's claim that they were re-checked is therefore not
literally true.** F-IL4's repair note says "every remaining quotation in
this record was re-checked by string match"
(`research_gate0.md:217-219`). Four are not:
(i) `research_gate0.md:119-120` — the corpus reads "…control bit in
BPLCON0 **)**" (a space before the parenthesis, from the anchor tag in
`node0045.html`); (ii) `research_gate0.md:122` — node015F reads "Bits
14-1 **Unused**" with **no period**; the record inserts one before "Bit
0"; (iii) `research_gate0.md:155-158` and ADR-0040 obligation 3
(`0040:333-336`, labelled "verbatim as the oracle") render node004D's
four pattern lines with " / " separators; the corpus has four separate
lines and no slashes (verified in `node004D.html`); (iv) the Family B
row at `research_gate0.md:320` quotes node004D as "312 possible vertical
positions"; the sentence is "There are actually 262 NTSC (312 PAL)
possible vertical positions". (i), (iii) and (iv) are honest rendering
artefacts; (ii) inserts a character. **Remedy:** declare the rendering
rule once, the way F-IL8 already declares its own; remove the inserted
period; make the Family B row a paraphrase or quote the full sentence;
and re-word the "re-checked by string match" claim to what was actually
done.

**C-5 — the state-file trigger is quoted as something it does not say.**
`0040:423-425` says both rows go to "the narrowed trigger
`CUSTOM_CHIPSET_MILESTONE_STATE.md` already states (**"a primary-source
statement of the phase, or hardware evidence"**)". Line 384 of that file
reads "phase: primary-source statement or hardware evidence". Same
meaning, different words, inside quotation marks. Quote it as it stands
or drop the quotes.

**C-6 — D3's bench sentence is false of obligation 9's own bench.**
"The bench (a bare `am_timing_t` with no bus) therefore never
interlaces, which is the correct bench posture: no BPLCON0, no LACE."
(`0040:199-201`). Obligation 9 sets `lace` on a bare clock through the
setter and requires two wraps (`0040:359-365`). Scope the sentence to
the *pre-R0431* benches.

**C-7 — obligation 6 should name the per-line counter that legitimately
differs.** As written ("each occur exactly once per field of either
length") a Gate 4 reader may take it as "nothing else changes per
field". CIA-B's TOD is HSYNC-derived and ticks once per *line*
(`am_chipset.c:7317`), so a 313-line field yields 313 ticks — faithful,
and the one observable a program could use to distinguish field lengths
besides LOF. One clause closes it.

**C-8 — the Copper aliasing consequence is loosely worded.**
`0040:432-436`: "A Copper WAIT for VP 56 is satisfied twice in a long
PAL field". The comparison is `>=` on the masked composite
(`am_chipset.c:3608-3613`), so the condition is satisfied continuously
from vpos 56 to 255, unsatisfied from 256 to 311, and **re-satisfied at
vpos 312 alone**, whose low byte is 56. Say that; "twice" invites a
Gate 4 oracle that cannot be written.

**C-9 — one mutation is missing from D6's list.** The list catches "the
flop not toggled at the line wrap" but not "the flop toggled *before*
the length comparison", which is the likelier implementation slip (it
changes which line's length the wrap uses, on every NTSC line). Add it.

**C-10 — ADR-0025 Alternative (C) is the nearest ratified reasoning
about exactly this shape, and D3 does not confront it.**
`docs/adr/0025-agnus-skeleton.md:288-290`: "**(C) Cache hpos/vpos into
chipset state each tick.** Rejected: state duplication of the master
clock (§15.6 — one owner), and a stale-by-one-CCK read hazard the
argument shape cannot have." D1's `lace` is that alternative's mirror
image — a participant's register bit cached in the clock each tick — and
it is a §15.6 question the ADR currently answers only by assertion
("Not a decision of the clock's own"). The distinguishing argument is
available and short: the mirror is refreshed *unconditionally on every
colour clock*, so it cannot drift (which is also alternative (e)'s real
defect); it has *no public reader*, so no second source of truth is
exposed; the clock never *decides* the value; and the direction is
participant→clock **input**, not clock-state duplication. Add it to D3's
alternatives.

**C-11 — the §15.7 query pair becomes a trio.** `am_timing.h:164-171`
ends "**Both** leave `*out` unmodified on error". With
`am_timing_field_is_long` added it is three. D6 names the file for the
setter and the query; name this sentence too.

---

## 4. Observations (no action required)

**O-1 — the corpus supports D1's placement of `lace` in the clock, and
the record does not use it.** node0022's register summary line, string
matched: "**BPLCON0 100 W A D( E )** Bitplane control register (misc.
control bits)", and node0060 "BPLCON0 100 W **AD**( E )". BPLCON0 is
written to **both Agnus and Denise**. An Agnus-side latch of an
Agnus-relevant bit is therefore the hardware's own structure, not a
modelling duplication — the strongest available answer to §15.6 and to
C-10, from a node the record already marks USED (F-IL5).

**O-2 — the anti-drift argument for per-CCK publication is stronger than
the one given.** See D3 above.

**O-3 — routing VPOSR through the query rather than `timing->lof`
deserves its one sentence.** See review question 2 above.

**O-4 — the Gate 0 sweep is exact**, 52/745 with per-node counts
identical, re-run with Python `re` as A-iv-bis requires.

**O-5 — the publication point has no bypass**: one `am_timing_tick` call
site in `src/`, every time-advancing entry routed through
`enter_one_cck`. Worth stating in D3 as the reason step (0) is complete.

**O-6 — `CLAUDE.md`'s `effortLevel: max` claim remains untrue of the
files as they stand.** Neither settings file carries the key. Tenth
consecutive Gate 2 review to record it; Francesco's to fix or strike,
not R0431's.

**O-7 — no structural check is tripped.** All four checks in
`tests/check_bus_discipline.sh` re-read: (2) and (3) bind
`am_chipset.c`/`am_cia.c` and the new edge is a `const`-taking getter
*called from* `am_bus.c`; (4) is about storage writes. None fires.

**O-8 — obligation 10's technique matches the node.** node005C, string
matched: "you set an interrupt to the 680x0 just after the first line of
the display. When the interrupt is executed, you change the contents of
the COP1LC location register to point to the second list. Then, during
the vertical blanking interval, COP1LC will be automatically reset to
point to the original list." The ADR's parenthetical rendering (a Copper
MOVE setting INTREQ's COPER bit after a WAIT) is in-corpus technique
(node005B's own `DC.W INTREQ,$8010`) and the harness idioms already
exist (`test_copper.c:1435-1444`, `test_machine_interrupts.c:269-270`).
Achievable ✔.

**O-9 — obligations 1-10, achievability.** 1 ✔ (and see O-10); 2 ✔;
3 ✔ with C-2's scoping; 4 ✔ (312 → V8 1, VHPOSR 56); 5 ✔ (the arm
formula 160j / 80+160j matches ADR-0037 D8.1's `m = 80 + 160·j` and
$20050 = $20000 + 80); 6 ✔ with C-7; 7 ✔ (holds mechanically, see D2);
8 ✔; 9 ✔ — I re-derived it: (312+313) × 227 = **141,875**, first wrap
at 70,824, second at exactly 141,875, and `am_timing_field_is_long`
reads 0 / 1 / 0 across the three fields ✔; 10 ✔ per O-8.

**O-10 — the frozen suite's closed-form oracle becomes an independent
check of F-IL3.** `test_timing_master_clock.c:115-124`'s
`expected_position` derives positions from `vpos` **parity**,
deliberately "NOT by replaying the implementation's own incremental
algorithm". After R0431 the implementation uses a flop and the oracle
still uses parity, so their continued agreement *is* F-IL3's
indistinguishability claim, checked by an oracle written before the
claim existed. Obligation 1 could say so.

**O-11 — scope.** Roadmap §12 respected: A500 OCS, PAL reference; ECS
excluded everywhere it appears (node00A6 banked, node0035/009E/00A0/
00A2/00A3/00AD dispositioned out); the half-line VSYNC offset deferred
to Platform Output. `CUSTOM_CHIPSET_MILESTONE_STATE.md:38-39` names this
release as the milestone's remaining item. No Roadmap conflict, no
milestone drift.

**O-12 — `CUSTOM_CHIPSET_MILESTONE_STATE.md:1438`** ("the hires
listing's oracle derived (LOF = 0 branch, …)") is a sweep hit inside
R0427's *historical* Gate 2 narrative — closed history, correctly left
alone. Noting it so Gate 3's sweep dispositions it as such rather than
editing history.

---

## 5. Nothing here sends the release back to Gate 0 or Gate 1

I considered both and reject both. **Gate 0 (scope):** the research is
complete, the sweep reproduces exactly, the corpus supports every design
input, the silences are named with triggers, and B-3's POT finding is a
*consequence* of the approved scope, not an argument for changing it.
**Gate 1 (specification):** D1-D4 are mechanically correct as verified
in §1; the three blockers are naming, bounds and disclosure, each
repairable in the ADR's own text. The release document's scope,
exclusions and machine-configuration baseline are right as written; its
invariance sentence (`R0431_Interlace_Timing.md:53-56`, "four suites")
needs the fifth suite B-1 names.

---

## 6. Verdict

**FAIL — with bounded remediation.** The mechanism is right, and I
verified it independently for the second time: the flop, the two
lengths, the input path's ordering for both writers, the VPOSR source,
and every number in every obligation. What is not yet right is the same
family attempt 1 blocked on, one layer deeper: a **frozen suite that
runs the LACE = 1 listing** is still outside the bounds (B-1), a
**ratified Decision that R0431 falsifies** is still unnamed (B-2), and
the **sweep terms still cannot reach the release's own constants**,
which hides two stale sourced identities — one of them a real
behavioural consequence in the POT stage (B-3). Remediation is
**B-1..B-3 and C-1..C-11**, all against lines named above. No decision
must be re-taken, no research re-run, no oracle re-derived.

**Is a further blind attempt warranted?** **Not a full one.** B-1, B-2
and C-1..C-11 are verifiable by inspection: each names a file, a line
and the sentence owed. The single exception is **B-3's POT disposition**:
if the drafter closes it with a new convention (C-IL6) rather than a
disclosed consequence, that is new decision text with an owner and a
trigger, and one *targeted* blind re-review of that item alone would be
warranted before ratification — not a third full pass.

**This is a recommendation for Francesco, not a gate-pass.** Approval of
ADR-0040 and of R0431's passage past Gate 2 rests with him alone
(Manifest §6.3 and *Human and AI Collaboration*; Roadmap §3). My
recommendation is that ADR-0040 is **not yet ratifiable**, and that B-2
and B-3 in particular be put in front of him as what they are: one more
ratified clause of his that this release silently overtakes, and one
place where enabling interlace changes a counter's behaviour in an
engine nobody was looking at.

---

## 7. Closure check — attempt 1's B-1..B-5 and C-1..C-13

Verified item by item against HEAD `f70757d`, each against the artifact
text and, where it makes a claim about the repository, against the
repository.

| item | attempt 1 required | status at HEAD |
|---|---|---|
| **B-1** | name ADR-0015 D4 as amended; write out the (0)-(3) order; argue the participant read; add `am_bus.h` to D6 | **CLOSED.** Amends list `0040:35-38`; the amended order written out at `0040:156-162`; the argument at `0040:162-168` — and I verified it independently against `am_bus.c`'s grant/settle order, for both writers (§1 D3). `am_bus.h` in D6 at `0040:265-267`. The previous "ADR-0015 not touched" is explicitly corrected at `0040:47-50`. |
| **B-2** | quote ADR-0013's clause; satisfy it by argument or by an accessor; amend the bullet in place | **CLOSED.** Clause quoted verbatim at `0040:202-206` (string-matched against `0013:358-361` ✔); remedy (b)+(a) taken — `am_timing_field_is_long` added, `am_timing_lines_per_frame`'s contract re-documented, the bullet annotated in place. Honest satisfaction (review question 2, §1). One residue: the departure from the direct-`timing->` read precedent is taken without being named (O-3). |
| **B-3** | restore the two sentences; re-check the rest by string match | **CLOSED for the two named sentences** — F-IL6's node005C sentence and F-IL4's "or non-interlaced" both string-match the corpus now ✔. **The re-check claim is not literally true**: four renderings still differ (C-4). No fabrication remains; the residue is disclosure. |
| **B-4** | correct the model statement; record the rule-13 deviation; carry it into the ADR header | **CLOSED.** `research_gate0.md:9-18` and `0040:12-20` both now state what I read in the two files, and both record the deviation under rule 14 without a re-run ✔. |
| **B-5.1** | `test_denise_collisions.c:114` | **CLOSED** — `0040:293-294`. |
| **B-5.2** | `test_agnus_skeleton.c:177/191/507` + the VPOSW message | **CLOSED** — `0040:294-300`; all four sites named, assertions correctly identified as staying green (the suite never sets LACE ✔). |
| **B-5.3** | `am_chipset.h`'s "long line at ODD vpos" | **CLOSED** — `0040:270-273`; verified at `am_chipset.h:2356-2357`. |
| **B-5.4** | `test_timing_master_clock.c`'s two comments | **PARTIALLY CLOSED** — the two are named; ~a dozen further parity-as-mechanism sites are not (C-1). |
| **B-5.5** | `CORRECTNESS_CAMPAIGN_STATE.md` as a second state file | **CLOSED** — `0040:280-282` and the Consequences at `0040:419-428`; H-1's full text verified at `CORRECTNESS_CAMPAIGN_STATE.md:346` and the trigger quotation verified word-for-word ✔ (the *other* file's trigger is paraphrased — C-5). |
| **B-5.6 / B-5.7** | `am_bus.h`; ADR-0013 | **CLOSED** — see B-1, B-2. |
| **B-5, sweep terms** | extend with the parity spellings | **CLOSED as specified, still insufficient** — the seven terms are at `0040:312-315`; `312`, `262` and a BPLCON0-value term are still missing, and two live sites fall through (B-3). |
| **C-1** | correct the call-site count | **CLOSED and independently verified**: 15 sites — `am_bus.c:42` plus `test_timing_master_clock.c` ×7 (108, 353, 376, 438, 477, 504, 550), `test_memory_map.c` ×4, `test_esync_access.c` ×2, `test_audio_dma.c` ×1; `test_machine_timed_bus.c:961` is a string literal ✔. |
| **C-2** | state the ordering exactly; add the Copper writer | **CLOSED** — `0040:168-173`; correct for both writers (§1 D3). |
| **C-3** | weigh the per-line alternative; the cost; the status | **CLOSED in form**: (e) weighed at `0040:186-191` ✔ correctly; status decided at `0040:150-155` ✔ and consistent with `am_bus.c`'s zero-discard style, which I verified; cost argued at `0040:191-199` — but against the wrong precedent (C-3, this attempt). |
| **C-4** | obligation 9's tick count | **CLOSED** — `0040:359-365`; 141,875 re-derived ✔, two wraps ✔, 0/1/0 ✔. |
| **C-5** | the H-1 block re-worded, not preserved | **CLOSED** — `0040:257-264`; the "single home" sentence is now to be rewritten as "the single place that STATES the convention", with the other three sites pointing at it ✔. |
| **C-6** | split the invariant argument | **CLOSED** — `0040:126-131`. |
| **C-7** | obligation 10 to node005C's own technique | **CLOSED** — `0040:366-374`; matches the node's text, which I string-matched ✔ (O-8). |
| **C-8** | disclose the node02CD normalisation | **CLOSED** — `research_gate0.md:254`; under that rule every F-IL8 quotation matches ✔. |
| **C-9** | name the two harmless hits | **CLOSED** — `0040:306-312`; `test_copper.c:839`'s $1234 is indeed the only other LACE = 1 write reachable by value ✔ (I re-ran the value sweep: $9204 and $1234, nothing else) and `test_ports.c`'s "263" is a false positive ✔. |
| **C-10** | name `am_timing.h:87-89` and `:91-95` | **CLOSED** — `0040:253-258`; "132/131" verified ✔. |
| **C-11** | H-1's trigger reconciled in both files | **CLOSED** — `0040:419-428`, with the reason the milestone's work cannot discharge the phase ✔ (modulo C-5's quotation). |
| **C-12** | the ADR's own model line | **CLOSED** — `0040:12-20`. |
| **C-13** | `am_chipset.c`'s "313 unreachable" sentence | **CLOSED for the code comment** — `0040:229-230`; the *ADR-0025 clause* it transcribes is not (B-2). |
| **O-2** (folded) | obligation 3's well-foundedness | **FOLDED, over-stated** — `0040:337-341` now claims "for ANY enabling instant" (C-2). |
| **O-9** (folded) | the Copper aliasing consequence | **FOLDED, loosely worded** — `0040:432-436` (C-8). |

**Summary of closure:** 4 of 5 blockers fully closed; B-5 closed in
every item it enumerated and still short by the class it was about. 13
of 13 conditions closed in form, 2 with residues carried forward here
(C-3's precedent, C-4's quotation claim). The revision did the work it
was asked to do; what it did not do is generalise it, which is why this
attempt's B-1 and B-3 are the same shape one level out.
