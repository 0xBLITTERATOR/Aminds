# Gate 2 — Architecture Review (attempt 1) — R0431 / ADR-0040

**Reviewer:** Opus 5 (`gate-architecture-review`), blind and independent.
No sight of the drafting session. Every in-repo fact, every AHRM
quotation, every derived number and every sweep below was re-derived
here — from the mirrored corpus, from the code at HEAD, and from my own
greps, parses and arithmetic. Prior releases' Gate 2 reviews were opened
only for format and for the standing observations, never for findings.

**Model in force:** Opus (`claude-opus-5`), this subagent's ordinary
frontmatter default. The Machine Timing design-phase override does NOT
apply — this is the **Custom Chipset** milestone and that phase closed
2026-08-24 (`CLAUDE.md`'s own override section says so). Escalation to
Opus for Gates 2 and 3 is Gate 0's own dependency-analysis finding under
`CONCURRENT_RELEASE_PROTOCOL.md` rule 13, which I do not re-litigate.
**No fallback was observed**; neither settings file carries a
`fallbackModel` key.

**Effort and settings, stated rather than assumed (§7.2).** I read both
files actually in force.
`/home/francesco/projects/Aminds/.claude/settings.json` carries a
`permissions` block and nothing else — no model pin, no effort key.
`~/.claude/settings.json` carries **`"model": "opus"`**,
`"agentPushNotifEnabled": true` and a `permissions` block. **Neither
file carries an `effortLevel` key**, so `CLAUDE.md`'s statement that the
user file "already forces `effortLevel: max` globally" remains untrue of
the files as they stand (Observations, O-6). The user-level `opus` pin is
load-bearing for a finding below (B-4).

**Date:** 2026-09-04. **Artifacts reviewed at HEAD `460fd82`:**
`docs/adr/0040-interlace-timing.md` (ADR-0040, Proposed);
`releases/R0431_Interlace_Timing/docs/research_gate0.md`;
`releases/R0431_Interlace_Timing/R0431_Interlace_Timing.md`.
**Context read:** `CLAUDE.md`; Manifest §4.1, §6.3–§6.5, §7.2–§7.5,
§11.1, §14.2–§14.4, §15.6–§15.7, §16.2–§16.3; Roadmap §12;
`docs/guides/GATE0_RESEARCH_PROTOCOL.md`;
`docs/guides/CONCURRENT_RELEASE_PROTOCOL.md` ("Gate Model Policy", rules
10–15); `CUSTOM_CHIPSET_MILESTONE_STATE.md` (§1 opener, register rows at
lines 384, 402, 424, 473, 497); `CORRECTNESS_CAMPAIGN_STATE.md` (the
register's full text, line 346); ADR-0013 (Decision 1, Decision 3,
Future implications), ADR-0015 (Decision 4, E3), ADR-0025 (I-6,
Decision 4, Alternative E), ADR-0026 (Decision 6), ADR-0027 (D7),
ADR-0028, ADR-0036 (D7), ADR-0037 (D2, D8.1), ADR-0039.
**Code read at HEAD:** `src/machine/am_timing.c` (all 145 lines),
`include/aminds/am_timing.h`, `src/machine/am_bus.c`,
`include/aminds/am_bus.h`, the relevant blocks of
`src/machine/am_chipset.c` and `include/aminds/am_chipset.h`,
`include/aminds/am_memory.h`, `src/hal/rpi4/main.c`,
`tests/check_bus_discipline.sh`, and the five test suites named below.

---

## 0. What is genuinely new

Three things no prior release has established, and I confirm all three
are genuinely new rather than variations the project has already
resolved:

1. **The master clock acquires an input.** Since R0325 `am_timing_t` has
   been a pure generator: `am_timing_init` fixes `standard`,
   `am_timing_tick` derives everything else from per-standard constants,
   and nothing outside the clock has ever written a field of it. D3
   makes a participant's register bit flow *into* the clock. This is the
   architecturally new surface; it is not a variation on anything.
2. **The frame length stops being a constant.** `frame_line_count()`
   (`am_timing.c:42-48`) currently returns one of two `#define`s. D2
   makes it `base + lof`, i.e. state-dependent, and with it
   `am_timing_lines_per_frame()` — a *public* observability query
   (§15.7) — silently changes meaning from "this standard's line count"
   to "the current field's line count".
3. **The NTSC line-length mechanism changes shape.** `current_line_length`
   (`am_timing.c:31-37`) tests `vpos & 1`; D1/D2 replace that with a
   free-running flop. This is the one finding that reshapes an existing
   mechanism rather than adding one, and it touches hypothesis H-1.

New CPU state: none. New *machine* state: three `uint8_t`.

**Priority order (§7.3), applied.** Historical Fidelity is what forces
the flop over parity (F-IL3 discriminates them and the corpus speaks);
Architectural Correctness is where the release is weakest (B-1, B-2);
Maintainability is served by keeping one spelling of "base + 1"
(Alternative D, rightly rejected); Reproducibility is unaffected (three
deterministic scalars, no allocation); Performance is the only place I
would have expected an argument the draft does not make (C-3);
Development Convenience is not invoked anywhere, correctly.

---

## 1. Item-by-item verification of the mechanism (D1–D4)

I re-derived each of these myself against the code at HEAD. **The
mechanism is sound.** Every blocker below is a governance, sourcing or
bounds defect, not a design defect — which is why the remediation is
bounded and why I do not send this back to Gate 0.

### D1 — three flops, reset 0: **VERIFIED CORRECT**

- `lace`, `lof`, `long_line` as `uint8_t`, zeroed by init and reset.
  `am_timing_init` already `memset`s the struct (`am_timing.c:65`), so
  init needs no new line; `am_timing_reset` (`am_timing.c:82-86`) clears
  four fields by name and will need three more, which D6 obligation 9
  correctly requires.
- Reset 0 for `lace` is sourced: node0022, verbatim in the corpus,
  "LACE =Interlace enable (reset on power up)" — I confirmed the exact
  string. ✔
- Reset 0 for `lof` is I-6's ratified reading, now corroborated. ✔
- Reset 0 for `long_line` preserves H-1's observable content. ✔ (see D2.)

### D2 — the lengths and the tick order: **VERIFIED CORRECT**

- **Order.** The existing tick evaluates `current_line_length` *in the
  `if` condition* (`am_timing.c:108`), before `vpos` advances — that is
  what makes it "the length of the line being LEFT". Under D2 the flop
  is toggled *inside* the branch body, after the same condition has been
  evaluated, so the property is preserved by exactly the same
  construction. ✔
- **The field wrap.** `frame_line_count()` is evaluated at
  `am_timing.c:113` with the *old* `lof`, i.e. the field being left, and
  `lof` is updated after. ✔
- **"The field in progress keeps the length it started with" is what the
  code does.** `lof` is written at exactly one point — the wrap — so
  `frame_line_count()` is constant across a field by construction, and a
  mid-field `lace` change cannot move a boundary. ✔ C-IL1 holds
  mechanically, not by discipline.
- **The invariant `vpos < frame_line_count()` holds after the wrap**, but
  *not* for the reason D2 gives (see C-6): it holds because `vpos` is 0
  and the count is ≥ 312. I checked the two non-trivial paths: in a long
  field `vpos` reaches 312, `312 == 313` is false, `312 < 313` ✔; the
  reverse transition leaves `vpos` 0 against 312 ✔. `lof` can never
  decrease while `vpos` is above the short count, because `lof` only
  changes at `vpos → 0`. ✔
- **LACE = 0 is bit-for-bit R0430.** With `long_line` reset 0 and toggled
  at every line wrap, line *k* carries `k & 1` — identical to the parity
  test at `am_timing.c:33` — and 262 is even, so the flop returns to 0 at
  every NTSC frame wrap and line 0 is short every frame. ✔ Independently
  re-derived; F-IL3's indistinguishability argument is correct.
- **`lof = lace ? !lof : 0`.** C-IL2: from reset (`lof` 0, `lace` set
  mid-field) the first wrap gives `lof` 1 → the next field is long. ✔
  C-IL3: clearing `lace` during a long field leaves that field at 313
  (its count was fixed at its start) and forces `lof` 0 at the wrap. ✔
- **238,875.** Over four fields = 262+263+262+263 = 1050 lines the
  free-running flop makes exactly 525 long and 525 short:
  525 × 228 + 525 × 227 = 525 × 455 = **238,875** ✔, and
  1050 × 227½ = 238,875 ✔. Under the parity model I computed
  2 × 59,605 + 2 × 59,832 = **238,874** ✔ — the draft's "one CCK short
  per two frames" is exactly right.
- **PAL 70,824 and NTSC 59,605** (obligation 1): 312 × 227 = 70,824 ✔;
  131 × 455 = 59,605 ✔.

### D3 — the input path: **MECHANICALLY CORRECT, ARCHITECTURALLY UNARGUED**

- **The ordering claim is right, and I verified it for two writers, not
  one.** `enter_one_cck` (`am_bus.c:38-47`) is `am_timing_tick` then
  `am_chipset_tick`. A CPU write lands after the grant loop's last
  `enter_one_cck` and before the 2-CCK debt is settled
  (`am_bus.c:392`, `407`, `464`, `453`), so the write at machine
  position P is followed by an `enter_one_cck` that, under D3, publishes
  *first* and then ticks — and that tick is the one that leaves P. If P
  is the field's last colour clock, that tick **is** the wrap. ✔ The
  same holds for the other writer the draft never mentions: a **Copper**
  `MOVE` to BPLCON0 executes inside `am_chipset_tick` for P, i.e. still
  before the next `enter_one_cck`'s publication. ✔ Both writers are
  seen by the very next wrap.
- **The bus is the right carrier on the evidence given.** `am_bus_t`
  holds `struct am_timing *timing` and `struct am_chipset *chipset`,
  both non-const (`am_bus.h:359-360`) ✔; ADR-0015 E3 is correctly
  cited for that wiring ✔; ADR-0013 D3(d)'s "Timing owns the clock" is
  correctly identified as what alternative (b) would break ✔.
- **No structural check is tripped.** I read
  `tests/check_bus_discipline.sh` in full: checks (2) and (3) bind
  `am_chipset.c`/`am_cia.c` (no `am_cpu`, no `am_bus_*`, no timed
  accessor); a `const`-taking getter defined in `am_chipset.c` and
  called from `am_bus.c` trips none of the four. ✔
- **What is unargued:** the per-CCK order it changes (B-1), the
  publication frequency and the discarded status (C-3), and the call-site
  count (C-1).

### D4 — VPOSR bit 15 from the flop: **VERIFIED CORRECT**

- `am_chipset_beam_read` takes `const struct am_timing *` and already
  reads `timing->vpos` / `timing->standard` directly
  (`am_chipset.c:3151`, `3176-3181`), so `timing->lof << 15` in place of
  `AM_CHIPSET_VPOSR_LOF` (`am_chipset.c:2921`, used at `3179`) is a
  one-literal substitution with no signature change. ✔
- **The flop already describes the new field when VERTB latches.** The
  wrap happens inside `am_timing_tick`; `am_chipset_tick` then runs at
  (hpos 0, vpos 0) and latches VERTB at `am_chipset.c:7319-7350`. `lof`
  was updated by the tick that got there. ✔ F-IL8's protocol — read LOF
  *after* VERTB — works as written. ✔
- **Obligation 4's numbers check.** 312 = 0b1_0011_1000: V8 = `312 >> 8`
  = 1 ✔; VHPOSR's V7–V0 = `312 & 0xFF` = **56** ✔
  (`am_chipset.c:3151`).
- **Obligation 5's oracle is right, and I verified it from the machine
  code rather than the listing's comments.** In `k_hires`
  (`test_denise_playfield.c:447-461`) index 69–70 is
  `MOVE.W $4(A0),D0` (VPOSR), 71–72 is `6A00 000E` = `BPL.W +14`; the
  displacement is measured from the extension word at byte 144, so the
  target is byte 158 = word index 79 = `MOVE.L #$00020050,$E0(A0)`.
  LOF = 0 → N clear → branch taken → **$20050**; LOF = 1 → fall through
  → **$20000**. ✔ Exactly F-IL1's polarity and F-IL8's reading.
  The shape formula at `test_denise_playfield.c:755`
  (`80u + 160u * j`) is the $20050 arm's, so "160j on long, 80 + 160j on
  short" ✔.
- **Field parity the existing test would observe.** The listing writes
  BPLCON0 $9204 within its first instructions, so `lace` is 1 well before
  frame 0's wrap; frame *N* then carries LOF = *N* mod 2 for *N* ≥ 1.
  Line 724 targets `frame + 2`, the *same* parity as the frame in which
  line 717's VPOSR read lands — so the two existing assertions are
  mutually consistent and will both stay green, or both go red, on the
  same coin-flip (the fill's exact duration, ≈1.8 PAL frames). Either
  way the *claims* at `test_denise_playfield.c:718-722` and `728-729`
  ("PERMANENTLY", "every field", "stays so until the interlace release")
  become false. D6 is right to require the correction. ✔
- **VPOSW/VHPOSW stay unclaimed.** Correct: the mechanism writes no
  counter; ADR-0025 D4's trigger narrows rather than fires. ✔

### The 313th line, checked end to end

- **Display Representation:** `den_line_vpos` and `am_display_line_t.vpos`
  are both `uint16_t` (`am_chipset.h:2367`, `2404`) ✔. The line buffers
  are double-buffered *per line* (`den_cur ^= 1`, `am_chipset.c:6963-6966`),
  not a frame-sized array, so 313 lines overflows nothing ✔. The
  vpos-312 line *is* published: `den_tick` runs at hpos 0 of the wrap,
  which is (hpos 0, vpos 0), and publishes `den_done_vpos` = 312 ✔.
- **Copper:** `cop_condition_met` (`am_chipset.c:3608`) compares
  `vpos & 0x00FF`, so vpos 312 aliases to VP 56 — a WAIT for line 56 is
  satisfied twice in a long field. That is **historically faithful**, and
  it is node004D's own stated behaviour ("the comparison works on the
  least significant bits of the vertical count"), so it is a consequence
  to record, not a defect (O-9). The COP1LC restart at (hpos 0, vpos 0)
  (`am_chipset.c:3837`) fires once per field of either length ✔.
- **Sprites:** CC-21's restart at (hpos 0, vpos 1) (`am_chipset.c:4156`)
  fires once per field of either length ✔; VSTART/VSTOP are 9-bit, so
  312 is representable ✔.
- **`bpl_vertical_open`** (`am_chipset.c:3374-3381`): `vstop` carries V8 =
  /V7, max 511; with the standard PAL window $2C81/$2CC1 the range is
  44–299, so vpos 312 is border ✔ (obligation 8 is right).
- **CIA:** CIA-B TOD is per *line* (`am_chipset.c:7317`), so a long field
  correctly yields 313 ticks; CIA-A TOD and VERTB are per *field* ✔.
  Obligation 6 correctly lists the four per-field events and correctly
  omits CIA-B. `test_machine_cia.c:589` (312 CIA-B ticks per PAL frame)
  stays green under LACE = 0 ✔.
- **`sizeof`:** I measured `sizeof(am_timing_t)` = **24** at HEAD (24 is
  fully packed: 4+4+8+2+2+4). Three trailing `uint8_t` take it to 32,
  so the growth is **+8**, and `src/hal/rpi4/main.c:100`'s
  `1318992u` must move. D6 covers it; "three bytes plus padding" is
  loose but not wrong. The RP2040 tree carries no such assertion — I
  grepped the whole repository, `rpi4/main.c` is the only one ✔.

### Gate 0 record: sweep and sources

- **The sweep reproduces exactly.** I re-ran the record's own pattern
  with Python `re` on `corpus_flat.txt` and got **52 of 745 nodes**, with
  per-node hit counts identical to the record's table, node for node. ✔
- **745 is right.** `node02E9.html` is a 0-byte end-of-corpus probe with
  no `fetch.log` entry; the corpus ends at node02E8. ✔
- **A-iv-quater is right.** `node0069.html` and `node005C.html` carry
  only the six navigation GIFs — I extracted every `<img>` tag — and
  node01AD's figure list names exactly Figures 2-1, 3-5 and 3-6 for
  interlace. Figures 3-5 and 3-6 are inline ASCII in node0069's body, as
  claimed. ✔
- **Every disposition in the 52-row table is defensible.** I spot-checked
  all twelve "USED" rows and every ECS row; `node025E`'s "263" is indeed a
  page number, `node026C` is an index whose four targets are all in the
  table, and `node00A6` is correctly *banked* rather than used
  (Roadmap §12). ✔
- **Quotations:** 33 of 36 verify verbatim against the corpus. The three
  that do not are B-3 and C-8.

---

## Blockers (must be resolved before Gate 2 can PASS)

### B-1 — D3 amends ADR-0015 **Decision 4** while the ADR says ADR-0015 is "not touched"

ADR-0040's header states: "**ADR-0015 (wiring), ADR-0036, ADR-0038: not
touched.**" (`docs/adr/0040-interlace-timing.md:25`), and D3 cites
ADR-0015 only for "E3's wiring" (line 124).

But ADR-0015 **Decision 4** fixes the per-CCK order and says so in those
words (`docs/adr/0015-timed-bus-path.md:211-214`):

> "Per CCK, in this order and no other: **(1) Timing** (`am_timing_tick`:
> cck, hpos, vpos, frame); **(2) every clocked participant** … **(3) the
> CPU's pending access is tested**"

and `include/aminds/am_bus.h:40-46` transcribes it as normative header
prose: "**THE PER-CCK ORDER, and no other (ADR-0015 Decision 4):** (1)
Timing — `am_timing_tick` advances cck/hpos/vpos/frame; …".

D3 inserts a **step (0)** ahead of (1) — and step (0) *reads a
participant* (`am_chipset_interlace_enabled(bus->chipset)`) and *writes
the clock*. That is precisely the ordering ADR-0015 D4 exists to fix,
and it is a participant→clock edge evaluated before the tick. Whether
or not the new order is right (I believe it is — see D3 above), an ADR
that changes a ratified Decision may not also declare that Decision "not
touched": Manifest §6.3 (Architectural Authority — core architecture is
never modified unilaterally; propose, explain impact, wait for approval)
and §11.1 (authority order).

Compounding it: `include/aminds/am_bus.h` is **not** in D6's "Files
Gate 3 may touch" list, so Gate 3 as bounded would leave `am_bus.h:40-46`
stating an order the code no longer follows — a false claim in a header,
in the file whose whole purpose is to state that order.

**Remedy (bounded, text + one list entry):** add ADR-0015 Decision 4 to
the "Amends (in place, dated)" list with the amended order written out
((0) publish LACE, (1) Timing, (2) participants, (3) CPU test); argue in
D3 why a participant *read* ahead of the tick does not weaken D4's
"participants' state is current by construction" boundary convention (it
does not: nothing observes the machine between the read and the tick);
and add `include/aminds/am_bus.h` to D6's file list with the sentence to
be updated named.

### B-2 — ADR-0013's governing clause on *this exact change* is neither cited, satisfied-by-argument, nor amended

`docs/adr/0013-cck-master-clock-and-machine-step.md:358-361`:

> "**Interlace** (313/263-line long fields, the LOF bit) and the **NTSC
> long-line phase (H-1)** are revisited by the Custom Chipset milestone's
> Agnus/beam-counter work, **through an explicit line-count interface on
> `am_timing_t`, never a hidden flag**."

This is a ratified pre-commitment about the shape of R0431's design, made
by the very ADR R0431 amends. ADR-0040's amends list names only
"**ADR-0013 Decision 1** (the parenthesis …)" (line 12-15); the
Future-implications clause is never quoted, and the phrase "never a
hidden flag" appears nowhere in ADR-0040 or the Gate 0 record.

It is not a formality. What D1–D4 actually deliver is: one public setter
(`am_timing_set_interlace`), **no** accessor for `lof` or `long_line`
(D4 has `am_chipset.c` read `timing->lof` through the struct), **no**
long-field constant (Alternative D, rejected for want of a consumer),
and a public observability query, `am_timing_lines_per_frame()`, whose
returned number silently changes meaning without any way for a caller to
ask *which* field it is in. That is a defensible design — but it is
exactly the design ADR-0013 said to argue for, and the draft does not
argue for it.

**Remedy (bounded):** quote the clause; then either (a) argue that
`am_timing_set_interlace()` + `am_timing_lines_per_frame()` *is* the
explicit line-count interface and amend ADR-0013's Future-implications
bullet in place, dated, alongside Decision 1 — noting that direct
`timing->` reads from `am_chipset.c` are established precedent
(`am_chipset.c:3151`, `3176`); or (b) add the one accessor the clause
most naturally asks for (`am_timing_field_is_long`, matching §15.7's
existing pair at `am_timing.h:169-170`) and let `am_chipset.c` use it.
I do not prescribe which; I require that the clause be confronted.

### B-3 — a quotation presented as verbatim is not in the corpus (§6.4, §7.2)

**F-IL6** (`research_gate0.md:222-224`) presents this inside a block
introduced by "Verbatim:":

> "To get the Copper to execute **the two lists alternately**, you set up
> **a Copper interrupt** … just after the first line of the display."

node005C's actual text, which I extracted and string-matched, is:

> "To get the Copper to execute **the correct list**, you set **an
> interrupt to the 680x0** just after the first line of the display."

Two substitutions, one of them technical: the manual describes an
interrupt raised **to the 68000**, not "a Copper interrupt", and the
ellipsis conceals a substitution rather than an omission. Every other
sentence in that F-IL6 block verifies verbatim; this one is the
exception, which is what makes it a fabrication rather than a
transcription slip. This is the class of defect §6.4 exists for and
that three of this project's last five Gate 2 reviews have blocked on.

A second, milder instance in the same class, **F-IL4**
(`research_gate0.md:195`): "To set interlaced mode, you write to bit 2,
LACE, in register BPLCON0:". node0069 reads "To set interlaced **or
non-interlaced** mode, you write to bit 2, LACE, in register BPLCON0 :"
— three words dropped inside a "verbatim" block with no ellipsis.

**Remedy:** restore both sentences exactly; re-check the remaining
"verbatim" blocks by string match, not by eye. (I checked 36 quotations;
these two and C-8 are the only failures.)

### B-4 — the Gate 0 record's model statement is factually wrong, which breaks rule 14's audit

`research_gate0.md:10-12`:

> "**Model in force for this step:** the session model — no project pin
> (`.claude/settings.json` carries a `permissions` block and nothing
> else; `~/.claude/settings.json` **likewise carries no `model`**,
> `fallbackModel` or `effortLevel` key)."

`~/.claude/settings.json` **does** carry `"model": "opus"`. I read it;
so did the R0429 attempt-3 review, which recorded the same key. The
project half of the sentence is right; the user half is false.

This is not pedantry. `CLAUDE.md`'s no-silent-escalation discipline makes
"every design-phase artifact opens by stating the model and effort the
step was *configured* to run on, **read from the settings files, not
assumed**" the mechanism that makes the audit possible, and
`CONCURRENT_RELEASE_PROTOCOL.md` rule 13 says "Gates 0, 1, and 5 stay on
Sonnet even in an escalated release". With a user-level `opus` pin and no
`--model` flag, Gates 0 and 1 ran on **Opus**, not Sonnet — a real rule-13
deviation which rule 14 requires be recorded, and which the record
instead denies the existence of.

**Remedy:** correct the sentence to what the files say; record the
rule-13 deviation for Gates 0 and 1 explicitly (a recorded deviation, per
rule 14 and `CLAUDE.md`'s "Model changes are never a reason to stop", not
a re-run); and carry the same correction into ADR-0040's header, whose
"Model: drafted on the session's model" (line 4-5) is vaguer than rule 14
allows (C-12).

### B-5 — D6's bounds and its sweep-term list are both incomplete; the release document's invariance promise cannot be kept

D6 declares an exhaustive file list ("**Files Gate 3 may touch**"), a
closed set of claim corrections, and "**No other frozen suite changes.**";
`R0431_Interlace_Timing.md:51-52` promises "every pre-R0431 suite green
and unmodified except the claim corrections ADR-0040 D6 lists". I ran the
draft's own sweep terms (`interlac|LOF|LACE|313|263|vpos & 1|long_line`)
plus a second pass for the parity spellings the term list cannot reach
(`odd vpos`, `long line`, `short line`, `long field`, `short field`).
**Seven live sites carry claims that go false or stale and are outside
D6's bounds**, so Gate 3 can neither leave them nor legally fix them:

1. **`tests/machine/test_denise_collisions.c:114`** — `* - INTERLACE, LACE,
   LOF. Its own release.` The exact analogue of the
   `test_denise_playfield.c` exclusion line D6 *does* name; the file is
   not in the list at all.
2. **`tests/machine/test_agnus_skeleton.c:177`, `:191`, `:507`** — D6 names
   only the VPOSW message at `:979`. Line 191 is an **oracle helper**,
   `return (uint16_t)((0u << 15) /* LOF - I-6, constant 0 */`; line 177
   is "with LOF = 0 (I-6)"; line 507 asserts "LOF 0 (I-6)". The
   assertions stay green under LACE = 0, but three live citations of a
   *discharged* interpretation stay behind.
3. **`include/aminds/am_chipset.h:2352-2357`** — "then 908 on PAL, and
   912/908 alternating on NTSC **with the long line at ODD vpos**". This
   is a *second spelling of H-1's phase* in a frozen header, and it
   becomes false under LACE = 1. D6 names three am_chipset.h edits; this
   is a fourth, and no sweep term in D6's list can find it.
4. **`tests/machine/test_timing_master_clock.c:23`** ("R0325 adopts the
   convention 'odd vpos is long', isolated in one …") and **`:120`**
   ("The NTSC branch encodes the same H-1 convention (even vpos short,
   odd vpos long) **the implementation does**"). D6's "no assertion
   changes" is correct — I verified every assertion in that suite runs on
   a bare `am_timing_t` with no bus, hence `lace` 0 forever — but these
   two *comments* describe the implementation and stop being true of it.
5. **`CORRECTNESS_CAMPAIGN_STATE.md:346`** — the register's **full text**
   for H-1, which `CLAUDE.md` names as the file that holds it: "NTSC long
   lines are those with odd `vpos`; line 0 is short". Under D1/D2 the
   first clause is true only under LACE = 0. ADR-0040's Consequences
   re-word H-1 in `CUSTOM_CHIPSET_MILESTONE_STATE.md` only; D6's file
   list says "the state file" (singular). The row's discharge trigger in
   that same line — "Custom Chipset beam-counter work" — has now fired
   twice (R0409, R0431) with no disposition (C-11).
6. **`include/aminds/am_bus.h:40-46`** — see B-1.
7. **`docs/adr/0013-…:358-361`** — see B-2.

I also confirmed two sites the draft would *not* need to change but
should name, because a Gate 3 sweep will hit them and a Gate 4 run will
depend on them: `tests/machine/test_copper.c:839`, the repository's
**only other** BPLCON0 write with bit 2 set (`$1234`, via a Copper MOVE
— harmless: the machine is recomposed for the group and the assertion
runs 16 CCK later, inside one line, so no wrap occurs) — and
`tests/machine/test_ports.c:310`, a false positive on "263" (C-9).

**Remedy:** add the seven sites to D6's bounds with the sentence to be
changed named at each; extend the sweep term list with `odd vpos`,
`long line`, `short line`, `long field`, `short field`, `parity`,
`I-6`; and state that `CORRECTNESS_CAMPAIGN_STATE.md` is a second state
file this release edits. This is the "swept, not enumerated" rule
applied to the *terms* as well as the enumeration — the finding this
project's Gate 2 has now made four times.

---

## Conditions (text and scope fixes; none re-opens a decision)

**C-1 — D3(a)'s call-site count is wrong.** "seventeen call sites across
six suites and the bus" (`0040:136-137`). I enumerated them: **15 call
sites** — `am_bus.c:42` plus 14 in **four** suites
(`test_timing_master_clock.c` ×7 at lines 108, 353, 376, 438, 477, 504,
550; `test_memory_map.c` ×4 at 552, 643, 878, 976; `test_esync_access.c`
×2 at 625, 765; `test_audio_dma.c` ×1 at 1981). `test_machine_timed_bus.c:961`
is a string literal, not a call. The rejection still stands a fortiori;
the numbers must be right (§7.2).

**C-2 — "one colour clock behind the write" is wrong, and contradicts the
sentence next to it.** `0040:128-130`. As verified in D3 above, the value
consumed by any tick is BPLCON0 *as of the instant before that tick* —
there is no one-CCK latency, which is precisely why "a BPLCON0 write on
the last colour clock of a field is seen by that field's wrap" is true.
Say that instead. Also add the Copper writer: D3 argues only the CPU
path, and the Copper's mid-field MOVEs are the other half.

**C-3 — D3's alternatives list is not exhaustive, and the discarded status
is unaddressed.** (i) A fifth alternative exists and is not weighed:
publishing at `hpos == 0` (once per line) rather than once per colour
clock. It satisfies C-IL1 unchanged, costs 1/227 as much, and differs
observably only in the ADR's own unsourced strengthening ("a write on the
field's *last colour clock*"). Weigh it and say why per-CCK wins.
(ii) D3 puts two cross-module calls into `enter_one_cck`, which the
denial loop runs per colour clock — the hottest path in the machine, and
the very path where `am_bus.c:83-85` records choosing a *macro* over a
cross-module call because "a call per iteration is a real cost on the
bare-metal target". Consistency with that recorded precedent needs one
sentence. (iii) `am_timing_set_interlace` returns `am_status_t` and D3
does not say what `enter_one_cck` does with it. Ignoring a status
silently is against this file's own style; checking it is a branch per
CCK. Decide it in the ADR, not in Gate 3.

**C-4 — obligation 9's tick count cannot produce what it asserts.**
`0040:236-238`: "a bare clock ticked 313 × 227 PAL colour clocks with
`lace` set through the setter **wraps once at 312 then at 313**".
313 × 227 = 71,051 CCK. The first wrap is at 312 × 227 = 70,824; the
second needs a further 313 × 227, i.e. **(312 + 313) × 227 = 141,875**
in total. As written the oracle sees one wrap and cannot see two. A
Gate 4 oracle that cannot pass is a promise the release cannot keep.

**C-5 — D6's claim about the H-1 comment block is false.** `0040:175-176`:
"the block's 'SINGLE home of H-1' sentence stays true: the flop lives
there". It does not. After D1–D2 the flop is *declared* in
`am_timing.h`, *reset* in `am_timing_init`/`am_timing_reset`, *toggled*
in `am_timing_tick`, and merely *consulted* by `current_line_length`
(`am_timing.c:31-37`), where the block sits. Either move the block to the
flop's declaration or re-word the sentence; do not assert it survives
unchanged.

**C-6 — D2's invariant argument is not the reason the invariant holds.**
`0040:100-103`. The invariant `vpos < frame_line_count()` holds after the
wrap because `vpos` is 0; "the count consulted is that of the field being
LEFT" explains why the wrap *fires at the right count*, which is a
different (and also true) statement. Separate them.

**C-7 — obligation 10 attributes to node005C a technique node005C does not
describe.** `0040:239-241` calls it "node005C's technique": "a **VERTB
handler** that swaps COP1LC between two lists". node005C's own text (see
B-3) is an interrupt to the 680x0 *just after the first line of the
display*, with COP1LC reset during vertical blanking. A VERTB handler is
a legitimate test design; it is not node005C's, and F-IL6 is cited as
"the obligation's source". Re-word, or design the oracle the way the node
describes it.

**C-8 — the node02CD quotations silently normalise the source.** F-IL8
(`research_gate0.md:246-249`) renders "the LOF ( long frame ) bit" as
"the LOF (long frame) bit" and drops the `;` assembler comment markers
that begin each line of the original. For an `.asm` listing this is
reasonable; it is not disclosed, and the block says "verbatim". One
sentence of disclosure ("comment markers stripped, inline spacing
normalised") closes it.

**C-9 — name the two sweep hits that need no change.**
`tests/machine/test_copper.c:839` (BPLCON0 `$1234` via the Copper — the
only other LACE = 1 write in the repository; harmless for the reason
given in B-5) and `tests/machine/test_ports.c:310` (a "263" false
positive). Naming a verified-harmless hit is what distinguishes a sweep
from an omission.

**C-10 — `include/aminds/am_timing.h:87-89` needs naming in its own right.**
"Interlaced long fields (313 / 263 lines, the Agnus LOF bit) **are
chipset state** and are **out of scope until the Custom Chipset
milestone**." Both halves go false at once — the long fields become
*timing* state, and the milestone arrived. D6 covers `am_timing.h` for
"comments incl. the frame-length note", which most naturally reads as the
per-frame-totals paragraph at `:91-95` (which also needs scoping to the
short field, since a 263-line field is 132/131, not 131/131). Name both.

**C-11 — reconcile H-1's trigger, which has fired twice.**
`CORRECTNESS_CAMPAIGN_STATE.md:346` gives the discharge trigger as
"Custom Chipset beam-counter work, or any primary-source statement";
`CUSTOM_CHIPSET_MILESTONE_STATE.md:384` already narrowed it at R0409 to
"phase: primary-source statement or hardware evidence". R0431 is the
second piece of Custom Chipset beam-counter work to leave the trigger
un-disposed in the full-text row. ADR-0040's Consequences should state
the narrowed trigger in *both* files and say why the milestone work does
not discharge the phase (because 262 is even and the flop is
indistinguishable from parity under LACE = 0 — which F-IL3 already
proves).

**C-12 — ADR-0040's own model line.** "Model: drafted on the session's
model" (`0040:4-5`) is exactly the assumption rule 14 forbids. State the
configured model read from both settings files, as the Gate 0 record
attempts to (and as B-4 corrects).

**C-13 — `src/machine/am_chipset.c:3158-3160`** — "the literal 313 being
unreachable in a 312-line model, one line, stated" — goes false. It sits
inside the VPOSR composition D6 already names, so it is in bounds; name
the sentence so it is not left to the sweep.

---

## Observations (no action required)

**O-1 — the Gate 0 sweep is exact.** 52 of 745 nodes, hit counts
identical to the record's table node for node, re-run independently with
Python `re` as A-iv-bis requires. `node02E9.html` is a 0-byte
end-of-corpus probe. A-iv-quater verified from the raw HTML.

**O-2 — F-IL3's derivation is correct, and stronger than the draft
claims.** I re-derived all four entries of node004D's pattern from a
free-running flop and confirmed the parity model can produce only two of
them. Separately: obligation 3's "starting from the first short field
after enabling" is not an accident of the trace — it is provable. All
pre-enable NTSC fields are 262 lines, so any field *k* begins at total
line 262*k* (even); the long field that follows enabling begins even;
the first short field after it begins at 262*k* + 525, **always odd**,
which is exactly the condition for a 262-line field to end on a short
line. The oracle is well-founded for any enabling point. The draft could
say so.

**O-3 — F-IL2's arithmetic is right and the corroboration is real.**
node0085's two printed formulas ("=525-(21*2)", "=625-(29*2)") annotate
the *interlaced* columns; 483 = 525 − 42 ✔ and 567 = 625 − 58 ✔. The
*normal*-column arithmetic (241 + 21 = 262, 283 + 29 = 312) is the
record's own and is correct, and it does independently corroborate I-6's
base: the non-interlaced frame is the smaller member of {262, 263} /
{312, 313}. node005C's "524" is genuinely an outlier (2 × 262 rather than
262 + 263) and is correctly recorded rather than harmonised; note that
the same sentence's PAL "625" is exact, which strengthens the
"narrative approximation" reading. F-IL9(e)'s handling of node015F's
"313" is the right disposition and is properly flagged as the one hit
readable against I-6.

**O-4 — F-IL8 is verified from the code, not the comments** — see D4
above. This is the discipline R0427's own Gate 2 attempt 2 imposed
(B1: "the hires oracle from the listing's code"), and the record keeps it.

**O-5 — no HAL or bare-metal step.** Host-side release; the only HAL
touch is the `_Static_assert` figure. Correct that no Bare-Metal Target
Validation is scheduled.

**O-6 — the `effortLevel` claim in `CLAUDE.md` remains untrue of the
files as they stand.** Neither settings file carries the key. This is now
the ninth consecutive Gate 2 review to record it. It is Francesco's to
fix or to strike from `CLAUDE.md`; it is not R0431's.

**O-7 — no structural check is tripped** by D3 — verified against all
four checks in `tests/check_bus_discipline.sh`.

**O-8 — ADR-0036 D7's "the release's ONE ARROW that runs BUS → CHIPSET
outside `am_chipset_tick`" (`am_bus.c:367-368`) survives** — it is scoped
to R0426's own arrow, and D3's is a third such edge (after
`am_chipset_bitplane_claims` at `am_bus.c:106` and
`am_chipset_note_cpu_denied` at `:388`). "ADR-0036 not touched" is
correct as written.

**O-9 — the 313th line's Copper aliasing is a consequence worth
recording, not a defect.** A WAIT for VP 56 fires twice in a long PAL
field (vpos 56 and vpos 312 & 0xFF). node004D's own "the comparison works
on the least significant bits" makes it faithful, and
`am_chipset.c:3595-3596` already documents the same phenomenon for
44/300. One sentence in the Consequences would close it.

**O-10 — scope.** The release stays inside Roadmap §12 (A500 OCS, PAL
reference, RPi4). ECS is correctly excluded everywhere it appears
(node00A6 banked, node0035/009E/00A0/00A2/00A3/00AD dispositioned out),
and the half-line VSYNC offset (F-IL4) is correctly deferred to Platform
Output rather than modelled. No Roadmap conflict.

**O-11 — no new ADR beyond ADR-0040 is required, and that conclusion is
justified rather than assumed** (§7.5): the change adds no second
architectural decision. The clock's new input, the field length rule, the
input path and the VPOSR source are one coherent decision set about one
component, and every boundary they touch (§14.2 Layer Responsibility —
timing owns the clock, the chipset owns BPLCON0, the bus owns wiring;
§14.3 No Leakage — the chipset does not reach the clock, the clock does
not reach the chipset; §15.6 State Ownership — `lof` and `long_line` are
the clock's, `lace` is a published mirror; §16.2/§16.3 — one bit, one
named carrier, no hidden coupling) is either preserved or amended in
place through ADR-0040 itself. The one boundary that *is* moved without
being named is ADR-0015 D4's per-CCK order, and that is B-1, an amendment
to record, not a second ADR to write.

---

## Nothing here sends the release back to Gate 0 or Gate 1

I considered both and reject both. **Gate 0 (scope):** the research is
complete, the sweep is exact, the corpus supports every design input, and
the one silence-driven convention set (C-IL1–C-IL5) is honestly named
with triggers. Nothing found here changes what the release should
contain. **Gate 1 (specification):** D1–D4 are mechanically correct as
verified above; B-2 may add one accessor, which is an ADR revision inside
Gate 1/2 iteration, not a re-specification. The scope, the exclusions and
the machine-configuration baseline in
`R0431_Interlace_Timing.md` are all right as written — except the
invariance promise at `:51-52`, which B-5 corrects.

## Verdict

**FAIL — with bounded remediation.** The mechanism is right; the
governance is not. Two ratified ADRs are amended without being named
(B-1, B-2), one "verbatim" quotation is not in the corpus (B-3), the
record misstates the model actually in force and thereby suppresses a
rule-13 deviation (B-4), and D6's bounds cannot deliver the invariance
the release document promises (B-5). Each is repairable by naming what is
already true: no decision must be re-taken, no research re-run, and no
oracle re-derived. Remediation is **B-1 … B-5 and C-1 … C-13**, all
against lines named above.

**Re-attempt criterion:** a second blind Gate 2 attempt **is**
warranted once B-1 and B-2 are answered, because both may change the
ADR's decision text (B-2 possibly its interface), and a reviewer who has
not seen the answer is the only one who can judge whether the amended
ADR-0013 and ADR-0015 wording is honest. B-3, B-4, B-5 and C-1–C-13 are
verifiable by inspection and need no second blind pass of their own.

**This is a recommendation for Francesco, not a gate-pass.** Approval of
ADR-0040 and of R0431's passage past Gate 2 rests with him alone
(Manifest §6.3 and *Human and AI Collaboration*; Roadmap §3). My
recommendation is that ADR-0040 is **not yet ratifiable**, and that
B-1 and B-2 in particular be put in front of him as what they are — two
places where this release quietly changes decisions he ratified under a
different milestone, and which the Manifest reserves to him.
