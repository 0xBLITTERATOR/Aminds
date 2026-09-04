# Gate 2 — Architecture Review (attempt 3, TARGETED) — R0431 / ADR-0040

**Scope.** One item only, as attempt 2's verdict asked ("one targeted
blind re-review of that item alone would be warranted before
ratification — not a third full pass"): the new convention **C-IL6** —
its D5 entry (`0040:293-306`), its Consequences bullet (`0040:546-549`)
and the D6 bounds sentence about the POT stage (`0040:383-385`, with
its sweep disposition at `0040:390-392`). Nothing else in the ADR is
re-reviewed.

**Reviewer:** Opus 5 (`gate-architecture-review`), blind and
independent. My view of the POT counter was formed FIRST from
`src/machine/am_chipset.c`, `include/aminds/am_chipset.h`,
`tests/machine/test_ports.c`, the mirrored AHRM corpus and ADR-0033 —
my own greps, parses and arithmetic. C-IL6's text was read only after
§1 below was complete.

**Model in force:** Opus (`claude-opus-5`), this subagent's ordinary
frontmatter default. Read rather than assumed (§7.2): this
repository's `.claude/settings.json` carries a `permissions` block and
nothing else — no model pin, no effort key; `~/.claude/settings.json`
carries `"model": "opus"`, `"agentPushNotifEnabled": true` and a
`permissions` block. **Neither file carries an `effortLevel` key**, so
`CLAUDE.md`'s claim that the user file "already forces
`effortLevel: max` globally" remains untrue of the files as they stand
(attempt 2's O-6, unchanged). The Machine Timing design-phase override
does not apply — this is the Custom Chipset milestone and that phase
closed 2026-08-24. **No fallback observed**; neither file carries a
`fallbackModel` key.

**Date:** 2026-09-04. **HEAD:** `d81d4a5`.

---

## 1. Independent derivation, before reading C-IL6

**The mechanism, from the code.** `pot_cnt[4]` is `uint8_t`
(`am_chipset.h:1999`). Per line boundary (`am_chipset.c:7422-7445`):
if `pot_resetline > 0` it decrements and nothing counts; otherwise, for
each running channel, an OPEN channel increments unconditionally
(`:7437-7438`, `/* never crosses; wraps */`), a closed one increments
while below `pot_target` and otherwise clears its running bit. START
(`:7368-7405`) zeroes the four counters, sets all four running, clears
the OUT-configured ones, loads `pot_resetline` 7 (NTSC) / 8 (PAL) and
consumes the bit. The START-applying boundary is itself discharge line
1, so boundaries 1..7 consume the NTSC window and boundary 8 is the
first count.

**The arithmetic.** NTSC short field: increments at boundaries 8..262 =
**255** — full scale exactly, no wrap. NTSC long field: boundaries
8..263 = **256** — the 256th increment takes 255 → 0. R0431's premise
is arithmetically correct.

**But the wrap is not gated on interlace, and this is the first thing
C-IL6 understates.** The open branch never clears `pot_running` and
`pot_resetline` stays 0, so an open channel free-runs *across* field
boundaries and wraps every 256 lines until the next START. Interlace
changes only *whether* that instant falls inside the field the START
was issued in — and only on NTSC. On **PAL it already does**: 312 − 8 =
304 > 255, so an open input wraps at boundary 264, well inside a
312-line screen, at LACE = 0, and has done since R0418.

**The corpus, string-matched.** node0186, verbatim: *"Nothing in the
system prevents the counters from overflowing (wrapping past a count of
255). However, the system is designed to insure that the counter cannot
overflow within the span of a single screen. This allows you to know
for certain whether an overflow is indicated by the controller."* Two
separate statements: a **mechanism** (no anti-overflow logic exists; the
counter wraps past 255) and a **system-design property** (a legal
controller crosses before it can). The second is a claim about the
designed resistance range (node010D: 528k max), not about a clamp — and
its final sentence says an observed overflow is *informative about the
controller*, which is exactly the open-input case. node010D and node0187
say nothing about overflow, saturation, or the counter under interlace.
The corpus's only statement about the counter under a changed line
count is node00AC (ECS, corroboration only under Roadmap §12): "with
programmable scan rates, the values read from these registers will
differ. Generally, the faster the scan rate, the smaller these values
become" — the count tracks the field's line rate and is neither clamped
nor normalised.

**My conclusion, formed independently.** Wrap is right, and saturation
is not merely an invented rule — it would **contradict a documented
one**. But the wrap is **transcribed**, not conventional; and the
question is **not new**: ADR-0033 ratified it in 2026 at R0418,
including the in-screen case, on PAL.

---

## 2. Findings

### B-1 — C-IL6 declares the corpus silent where it speaks; the wrap is transcribed, not a convention

C-IL6 (`0040:303-305`) says: "The wrap is the behaviour that ADDS NO
RULE (no saturation is invented); **it is a convention, not a
reading**", resting on "the corpus says nothing about the 263-line
field". The premise is true of the *field*; the conclusion is false of
the *counter*, which is what the disposition is about. node0186 states
the wrap affirmatively and in the same breath states that nothing
prevents it. Entering a sourced behaviour in the conventions register
as an unsourced choice is a §6.4/§7.2 defect in the less usual
direction: over-claiming uncertainty is still misattribution, and this
project's register is an inventory of choices the corpus does not
make. D5 sends all six rows to the state file **verbatim at
ratification** — so this would become permanent at the one hard stop.

### B-2 — ADR-0033 already ratified this disposition, contains the causal statement R0431 actually falsifies, and is named nowhere in ADR-0040

`docs/adr/0033-ports-potentiometers.md`, ratified:

- `:155` — "if `pot_open` is set for it, increment **(wrapping
  255→0)**". The wrap is ratified model behaviour since R0418.
- `:160-163` — "Wrapping is faithful for a legal input too, but cannot
  happen within one screen for one: an in-spec resistance crosses at or
  before full scale (node0188 — 528K max, 0.047 µF, 'a maximum time of
  16.6 milliseconds for charge to full value, ie. one video frame
  time')."
- `:181-184` — "The open input is out of that envelope by
  construction, and **on PAL (312 − 8 = 304 countable lines) it does
  wrap in-screen** — a disclosed consequence of an out-of-spec input,
  not a violation of node0186."

Same behaviour, same conclusion, same rationale, already ratified, and
already covering the in-screen case with no interlace at all. R0431
raises no new question here; it extends a settled disposition from PAL
to the NTSC long field. This is the "variation the project has already
resolved once" case, and the release does not cite the resolution.

What R0431 **does** falsify is ADR-0033's *causal* sentence at
`:141-144`: "the arithmetic closes node0186's guarantee exactly — NTSC
262 − 7 = **255**, the full 8-bit range, which is *why* the manual can
promise the counter 'cannot overflow within the span of a single
screen'." That "why" is already wrong inside ADR-0033's own text — PAL's
304 does not close, as the same ADR says four paragraphs later — and
R0431 makes it wrong on NTSC too. The real ground of the guarantee is
node0188's charge envelope, which ADR-0033 also states.

**ADR-0033 appears nowhere in ADR-0040**: `grep -n "0033|node0188|
CC-31|CC-36" docs/adr/0040-interlace-timing.md` returns nothing. It is
absent from the Amends list (`0040:35-64`), which names ADR-0013,
ADR-0015 D4, ADR-0025, ADR-0026 D6, ADR-0027 D7, ADR-0037 and ADR-0039.
D6 reaches only the *code comment* that transcribes the sentence, not
the ADR whose ratified text carries it. **This is precisely the class
that attempt 1's B-1 and attempt 2's B-2 blocked on, third occurrence.**

### B-3 — D6's sweep disposition of `test_ports.c`'s "263" is factually wrong, and it dismisses this item's own live site

`0040:390-392` disposes "`tests/machine/test_ports.c`'s '263' (a
sprite-position sum, a false positive)". `test_ports.c` contains no
sprite code and no sprite-position sum. Its only two "263" occurrences
are both inside `test_full_scale_and_wrap`, and both are the exact
claim R0431 makes conditional:

- `:309-310` (comment) — "the OPEN input, which never crosses: NTSC
  does not wrap in-screen (7+256 = 263 > 262), PAL does (8+256 = 264 <
  312)."
- `:318-320` (assertion message) — "an OPEN channel on NTSC is at 255
  after one frame — it has NOT wrapped in-screen (**it would need a
  263rd boundary**)."

Under R0431 a 263rd boundary exists in a long NTSC field; both need
"under LACE = 0". The most load-bearing sweep hit in this item was
dispositioned away on a false description of the file. (Note also that
`:329-332` already asserts the PAL in-screen wrap — the release's own
suite carries the precedent B-2 says is unnamed.)

### C-1 — the Consequences bullet mis-states what changes

`0040:546-549`: "The POT stage's open-input counter wraps in a 263-line
NTSC field (C-IL6): **the only behavioural change outside the clock and
VPOSR**". Two corrections: (i) no POT code changes — the effect is
strictly *downstream of* the clock change, not outside it; (ii) it is
not the first in-screen wrap the model has — ADR-0033 ships one on PAL.
Re-word to: *extends to the NTSC long field the in-screen open-input
wrap ADR-0033 already ratified and disclosed for PAL*. The bullet's
closing clause ("under LACE = 0 the 262 − 7 = 255 identity holds as
before") is correct and is asserted at `test_ports.c:294-307`.

### C-2 — C-IL6 states the mechanism more narrowly than the model implements it

The counter does not wrap "in a 263-line field"; it wraps 256 line
boundaries after the discharge window ends, wherever that lands, and
free-runs across field boundaries until the next START (§1). Any
surviving sentence should say that, or a Gate 4 oracle will be written
to the wrong condition.

### C-3 — if any row survives, it must name the field and not create a second owner

A state-file row read in two years should name `pot_cnt[4]`, u8
(`am_chipset.h:1999`), and should point at ADR-0033's own residual for
this matter, which already carries owner and trigger ("Owner: the
milestone release flow; trigger: a source giving the PAL charge
envelope, or hardware evidence", `0033:163-166`). C-IL6's trigger —
"hardware evidence of the counter's value read after a 263-line field
with an open input" — is concrete, falsifiable and observer-independent,
and satisfies the repository's owner+trigger rule **in form**. Its defect
is substantive: it attaches a trigger to a sourced proposition and puts
a second owner on a question ADR-0033 already owns.

### O-1 — on the rejected alternative

Saturating at 255 is rightly rejected, and for a stronger reason than
C-IL6 gives: it would not merely add an undocumented rule, it would
contradict node0186's documented one. The chosen *behaviour* is correct
and needs no code change. Only its label, its novelty claim and its
ownership are wrong.

### O-2 — outside this item

Nothing else I happened to read looked plainly wrong.

---

## 3. Bounded remedy

Documentation only. No code change, no spec change, no Gate 1 or Gate 0
reopening; `src/machine/am_chipset.c` is correct as it stands.

1. **Drop C-IL6 as a convention.** D5 returns to five (C-IL1–C-IL5);
   the "all six ... verbatim" sentence and the D6/Consequences
   cross-references follow.
2. **Name ADR-0033 in the Amends list**, in place and dated: its
   per-line paragraph's *"which is why the manual can promise"* sentence
   (`0033:141-144`), narrowed — the 262 − 7 = 255 identity is an NTSC
   short-field coincidence, not the mechanism; the guarantee rests on
   node0188's charge envelope and an open input is outside it by
   construction (ADR-0033's own words at `:181-184`).
3. **Re-word the Consequences bullet** per C-1, as a faithful
   consequence with ADR-0033 named, not a convention.
4. **Correct D6's sweep disposition** per B-3 and add
   `test_ports.c:309-310` and `:318-320` to D6's bounds as claim
   corrections ("under LACE = 0"). The assertions stay green — verified:
   `test_ports.c` writes BPLCON0 nowhere (its only `0x0100` hits are
   POTGOR's DATLX mask at `:360`, `:363`, `:371`), so `lace` is 0, the
   flop resets 0, and the fields remain 262/312 exactly as before.
5. **The POT stage's code comment** (`am_chipset.c:7378-7382`,
   `:7415-7419`) still gains the sentence D6 already provides for, with
   "convention C-IL6" replaced by "ADR-0033 as amended by R0431".

---

## 4. Verdict for the item

**FAIL.**

The behaviour is right; the disposition around it is not. B-2 alone is
disqualifying and is the third appearance of one class — a ratified
statement in another ADR falsified by this release without that ADR
being named in Amends (attempt 1 B-1: ADR-0015 D4; attempt 2 B-2:
ADR-0025 D1; now ADR-0033's per-line paragraph). B-1 would enter a false
sourcing claim into the permanent register at the one hard stop this
project has. B-3 is a sweep disposition contradicted by the file it
names. The remedy is bounded, documentation-only and does not send the
release back to Gate 0 or Gate 1.

**Answering task item 3 directly.** "Wrap, the behaviour that adds no
rule; a convention, not a reading" is **half honest**. Choosing wrap
over saturation is honest and correct under §7.2 and §6.4. Calling it a
convention is not: node0186 states it. And calling it new is not:
ADR-0033 ratified it, in-screen, on PAL.

---

## 5. Overall standing of ADR-0040

Attempt 2 stated that with its own findings closed everything else was
verifiable by inspection. I re-checked its B-1..B-3 and C-1..C-11 at
HEAD:

| Item | At HEAD `d81d4a5` | Where |
|---|---|---|
| B-1 second frozen suite | CLOSED | `0040:369-377` (`test_denise_sprites.c`, `k_hires`/`$9204`, group 10) |
| B-2 ADR-0025 **D1** in Amends | CLOSED | `0040:50-55` |
| B-3 sweep terms + two live sites + POT | **PARTLY** — terms `312`/`262`/`BPLCON0`/`$9204`/`$1234` added and the CC-21 and POT sites added, but the POT disposition chosen is defective (§2 B-1..B-3) | `0040:377-397` |
| C-1 H-1 messages: rule not count | CLOSED | `0040:361-368` |
| C-2 obligation 3 scoped | CLOSED | `0040:430-431` |
| C-3 predicate shape + NULL contract | CLOSED | `0040:163-171` (three siblings named) |
| C-4 quotations / rendering rule | CLOSED (checked (ii) and (iv) by string match; (i) and (iii) not re-verified in this targeted pass) | `research_gate0.md:218`, `:119-124`, `:326` |
| C-5 trigger quoted as it stands | CLOSED | `0040:530` |
| C-6 bench sentence scoped | CLOSED | `0040:233-236` |
| C-7 CIA-B TOD per-line clause | CLOSED | `0040:451-453` |
| C-8 Copper aliasing worded exactly | CLOSED | `0040:540-545` |
| C-9 missing mutation | CLOSED | `0040:483-485` |
| C-10 ADR-0025 Alternative C confronted | CLOSED | `0040:56-57`, D3 |
| C-11 §15.7 pair → trio | CLOSED | `0040:403` |

**Therefore:** thirteen of fourteen are closed and B-3's remaining half
is exactly the item reviewed here. **With this item remedied as §3
states, ADR-0040 as a whole stands at PASS WITH CONDITIONS.** At HEAD it
does not: the Amends omission (B-2) is a blocker.

**Authority.** This is a recommendation for Francesco, not a gate-pass.
Gate 2 approval, and ratification of ADR-0040 and of whatever the D5
register finally carries, are his alone (Manifest §6.3, *Human and AI
Collaboration*; Roadmap §3).
