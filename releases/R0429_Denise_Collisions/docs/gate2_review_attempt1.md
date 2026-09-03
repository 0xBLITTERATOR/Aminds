# Gate 2 — Architecture Review (attempt 1) — R0429 / ADR-0039

**Reviewer:** Opus 5 (`gate-architecture-review`), blind and independent.
No sight of the drafting session. Every in-repo fact, every AHRM
quotation, every derived number and every sweep below was re-derived
here — from the mirrored corpus, from the code as it stands at HEAD, and
from my own greps.

**Model in force:** Opus (`claude-opus-5`), this subagent's ordinary
frontmatter default. The Machine Timing design-phase override does NOT
apply: this is the **Custom Chipset** milestone, and that phase closed
2026-08-24 (`CLAUDE.md`'s own override section says so). **No fallback
was observed, and none could have occurred silently:** neither settings
file carries a `fallbackModel` key at all.

**Effort, stated rather than assumed (§7.2).** I read both settings
files actually in force.
`/home/francesco/projects/Aminds/.claude/settings.json` carries a
`permissions` block and nothing else — no model pin, no effort key,
exactly as the Gate 0 record states. `~/.claude/settings.json` carries
`"model": "opus"`, `"agentPushNotifEnabled": true` and a `permissions`
block. **Neither file carries an `effortLevel` key**, so `CLAUDE.md`'s
statement that the user file "already forces `effortLevel: max`
globally" remains untrue of the files as they stand — the sixth
consecutive review to record it (Observations, O6).

**Date:** 2026-09-03. **Artifacts reviewed at HEAD `b9e00d1`:**
`docs/adr/0039-denise-collisions.md` (ADR-0039, Proposed);
`releases/R0429_Denise_Collisions/docs/research_gate0.md`;
`releases/R0429_Denise_Collisions/R0429_Denise_Collisions.md`.
**Context read:** ADR-0037 and ADR-0038 (both RATIFIED), ADR-0028 D6
with its R0428 annotation, ADR-0031, ADR-0026, `CUSTOM_CHIPSET_MILESTONE_STATE.md`,
R0427's and R0428's Gate 2 reviews, `docs/guides/GATE0_RESEARCH_PROTOCOL.md`,
`docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`, Manifest §4.1/§6.3–§6.5/
§7.2–§7.5/§11.1/§14–§16/§19.3/§21.3, Exec Architecture v1.4 §18.3,
`ANNEX_Reactivity_Mechanisms.md` §A.1. **Code read:**
`src/machine/am_chipset.c` (the decode table, `am_chipset_custom_read_effect`,
`cop_move_allowed`, `den_colour`, `den_sprites`, `den_tick`,
`bpl_vertical_open`), `src/machine/am_memory.c` (`custom_reg_for_cycle`,
`custom_read_word`, the region table), `include/aminds/am_chipset.h`,
`tests/machine/test_denise_playfield.c`, `tests/machine/test_denise_sprites.c`,
`tests/machine/test_sprite_dma.c`, `tests/machine/test_ports.c`,
`tests/machine/test_timing_master_clock.c`, `tests/check_denise_structure.sh`,
`src/hal/rpi4/main.c`, `src/hal/rpi4/mmu.h`.

---

## Verdict in one line

**FAIL with bounded remediation — two blockers, ten conditions.**
This is a **recommendation for Francesco's approval, not a gate-pass**;
final authority over architecture and release approval rests with him
(Manifest, *Human and AI Collaboration*; Roadmap §3).

**The mechanism is right, and it is the smallest correct one.** I
re-derived the playfield presence rule, the pair rule and all fifteen
bits from the corpus independently, and D3 comes out exactly where I
did — including the two places where a plausible reading is wrong (an
OR over enabled planes instead of an AND, which would make
"collisions will be continuous" impossible; and reading the *colour*
code instead of the planar one, which node015C forbids in so many
words). The Gate 0 record is the strongest of the three Denise
releases: I reproduced its corpus sweep exactly — **45 of 745 nodes,
every node and every hit count identical to the record's table** — and
its A-iv-quater figure claim survives an independent link extraction.

Both blockers are the **two species this phase keeps producing**, and
both are in D5 rather than in the mechanism: *a claim family
enumerated from knowledge instead of swept* (B1) and *a stated
consequence whose number the ADR never makes the machine produce*
(B2). B1 is the more serious of the two, because two frozen suites
carry live assertions about CLXCON/CLXDAT that this release
invalidates — one of which will go **red**, and one of which will stay
**green while asserting something false**. Nothing here sends the
release back to Gate 0: the research record needs one factual
correction (C8) and two convention rows it did not name (C3, C4), but
its sweep, its dispositions and its findings are sound.

---

## What is genuinely new (this Gate's own charge)

Gate 0's escalation finding stands and I do not re-litigate it. Stated
precisely, three things are new, and only three:

1. **The machine's first software-readable state derived from pixels.**
   Everything the model has published from Denise so far (ADR-0037 D5,
   ADR-0038 D5) crosses the §21.3 boundary *outward* to a consumer.
   `clxdat` is the first pixel-derived datum that flows back *inward*,
   into the CPU's address space. This is exactly the constraint Exec
   Architecture v1.4 §18.3 named when it deferred the publication
   boundary to Denise's Gate 2 ("pixel generation has machine-visible
   side effects … Sprite/playfield collision state … is readable by
   software"), and it is what makes ADR-0037 D5's option (b) real
   rather than prospective. Annex A.1 condition 1 is discharged here.
2. **The Denise window's first read-and-clear register**, i.e. the
   second member of the READ_EFFECT class R0416 created for DSKBYTR.
   The class is not new; a *second* member is, and it converts a
   single-register guard into a routing decision.
3. **A new consumer relationship inside `den_tick`**: a per-period
   evaluation that reads the playfield path's output and the sprite
   phase's output *together*, in the same period, and writes chipset
   state that is neither a display buffer nor a colour.

What is *not* new, and correctly presented as not new: the register
decode idiom, the const/non-const read split, the Copper's write gate,
the per-period placement discipline, and the Display Representation
(no fourth buffer is added — D1 is right to refuse one).

**Does this need a new ADR (§7.5)? Yes**, and I would say so even if
the release had proposed to amend ADR-0037 instead. New chipset state
that software can read, a second member of an access class that exists
precisely because it perturbs the const contract, and the discharge of
a named cross-document condition (Annex A.1 §1) are each independently
sufficient under §7.5; together they are unarguable. The
"no new ADR" alternative would have had to bury a CPU-visible
behaviour inside two ratified ADRs' amendment blocks, which is the
opposite of §7.5's "understandable independently from the original
author".

---

## Endorsed — verified independently here; preserve through remediation

**E1 — The Gate 0 sweep reproduces exactly.** I ran the record's own
regex (`CLXCON|CLXDAT|collision|collide|ENSP|ENBP|MVBP|overlap`,
case-insensitive, tags stripped, entities decoded) over all 745 node
files: **45 nodes hit, and the per-node hit counts match the record's
parenthetical numbers one for one** (0025:35, 015D:43, 015C:13,
015A:10, 00C5:6, 0026:5, 015B:5, and so on). Every disposition I
checked is correct, including the four that matter most: node0126's
blitter zero flag is a *software* technique and is properly excluded;
node0048's "collision with audio, disk" is slot contention;
node00C4/node0291/node0299 are "overlap" false positives; node01AC is
the equates file.

**E2 — A-iv-quater is satisfied, and I checked it the hard way.** I
extracted the outbound `nodeXXXX.html` links of all ten USED nodes and
resolved each target: **none is a figure node** (no `Hard_Pics`
reference anywhere in the closure). node0060's 66 outbound links are
all register-summary nodes. The record's conclusion — no figure of the
corpus concerns collision — is correct. (Its *sentence* about chapter
7's figures is not; see C8.)

**E3 — Every quotation in the record is verbatim.** I diffed each one
against the node text: node0025's NOTE ("Disabled bitplanes cannot
prevent collisions. Therefore if all bitplanes are disabled, collisions
will be continuous, regardless of the match values"), node015D's
three-sentence gloss and its own NOTE, node0026's "This address reads
(and clears) the collision detection register" and the Playfield-1/2
NOTE, node015C's read-only/auto-clear sentence and the
single-vs-dual-playfield paragraph, node015B's four sentences,
node0157's grouping sentence, node01CF's glossary entry, node0060's
`*00E R D` / `098 W D` rows and the `*` legend. All exact. This is the
first Denise-phase record where I found no quotation defect at all.

**E4 — D3 step 2's polarity reading is right, and its AND is
load-bearing.** "ENBPi = match required for collision" plus "Bits 5-0
… specify the polarity (true-false condition) of bits that will cause a
collision" gives, per enabled plane, the predicate `bit == MVBPi`; the
conjunction over enabled planes is forced by node0025's NOTE, because
an empty *disjunction* would make all-disabled mean "never", the exact
opposite of "continuous". The vacuous-truth rendering is therefore not
a modelling convenience: it is the only reading that satisfies both
statements at once, and the record's Family-B row correctly identifies
node0025 and node015D as one rule in two phrasings rather than a
conflict.

**E5 — "Playfield 1 is all odd-numbered enabled bitplanes" means what
D3 says it means.** node0026's NOTE and node015C's Table 7-3 are the
same table in two vocabularies ("Playfield 1 to sprite 0 (or 1)" =
"Odd bitplanes to sprite 0 (or 1)"), and node015C's closing paragraph
forbids the dual-playfield reading outright. Planes 1/3/5 → PF1,
2/4/6 → PF2, in every display mode. I checked the model can express
this without re-deriving anything: `den_colour` returns `*out_code =
b & 0x3F` with bit 0 = plane 1 in *every* branch (`src/machine/am_chipset.c:6220-6226`),
so D3's "code bit i−1" indexing is exactly right, and `pf1`/`pf2` (the
dual-playfield three-bit codes) are correctly NOT used — they are 0 in
single-playfield mode and would silently give the wrong answer.

**E6 — The pair rule and all fifteen bits map correctly.** ENSP7/5/3/1
at bits 15/14/13/12 correspond to pairs 3/2/1/0, so D3's
`ENSP(2k+1)` = CLXCON bit 12+k is right; "the even-numbered sprites
always are included" is the unconditional term. I checked the fifteen
bits one by one against Table 7-3: bit 0 = pf1∧pf2, bits 1-4 =
pf1∧sp_k (k=0..3), bits 5-8 = pf2∧sp_k, 9 = sp0∧sp1, 10 = sp0∧sp2,
11 = sp0∧sp3, 12 = sp1∧sp2, 13 = sp1∧sp3, 14 = sp2∧sp3, 15 unused.
D3 step 4 is correct in every position.

**E7 — The input the evaluation needs is available, unpolluted, at the
point D3 places it.** `den_sprites` writes `*out_present` *before* any
early return and before the priority resolver
(`src/machine/am_chipset.c:6512-6527`), so presence is pre-priority and
window-independent, exactly as ADR-0038 D5/C-DS4 promised. A sprite
hidden behind a playfield therefore still collides, which is what
"attempt to overlap" requires. `code` is 0 outside the window
(`:6879`). Placing `den_collide` immediately after `den_sprites` and
before the emit is the only placement that has both values in hand.

**E8 — The Copper genuinely cannot reach $00E, and $098 is genuinely
reachable.** `cop_move_allowed` (`src/machine/am_chipset.c:3601-3610`)
returns 0 for every offset below $040 unconditionally, and 1 for every
offset ≥ $080. So the two claims hold in the model as it stands, with
no new gate — though for a reason D2/obligation 6 misstate (C5).

**E9 — The READ_EFFECT route is the right one and the const contract
survives.** `custom_reg_for_cycle` rejects writes to a READ_EFFECT
offset (`src/machine/am_memory.c:386-388`) and `custom_read_word`
routes reads to the non-const `am_chipset_custom_read_effect`
(`:439-465`) with `memory->chipset` already non-const. Widening the
existing `if (reg != AM_CHIPSET_CUSTOM_DSKBYTR)` guard
(`src/machine/am_chipset.c:2642`) into a two-case switch is the
smallest correct change (§6.5) and adds no new path through memory at
all. D2's rejection of "a plain READ class with the clear done in the
tick" is correctly argued.

**E10 — The model-policy record is compliant.** Gate 0 decided the
escalation once (Opus for Gates 2 and 3), the release document and the
ADR both carry it, and the state file records it — rules 13/14 of the
Gate Model Policy satisfied, with no silent escalation anywhere. I
endorse Opus for Gate 3 on this release's own evidence: the mechanism
is small, but B1 below shows the surrounding claim surface is not.

---

## Blockers

### B1 — D5's "swept" claim-site list was enumerated, not swept; it misses two LIVE ASSERTIONS in frozen suites, and Gate 4 obligation 9 asserts those very files are untouched

D5 calls its bounds "exhaustive" and its claim-site paragraph says the
sites were "swept across `src/`, `include/`, `tests/`, `tools/`". I ran
that sweep (`LC_ALL=C /bin/grep -rn -a -i "clxcon\|clxdat"` plus
`"collision"`, `"R0429"`, `"READ_EFFECT"` over the same four trees).
The result does not match the list.

**(a) Two frozen suites assert, at run time, facts R0429 falsifies —
and D5 says one of them is not edited while obligation 9 says both are
untouched.**

- `tests/machine/test_denise_playfield.c:2206-2222` calls
  `am_chipset_custom_decode(0x0098u, …)` and `(0x000Eu, …)` and
  requires `cls == AM_CHIPSET_CUSTOM_CLASS_NONE` for both. R0429 adds
  those two rows. **This assertion goes red on the first build.** Two
  lines below, `:2226-2227` requires `bus_read16(REG_CLXDAT) == 0x0000`
  and drives `bus_write16(REG_CLXCON, 0xFFFFu)` as a placeholder
  write — the first now reads (and clears) real state, the second now
  programs every ENBP and every MVBP to 1.
- `tests/machine/test_denise_sprites.c:2407-2413` asserts
  `bus_read16(REG_CLXCON) == bus_read16(REG_CLXDAT)` under the message
  "CLXCON $098 and CLXDAT $00E are still the custom window's
  PLACEHOLDER in both directions". I traced this one through the model:
  `compose()` in that suite is `memset` + `am_machine_init` with no
  reset, so no tick has run, `clxdat` is 0, and a read of $098 (a WRITE
  row, wrong direction) falls to the DEVICE placeholder $0000. **The
  assertion will stay green while asserting something false** — which
  is worse than a red one, because nothing forces a reader to notice.
  D5's "test_denise_sprites.c is NOT edited" is therefore wrong on its
  own terms, and obligation 9's "test_denise_playfield.c and
  test_denise_sprites.c untouched" cannot be satisfied by any
  implementation of D2.

**(b) Comment sites the list misses, all inside the declared trees:**

- `src/machine/am_chipset.c:2402-2404` (R0418's block): "the corpus's
  only 'read and clear' is CLXDAT $00E, which is not ours" — reads
  false after R0429 unless dispositioned as dated;
- `src/machine/am_chipset.c:6203-6206` (`den_colour`'s header): "so
  R0429 needs the planar form";
- `src/machine/am_chipset.c:6517-6519` (`den_sprites` STEP 2): "and
  that choice is R0429's to make" — the choice is made by D3 step 3;
- `include/aminds/am_chipset.h:627-645` (the class enum's own comment:
  the READ_EFFECT class described entirely in terms of DSKBYTR);
- `include/aminds/am_chipset.h:2264-2270` ("R0429's collision logic
  runs INSIDE the machine and reads `den_spr` directly" — future tense
  *and* inaccurate about which datum is read; see C6);
- `src/machine/am_memory.c:375-389` and `:439-465` — **the entire file
  is absent from D5's Gate 3 bounds**, although it is in `src/` and
  carries the READ_EFFECT dispatch's own commentary. As written, Gate 3
  would have to take a rule-14 deviation to touch it, or leave the
  dispatch documented as a one-register route.

**(c) One listed site does not exist as described.** D5 disposes of
"the `den_sprites` header's presence sentences ('what R0429 reads')".
`den_sprites`'s header (`:6361-6387`) contains no R0429 sentence; the
two real sites are `den_colour`'s header and `den_sprites`'s STEP 2
body comment, neither of which D5 names. A list that disposes of a
site that is not there and misses two that are was not produced by
running the sweep.

This is the third consecutive Denise release in which the claim-family
bound is enumerated rather than swept (R0427 D-1, R0428 B1 and its
Gate 3 D-1), and the state file already carries the lesson as a
standing row ("Release-number sweeps miss function-header comments …
sweep for the function's name too"). D5 even cites that lesson while
not executing it.

**Remediation (bounded):** run the sweep, in the ADR, with the command
recorded; disposition **every** hit — including the `docs/adr/` hits
(C7) — as *claimed*, *corrected*, or *dated history, left as is* (the
ADR-0038 precedent for the release chronicle at `am_chipset.h:82` and
`:100-103` is explicit and should be cited); add
`src/machine/am_memory.c`, `tests/machine/test_denise_playfield.c` and
`tests/machine/test_denise_sprites.c` to the Gate 3 bounds with the
exact edits named and their scope limited to the falsified claims; and
rewrite obligation 9 accordingly (see B2 for what it should assert
instead).

### B2 — The "unprogrammed machine accumulates bit 0" consequence is stated but never turned into a number the machine must produce, and its two real blast-radius sites are unnamed

The Consequences say an unprogrammed machine accumulates CLXDAT bit 0
"wherever the window is open", and obligation 9 asks for a machine
"byte-identical except for `clxdat` accumulating". Neither is a
runnable oracle, and the ADR never establishes the fact that makes the
consequence bite. I established it:

- At reset `diwstrt = diwstop = 0`. `bpl_vertical_open`
  (`src/machine/am_chipset.c:3310-3317`) computes
  `vstop = 0 | ((~(diwstop>>15) & 1) << 8) = 256`, so the vertical
  window is open for vpos 0-255; `den_tick` computes `hstart = 0`,
  `hstop = 0 + 256`, so the horizontal window is open for lores
  positions 0-255. **An unprogrammed machine's display window is
  open**, not closed.
- `am_machine_reset` performs twenty colour clocks and `den_tick` runs
  from hpos 1 (ADR-0037 D1/D3), all at vpos 0 with p ≤ 41. With
  `clxcon = 0` both playfields are vacuously present, so bit 0 sets
  during reset itself.
- Therefore **`clxdat` is exactly `$0001` on every machine in the
  suite from the moment `am_machine_reset` returns**, before any test
  writes a register. That is the number the ADR should state, in the
  shape R0427 stated "den_units is 80 when reset returns".

Two consequences the ADR does not name:

1. **Field placement is load-bearing.**
   `tests/machine/test_timing_master_clock.c:885` asserts
   `memcmp(&chipset_before, &m.chipset, offsetof(am_chipset_t, den_hist)) == 0`
   after 100 NOP steps — the R0427-era split of a whole-struct
   determinism assertion. `den_hist` is the first Denise field
   (`include/aminds/am_chipset.h:2218`). If `clxcon`/`clxdat` are
   declared anywhere *before* it, that frozen assertion goes red for a
   reason no reader will connect to collisions. D1 says only "Growth 4
   bytes".
2. **Obligation 9's "byte-identical" has no referent.** A pre-R0429 and
   a post-R0429 `am_chipset_t` differ in size and layout, so they
   cannot be compared byte-wise at all; and `test_ports.c:692`'s
   whole-chipset `memcmp` between two identically driven machines
   (which I checked) keeps passing precisely because both accumulate
   the same bit.

**Remediation (bounded):** state in D1 that the two scalars are
declared inside the Denise block, after `den_hist`, and name
`test_timing_master_clock.c:885` as the reason; state the reset-window
fact and the value `$0001` in the Consequences as a standing fact of
the model (the "the tick is no longer a no-op" precedent, which the
state file already carries as a row); and restate obligation 9 as four
checkable claims — (i) the prefix `memcmp` at
`test_timing_master_clock.c:885` still holds and `den_units` is still
880; (ii) `clxdat == 0x0001` after `am_machine_reset` on an
unprogrammed machine, and still `$0001` after 100 NOP steps;
(iii) two machines driven by the same script remain byte-identical
after a PAL frame (`test_ports.c`'s idiom); (iv) the only pre-R0429
suites edited are the ones B1 names, and only in the assertions B1
names. Also state D1's growth honestly: 4 bytes of payload, the struct
figure being the compiler's at both sites (`src/hal/rpi4/main.c:91`,
`src/hal/rpi4/mmu.h:22`).

---

## Conditions (apply before ratification)

### C1 — ADR-0031's READ_EFFECT class is **Decision 6**, not D9

ADR-0039 cites "ADR-0031 D9's READ_EFFECT class" in the *Amends*
header and again in D2. ADR-0031's Decision 6 is the registers decision
that creates the class ("DSKBYTR: the STROBE-SHAPED read-effect
route … the first register with both a readable value and a read side
effect"); its Decision 9 is "Deferred, named" (the INDEX interrupt, the
drive layer, GCR). The model's own comments agree with me:
`src/machine/am_chipset.c:2625` ("R0416 (ADR-0031 Decision 6) — THE
READ WITH A SIDE EFFECT") and `src/machine/am_memory.c:377`, `:441`.
Fix both citations, and make sure the ADR-0031 annotation D5 promises
lands on Decision 6.

### C2 — C-CX1's stated basis over-reads node015B; the convention is right, the argument for it is not

D3 step 1 and the Alternatives section both rest C-CX1 on node015B
"speaking of pixel positions 'on the screen'". The node's actual
sentences are: *"For each of the pixel positions on the screen, the
color of the highest priority object is displayed. Collisions are
detected when two or more objects attempt to overlap in the same pixel
position."* The qualifier "on the screen" belongs to the **display**
sentence; the collision sentence carries no window qualifier at all.
The corpus is silent, which is what the record's F-CX6(a) says and what
makes C-CX1 a convention rather than a finding — so the ADR should not
present it as a reading of a source. Restate the argument on what
actually supports it: the playfield operands are structurally absent in
the border (R0427's `code = 0`), no object is displayed there at all
(R0428's F-DS7, node006F: "You cannot display objects outside of the
defined display window"), and the narrower rule is chosen with a
hardware trigger. Note explicitly that F-DS7 speaks of *display*, not
of *detection* — otherwise this condition just moves the over-reading
one node along. C-CX1 itself is a sound answer to the question
ADR-0038's C-DS4 left open, and I endorse the answer.

### C3 — Attachment vs ENSP is decided by Gate 4 obligation 3 but no source states it, and it is not a convention row

Obligation 3 requires that "an attached pair's odd channel counts by
its OWN bits (C-DS4)" — i.e. with ATT set and only the odd channel's
pixels non-zero, the pair is absent for collision unless ENSPx is set,
even though the object is displayed. Nothing in the corpus says what
attachment does to collision detection: node0025/node015D speak of
sprite *pairs* and ENSPx, node00C6 speaks of attachment as a colour
mechanism, and the two are never related. This is the same class of
silence as C-CX1 and deserves the same treatment: name it (C-CX6),
give it the owner and the hardware trigger, and let obligation 3 test
the convention rather than assert a fact. (I agree with the choice: it
is the only rule that does not invent a second meaning for ENSPx.)

### C4 — "A plane above BPU never matches its MVBP = 1" is a consequence of R0427's model, not of the corpus

D3 step 2's parenthesis and Gate 4 obligation 2's last clause both
assert this. It follows from `den_colour`'s BPU masking
(`src/machine/am_chipset.c:6852-6854`, `:6220`) — but the corpus says
only that collision "depends only on the actual bits present in the
odd-numbered or even-numbered bitplanes" (node015C), and never says
whether a plane outside BPU has "bits present". Record it as a
convention with an owner and a hardware trigger (or attach it
explicitly to R0427's C-DN3 family and say so), rather than as a
derived certainty an oracle then enforces. §6.4 and §7.2 both point the
same way here.

### C5 — Obligation 6 and D2 state the wrong mechanism for the Copper's inability to reach $00E

D2 says "the Copper cannot target it (a READ-class row; node0060's
'*')" and obligation 6 says the MOVE "is refused as every READ-class
offset is". The Copper path never consults the class:
`cop_move_allowed` refuses **every offset below $040** regardless of
class, and the CDANG gate covers $040-$07E. That the two facts coincide
today is an accident of the OCS map (all read rows happen to live below
$040), so a test whose message names the class would keep passing if
the class rule ever changed. Restate both as the offset gate — the same
correction R0418's own comment block already made for the port
registers (`src/machine/am_chipset.c:2404-2407`) — and keep node0060's
`*` as the *source* fact it is.

### C6 — D1 and the Amends header name the buffers where D3 correctly names the period's values

D1 says the inputs are "R0427's `den_code` and R0428's `den_spr` as
computed for the period", and the Amends header says "`den_spr`'s
consumer arrives". What D3 actually reads are the locals `code` and
`present` inside `den_tick`, before either is stored; the two line
buffers keep exactly the §21.3 publication role they had, and R0429
adds no in-machine consumer for them. Say that plainly, because two
ratified documents will otherwise be annotated with a claim that is not
true of the code: ADR-0037's A.1 disposition obliges R0429 "to compute
CLXDAT from `den_code` and the sprite bits", and
`include/aminds/am_chipset.h:2266` says the collision logic "reads
`den_spr` directly". Both are satisfied in substance (same values, same
period, same domain) and both should be annotated with the divergence
named rather than glossed.

### C7 — The ADR-annotation list is under-specified, and the sweep stops at the code trees

D5 promises annotations to ADR-0028, ADR-0037, ADR-0038 and ADR-0031
but names only one target inside ADR-0037 (Annex A.1 condition 1). At
least two further statements in that ADR become false: D2's register
table row "| $098 CLXCON, $00E CLXDAT | collision | UNCHANGED — R0429
(D9) |" (`docs/adr/0037-denise-playfield.md:155`) and D9's own deferral
row (`:761`). ADR-0026's line 343 and ADR-0038's D5/D7/Consequences
lines are in the same family. Name every decision to be annotated in
every ADR, and extend the sweep's declared scope to `docs/adr/` — the
blast-radius discipline is repository-wide, not `src/`-wide.

### C8 — The record's chapter-7 figure sentence is wrong, though its conclusion is right

The record says node01AD's list "has none in chapter 7 beyond 7-1…7-4,
all read: 7-1/7-3 ASCII, 7-2 opened at R0427, 7-4 the interrupt-priority
table". I checked all four: Figures 7-1 (node0156), 7-2 (node0158),
7-3 (node0159) and 7-4 (node0165/node016F) are **all inline ASCII in
their own nodes**; none is an image node, and none needed "opening" in
the R0427 sense. Since this sentence is the record's A-iv-quater
evidence, it should say what is true — I verified the substantive claim
independently (E2) and it holds.

### C9 — State the growth honestly and pin both figure sites

D1 says "Growth 4 bytes"; D5 says the assertion "moves by the
compiler's figure". Both are fine, but they should agree in one place:
4 bytes of payload, the struct total being whatever the compiler
produces, updated at `src/hal/rpi4/main.c:91` **and** in the prose
figure at `src/hal/rpi4/mmu.h:22` (currently 1,318,984 — the only two
sites in the repository, which I swept).

### C10 — Name the register rows this release closes and opens

The live register (`CUSTOM_CHIPSET_MILESTONE_STATE.md`) carries two
rows whose trigger is owned by R0429 — **C-DS4** ("trigger: R0429's
Gate 0 decides the window question for collision; owner: the R0429
release") and **F-SP11 after R0428** ("trigger: R0429") — and the ADR
should state, in D4 or D5, that both are closed by C-CX1 and by D2
respectively, and that C-CX1–C-CX4 (plus C3's and C4's new rows) enter
with owners and concrete reopening triggers. "Rowed in the register"
appears once, in the Consequences, without saying which rows.

---

## Observations (no action required)

**O1 — The evaluation is correctly pre-priority, and that deserves one
sentence in D3.** A sprite hidden behind a playfield still collides,
because `present` is written before the resolver. The corpus supports
this ("attempt to overlap", not "is displayed"), the model supports it,
and D3 gets it right by construction — but a reader will ask, and §7.2
prefers the answer written down.

**O2 — §15.7 exposure, inherited not created.** Any read of $DFF00E
through `am_memory` clears the register, including a read performed by
a future debugger or trace instrument. That is DSKBYTR's existing
exposure, not a new one (I checked: nothing in `tools/` or
`am_machine.c` currently reads custom registers), and the const
`am_chipset_custom_read` path remains the ownership-respecting way to
inspect. Worth remembering when the trace instrument grows a chipset
view.

**O3 — Cost.** A dozen bit operations per hires period × ~908 periods
per line is the same order as the six shift-and-tap steps R0427 already
spends, and §7.3 ranks fidelity above performance. No early-out is
possible without breaking the "continuous" case, which is a fidelity
requirement — worth stating in the Consequences so nobody later
"optimises" the all-disabled path.

**O4 — Two `A select this entry point does not own` comments exist**
(`am_chipset.c:2615` in the strobe's default and `:2643` in the
read-effect guard). D5's disposition quotes the string without saying
which; Gate 3 must edit only the second.

**O5 — The release document is consistent with the ADR** on scope,
exclusions, expected behaviour and gate plan; the only correction it
needs is the one B2 forces (its "Expected behaviour" says bit 0 sets
"with all bitplanes disabled in CLXCON" without noting that this is the
reset state and therefore the default).

**O6 — `CLAUDE.md`'s effort claim remains untrue of the files** (see
the header). Sixth consecutive review to record it; still Francesco's
to fix or to retire.

---

## Boundaries touched, and how

- **§14.2 Layer Responsibility** — touched, respected. The new state
  and the new evaluation live entirely in the chipset layer; memory
  gains no new path (the READ_EFFECT dispatch already exists), the HAL
  gains nothing but a recompiled constant, and no layer reaches past
  another for a hidden detail.
- **§14.3 No Leakage** — touched, respected, and this release is the
  point of it: collision is computed in the authoritative machine
  domain, exactly as Exec §18.3 and Annex A.1 condition 1 require, so
  no presentation-side computation can ever feed back into machine
  history.
- **§14.4 HAL boundaries** — not touched. `src/hal/rpi4/main.c` and
  `mmu.h` change only by a compiler-produced size figure.
- **§15.6 State Ownership** — touched, respected. `clxcon`/`clxdat`
  are chipset-owned custom-register state with a single writer each
  (`den_collide` and the read-effect path for `clxdat`; the write case
  for `clxcon`), and D5's structural check pins that. Field placement
  is the one open detail (B2).
- **§15.7 State Visibility** — touched (O2): the observable is
  destructive by the hardware's own design, and the const read path is
  preserved as the non-destructive way to inspect.
- **§16.2 Component Isolation** — respected: one static helper, one
  call site, asserted structurally; `den_sprites`, `den_colour`,
  `bpl_tick`, `spr_tick`, `blt_tick` and the accessor untouched.
- **§16.3 No Hidden Coupling** — the sensitive one, and the reason B1
  matters beyond documentation. The coupling itself is explicit and
  traceable (the evaluation reads two named values in one period at one
  site). What would be hidden is the *other* direction: a frozen suite
  that keeps asserting "CLXCON and CLXDAT are placeholders" while
  passing, and a determinism `memcmp` whose result now depends on where
  two new fields happen to be declared. Both are undocumented side
  effects in §16.3's exact sense until B1 and B2 are applied.
- **§19.3 / §21.3** — respected: video state originates in the
  recreated Denise, and the Display Representation is unchanged (no
  fourth buffer, correctly).
- **§6.5 Smallest Correct Change** — respected in the mechanism
  (two scalars, two rows, one helper, one guard widened) and at risk
  only in the remediation: the edits B1 requires must be confined to
  the falsified claims, not used as an occasion to revise the two
  frozen suites more broadly.
- **§11.1 Authority order** — respected: nothing in the ADR asks code
  to override an approved specification; the two ratified ADRs it
  amends are annotated in place, not rewritten.

---

## Verdict

**FAIL with bounded remediation.** Two blockers (B1, B2) and ten
conditions (C1–C10). No finding touches the mechanism: D1's state, D2's
two rows, D3's four steps and D4's conventions are, as far as I can
verify them against the corpus and the code, correct — and D3 avoids
two readings that a less careful derivation would have taken. The
release does not need to return to Gate 0; the Gate 0 record is sound
and reproduces exactly, needing only C8's factual correction and the
two convention rows C3 and C4 name. All twelve items are Gate 1
repairs to ADR-0039 (and, for C8, one sentence of the record), and none
requires new research.

**Re-attempt criterion:** B1's sweep executed and recorded with every
hit dispositioned including `src/machine/am_memory.c`, `docs/adr/` and
the two frozen suites; B2's reset-window fact, field placement and
`$0001` stated, with obligation 9 rewritten as four checkable claims;
C1–C10 applied.

**This is a recommendation for Francesco, not a gate-pass.** Approval
of ADR-0039 and of R0429's passage past Gate 2 rests with him alone
(Manifest §6.3 and *Human and AI Collaboration*; Roadmap §3). My
recommendation is that ADR-0039 is close to ratifiable and that the
remediation above is mechanical, but that it should be applied before
ratification rather than after — because B1's two live assertions
would otherwise be discovered by Gate 3 as a red build (the playfield
suite) and by nobody at all (the sprite suite).
