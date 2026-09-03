# Gate 2 — Architecture Review (attempt 2) — R0429 / ADR-0039

**Reviewer:** Opus 5 (`gate-architecture-review`), blind and independent.
No sight of the drafting session. Every in-repo fact, every AHRM
quotation, every derived number and every sweep below was re-derived
here — from the mirrored corpus, from the code at HEAD, from my own
greps, and (where the question was empirical) from probe binaries linked
against `build/libaminds_machine.a`. Attempt 1's review was opened only
AFTER my own findings were complete, and solely to verify B1–B2 and
C1–C10 item by item, as the charge required.

**Model in force:** Opus (`claude-opus-5`), this subagent's ordinary
frontmatter default. The Machine Timing design-phase override does NOT
apply: this is the **Custom Chipset** milestone, and that phase closed
2026-08-24 (`CLAUDE.md`'s own override section says so). **No fallback
was observed, and none could have occurred silently:** neither settings
file carries a `fallbackModel` key at all.

**Effort, stated rather than assumed (§7.2).** I read both settings
files actually in force.
`/home/francesco/projects/Aminds/.claude/settings.json` carries a
`permissions` block and nothing else — no model pin, no effort key.
`~/.claude/settings.json` carries `"model": "opus"`,
`"agentPushNotifEnabled": true` and a `permissions` block. **Neither
file carries an `effortLevel` key**, so `CLAUDE.md`'s statement that the
user file "already forces `effortLevel: max` globally" remains untrue of
the files as they stand — the seventh consecutive review to record it
(Observations, O5).

**Date:** 2026-09-03. **Artifacts reviewed at HEAD `8f57918`:**
`docs/adr/0039-denise-collisions.md` (ADR-0039, Proposed, revised);
`releases/R0429_Denise_Collisions/docs/research_gate0.md`;
`releases/R0429_Denise_Collisions/R0429_Denise_Collisions.md`.
**Context read:** ADR-0037, ADR-0038 (both RATIFIED), ADR-0028 (D6 and
C-13 with its ADR-0033 annotation), ADR-0031 D6, ADR-0032, ADR-0033 D8,
ADR-0026, `CUSTOM_CHIPSET_MILESTONE_STATE.md`,
`docs/guides/GATE0_RESEARCH_PROTOCOL.md`,
`docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`, Manifest
§4.1/§6.3–§6.5/§7.2–§7.5/§11.1/§14.2–§14.4/§15.6–§15.7/§16.2–§16.3/
§19.3/§21.3/§30, Exec Architecture v1.4 §18.3,
`ANNEX_Reactivity_Mechanisms.md` §A.1. **Code read:**
`src/machine/am_chipset.c` (the decode table's four relevant comment
blocks, `am_chipset_custom_read_effect` and its two sibling default
guards, `cop_move_allowed`, `bpl_vertical_open`, `den_colour`,
`den_sprites`, `den_tick`), `src/machine/am_memory.c`
(`custom_reg_for_cycle`, `custom_read_word`, `am_memory_read16/write16`),
`src/machine/am_machine.c` (`am_machine_init_with_profile`,
`am_machine_reset`), `include/aminds/am_chipset.h`,
`tests/machine/test_denise_playfield.c`, `test_denise_sprites.c`,
`test_sprite_dma.c`, `test_ports.c`, `test_disk_dma.c`,
`test_timing_master_clock.c`, `tests/check_denise_structure.sh`,
`src/hal/rpi4/main.c`, `src/hal/rpi4/mmu.h`.

---

## Verdict in one line

**FAIL with bounded remediation — two blockers, seven conditions.**
This is a **recommendation for Francesco's approval, not a gate-pass**;
final authority over architecture and release approval rests with him
(Manifest §6.3 and *Human and AI Collaboration*; Roadmap §3).

**The mechanism is right and I now consider it verified to the limit of
what a review can verify without running it.** D1–D4 survived every
independent check I could construct: all fifteen CLXDAT bits against
Table 7-3 position by position, the AND-over-enabled-planes rule against
node0025's NOTE and node015D's NOTE, the pair rule against node0025's
ENSP bit numbering and node0157, the placement rule against
`test_timing_master_clock.c`'s actual `offsetof`, the Copper gate
against `cop_move_allowed`'s actual source, the READ_EFFECT route
against `am_memory.c`'s actual dispatch, and the reset-state `$0001`
against a probe binary. The Gate 0 record reproduces exactly — 745 node
files, 45 hit nodes, my set identical to the record's, node for node.

Both blockers are again in **D5 and the Gate 4 obligations**, not in the
mechanism, and both are the *same two species attempt 1 named*, one
level down. B1: the sweep is now run and recorded, but it is still not
exhaustive — it disposes of one site that does not exist and leaves four
families undispositioned, one of them a live `CHECK` on the very class
this release extends. B2: the `$0001` fact is now stated and is correct,
but it was not propagated into the two places it changes — D5
mis-describes what happens to *both* frozen suites (I proved one goes
red where D5 says it stays green, and the other needs two edits where
D5 says one), and four Gate 4 obligations assert "bit not set" oracles
that `$0001` makes unsatisfiable without a clearing read.

Nothing sends the release back to Gate 0. The research record needed one
correction at attempt 1 (C8), it was made, and I verified the corrected
sentence node by node.

---

## What is genuinely new (this Gate's own charge)

Gate 0's escalation finding stands and I do not re-litigate it. Stated
precisely, three things are new:

1. **The machine's first software-readable state derived from pixels.**
   Everything Denise has published so far (ADR-0037 D5, ADR-0038 D5)
   crosses the §21.3 boundary *outward*. `clxdat` is the first
   pixel-derived datum that flows back *inward*, into the CPU's address
   space — the constraint Exec Architecture v1.4 §18.3 named when it
   deferred the publication boundary to Denise's Gate 2, and what makes
   ADR-0037 D5's option (b) real rather than prospective. Annex A.1
   condition 1 is discharged here.
2. **The Denise window's first read-and-clear register** — the second
   member of the READ_EFFECT class ADR-0031 D6 created for DSKBYTR. The
   class is not new; a *second* member is, and it turns a
   single-register `if` guard into a routing decision.
3. **A new consumer relationship inside `den_tick`**: a per-period
   evaluation that reads the playfield path's output and the sprite
   phase's output *together*, in the same period, and writes chipset
   state that is neither a display buffer nor a colour.

**Does this need a new ADR (§7.5)? Yes** — new CPU-readable chipset
state, a second member of an access class that exists precisely because
it perturbs a const contract, and the discharge of a named
cross-document condition are each independently sufficient; together,
unarguable. ADR-0039 is the right instrument and is at the right
granularity.

---

## Endorsed — verified independently here; preserve through remediation

**E1 — The Gate 0 sweep reproduces EXACTLY.** I ran the record's own
regex (`CLXCON|CLXDAT|collision|collide|ENSP|ENBP|MVBP|overlap`,
case-insensitive, tags stripped, entities decoded, `<title>` included)
over the mirror: **745 node files, 45 nodes hit**, and the set is
identical to the record's table — zero nodes in mine that are not in
the record's, zero in the record's that are not in mine. A-i is
satisfied and independently reproducible.

**E2 — A-iv-quater's corrected sentence (attempt 1's C8) is now
accurate, checked node by node.** node01AD's chapter-7 figure list is
7-1 *Inter-Sprite Fixed Priorities*, 7-2 *Analogy for Video Priority*,
7-3 *Sprite/Playfield Priority*, 7-4 *Interrupt Priorities*. I resolved
each: node0156 carries 7-1, node0158 carries 7-2 (its image twin
`Hard_Pics/7-2.pic` is node02E2 — exactly as the revised sentence
says), node0159 carries 7-3, node016F carries 7-4. None concerns
collision. **C8 is closed and the substantive claim holds.**

**E3 — Every quotation is verbatim.** I diffed each against the node
text: node0025's full CLXCON bit table and its NOTE ("Disabled
bitplanes cannot prevent collisions. Therefore if all bitplanes are
disabled, collisions will be continuous, regardless of the match
values"); node015D's Table 7-4, its three-sentence gloss and its NOTE
("This register is write-only. If all bitplanes are excluded
(disabled), then a bitplane collision will always be detected");
node0026's "This address reads (and clears) the collision detection
register" and the Playfield-1/2 NOTE; node015C's read-only/auto-clear
sentence, Table 7-3 and the single-vs-dual-playfield paragraph;
node015B's sentences; node0157's grouping sentence; node01CF's glossary
entry; node0004's "Dynamically controllable inter-object priority, with
collision detection"; node0060's `CLXDAT *00E R D` / `CLXCON 098 W D`
rows and the legend "`*` Address not writable by the Copper." All
exact. No quotation defect in either artifact.

**E4 — D3 step 4's fifteen bits are correct in every position.** Table
7-3, read directly: bit 0 = *Even bitplanes to odd bitplanes*;
1–4 = *Odd bitplanes to sprite 0(or 1) / 2(or 3) / 4(or 5) / 6(or 7)*;
5–8 = the same for *Even bitplanes*; 9 = *Sprite 0(or 1) to sprite
2(or 3)*; 10 = *0 to 4*; 11 = *0 to 6*; 12 = *2 to 4*; 13 = *2 to 6*;
14 = *4 to 6*; 15 *not used*. D3's `pf1∧pf2`, `pf1∧sp_k`, `pf2∧sp_k`,
`sp_i∧sp_j` assignment maps one for one, and D1's "bit 15 never set" is
the table's own.

**E5 — The AND is load-bearing and D3 gets it right.** "ENBPi = match
required for collision" plus node015D's "polarity (true-false
condition)" gives the per-plane predicate `code bit i−1 == MVBPi`; the
*conjunction* over enabled planes is forced, because an empty
disjunction would render "all disabled ⇒ collisions will be continuous"
as its exact opposite. Vacuous truth is not a convenience here; it is
the only reading that satisfies node0025 and node015D at once. The
record's Family-B row identifying the two phrasings as one rule is
correct.

**E6 — The pair rule is correct.** node0025's ENSP7/5/3/1 at bits
15/14/13/12 map to pairs 3/2/1/0, so D3's `ENSP(2k+1)` = CLXCON bit
12+k; "The even-numbered sprites always are included in the collision
detection" (node015D) is the unconditional term; node0157 supplies the
grouping. `sp_k := present[2k] ∨ (ENSP(2k+1) ∧ present[2k+1])` is
exactly what the three nodes say together.

**E7 — C-CX7 (attachment plays no part) is honestly labelled.** I swept
the whole 745-node corpus for any node containing both a
collision/collide token and an attach token in the same sentence: the
only two nodes that pair the words at all are the Glossary index
(node01AE) and the Sprites index (node0284), neither substantive.
**No source relates ATT to collision.** The convention is over a real
silence, the reading chosen ("each channel by its own bits under ENSP")
is the only one that does not invent a second meaning for ENSPx, and
the hardware trigger is concrete. Attempt 1's C3 is closed.

**E8 — C-CX6 is correctly demoted to a convention.** node015C says
collision "depends only on the actual bits present in the odd-numbered
or even-numbered bitplanes" and never says whether a plane above BPU
has bits present. `den_tick`'s BPU masking at the tap
(`src/machine/am_chipset.c:6852-6854`) is what makes a plane above BPU
contribute 0. Recording that as C-CX6 in R0427's C-DN3 family, with a
hardware trigger, is right under §6.4/§7.2. Attempt 1's C4 is closed.

**E9 — The reset-state claim is CORRECT, and I proved it rather than
argued it.** `bpl_vertical_open` with `diwstop = 0` computes
`vstop = 0 | ((~0 & 1) << 8) = 256`; `den_tick` computes `hstart = 0`,
`hstop = 256`. A probe binary linked against the model prints, after
`am_machine_reset` on an unprogrammed machine:
`cck=20 hpos=20 vpos=0 den_units=80 diwstrt=0000 diwstop=0000` and
`VSTART=0 VSTOP=256 HSTART=0 HSTOP=256 vertical_open=1`. Every one of
reset's 80 periods has `p = 2·hpos + (q≥2) ≤ 41 < 256`, so every one is
in-window; with `clxcon = 0` both playfields are vacuously present.
**`clxdat == $0001` when `am_machine_reset` returns**, and still
`$0001` after 100 NOP steps because bit 0 is sticky and no other bit
can set with no sprite armed. D1's, the Consequences' and obligation
9(ii)'s statements are all exactly right.

**E10 — D1's field placement rule is correct and load-bearing.**
`test_timing_master_clock.c:885` really does
`memcmp(&chipset_before, &m.chipset, offsetof(am_chipset_t, den_hist))`
and `:890` really does assert `den_units == 880`. `den_hist[6]`
(`include/aminds/am_chipset.h:2218`) really is the first declared
Denise field, so a field declared after it is outside the compared
prefix by construction. Obligation 9(i)'s two numbers are the test's
own. **Attempt 1's B2 is closed on this point.**

**E11 — The Copper mechanism is stated correctly now.**
`cop_move_allowed` returns 0 for every offset below `$0040`
unconditionally, gates `$0040`–`$007E` on CDANG, and returns 1 at or
above `$0080`. CLXDAT `$00E` is unreachable by the offset gate whatever
its class; CLXCON `$098` is reachable without CDANG. D2 and obligation
6 now name the offset gate and keep node0060's `*` as the source fact.
**Attempt 1's C5 is closed** (with one factual nit, C2 below).

**E12 — The READ_EFFECT route is right and `am_memory.c` genuinely
needs no code change.** `custom_reg_for_cycle` rejects writes to a
READ_EFFECT offset (`:386-388`); `custom_read_word` routes reads to the
non-const `am_chipset_custom_read_effect` (`:439-465`) through an
already-non-const `memory->chipset`, leaving `am_chipset_custom_read`'s
const contract intact. The dispatch is class-driven and select-agnostic,
so a second member costs zero code there — exactly as D5 (*B1*) now
says, and its "two comment blocks" is right: `:375-389` and `:439-465`
both describe the route as DSKBYTR's alone. **Attempt 1's C1 is closed
too**: ADR-0031's *Decision 6* is indeed the registers decision that
created the class ("DSKBYTR: the STROBE-SHAPED read-effect route … the
first register with both a readable value and a read side effect"), and
D9 is "Deferred, named".

**E13 — C6's precision is right and matters.** `den_tick`'s locals
`code` and `present` are the values later stored into
`den_code`/`den_spr`; `den_sprites` fills `*out_present` before the
priority resolver, so presence is pre-priority and window-independent
as ADR-0038 D5/C-DS4 promised. Placing `den_collide` immediately after
`den_sprites` is the only placement with both values in hand. The two
line buffers keep their §21.3 publication role and gain no in-machine
reader. **Attempt 1's C6 is closed.**

**E14 — C9 is closed and verified.** `sizeof(am_machine_t)` is
1,318,984 today, and the only two sites are
`src/hal/rpi4/main.c:91` (`_Static_assert`) and `src/hal/rpi4/mmu.h:22`
(prose). D1's "the figure is the COMPILER's, written at both sites" is
the correct discipline.

**E15 — `tests/check_denise_structure.sh` extends cleanly.** Its engine
order check (1) greps only `spr_tick|den_tick|blt_tick`, so a new static
helper cannot perturb it; check (5)'s reset-line loop is a literal field
list that takes two more names; the D5 bound is coherent with the
script as it stands.

---

## Blockers

### B1 — The sweep is now run and recorded, but it is still not exhaustive: one disposed site does not exist, and four families are undispositioned — one of them a live `CHECK` on the READ_EFFECT class itself

D5 now records the command and promises "**Every hit, with its
disposition**". I ran exactly that command:

```
LC_ALL=C /bin/grep -rn -a -i -E "clxcon|clxdat|collision|R0429|READ_EFFECT" \
    src include tests tools docs/adr
```

**378 hits.** 84 are ADR-0039's own. 168 belong to a single
false-positive family (the CPU/dispatch sense of "collision" —
`include/aminds/am_cpu.h`, `src/machine/am_cpu.c`, the `test_cpu_*`
suites, `test_cpu_dispatch_index.c`, `test_cpu_move_matrix.c`,
`test_chipset_slot_grid.c`, `include/aminds/am_bus.h`,
`test_machine_skeleton.c`, ADR-0015, ADR-0018). **126 are substantive.**
Against D5's list:

**(a) One disposed site does not exist — the exact species attempt 1's
B1(c) named, recurring.** D5 disposes of two decode-table comments in
`am_chipset.c`, quoting *"CLXCON and CLXDAT stay on the placeholder"*
and *"keep the window's placeholder until the display release decides
them"*. The first exists (`:2258`). **The second has zero hits in the
tree.** It is the pre-R0427 wording that ADR-0037 D8 (`:186`) records as
*already reworded at R0427*; it has been copied out of ADR-0037's
history into R0429's bounds. The genuinely second decode-table site is
never quoted: `src/machine/am_chipset.c:2482-2488`, R0427's own "FIVE
NEIGHBOURING OFFSETS STAY UNCLAIMED" block, which ends *"$098 CLXCON and
$00E CLXDAT are COLLISION, which is R0429's (ADR-0037 D9), so they keep
the placeholder for one more release and not for ever."* That block is
the source-side twin of the test assertion D5 does name, and it must be
in the list under its own text.

**(b) `tests/machine/test_ports.c` is undispositioned, and it carries a
live `CHECK` about the READ_EFFECT class.** Two hits, `:107` and `:112`:

```c
/* All five reads are PLAIN reads: the corpus's only documented
 * "read and clear" is CLXDAT $00E, which is not ours. */
CHECK(cls != (uint8_t)AM_CHIPSET_CUSTOM_CLASS_READ_EFFECT,
      "POTGOR is a PLAIN read - no read side effect is documented for it");
```

I checked it: the assertion is scoped to `$016` and stays green and
true, and "not ours" means "not a ports register", which stays true
for ever. **The correct disposition is "left as written, with the
reason" — but it is not recorded**, and obligation 9(iv) names only
three suites, so a Gate 3 implementer running D5's own command meets
this hit with no instruction. (D5 mentions `test_ports.c` only at
obligation 9(iii), for a different site, `:692`.) Note also that D5
files the *identical sentence* in `am_chipset.c:2403` under the
`am_chipset.c` heading as "R0418's port-rows comment" — the sentence
exists in both files and only one instance is disposed.

**(c) ADR-0028's C-13 is undispositioned, and R0429 falsifies it in two
places.** `docs/adr/0028-sprite-dma.md:360` states the chip-column rule:
*"a pure-Denise CONTROL register with no Agnus writer (BPLCON1/2,
CLXCON/CLXDAT) stays deferred"*; `:389`, inside the ADR-0033/R0418
amendment block Francesco ratified in writing, repeats *"BPLCON1/2 and
CLXCON/CLXDAT stay deferred exactly as before."* D5's `docs/adr/` list
disposes only of ADR-0028 **D6's** R0428 annotation. The R0427 precedent
is not available as cover: ADR-0037 declined to annotate ADR-0028 on the
argument that "nothing in it changes" (*attempt 2 C2*, `:643`) — an
argument R0429 cannot make, because it annotates D6 anyway and because
after this release C-13's parenthetical example list is entirely spent.
Decide it explicitly (annotate C-13 in place, or record it as dated rule
text whose examples are historical), but decide it.

**(d) Three smaller hits with no disposition**, each cheap:
`docs/adr/0032-serial-uart.md:228` (alternative (D), "SERDATR as
READ_EFFECT — rejected": still true, but it is a class-membership
statement in the swept scope); `docs/adr/0033-ports-potentiometers.md:506`
and `:538` (D8 quotes C-13's "stays deferred" and then excludes
CLXCON/CLXDAT from the port clause — the second stays true, the first
inherits (c)); `docs/adr/0037-denise-playfield.md:123` (D1's `den_code`
row, "what R0429's collision logic and R0428's merge read", future
tense — the *header* counterpart at `am_chipset.h:2188` IS disposed,
the ADR row is not). `tests/machine/test_disk_dma.c:579` is a scoped
seven-row table that stays green (I checked it asserts nothing about the
class's cardinality) — one line to say so.

**(e) Two quotations in the list are approximate.** D5 quotes
`am_chipset.h`'s doc line as *"what R0429's collisions will read"*; the
text is *"is what R0429's collisions read"* (`:2188`). D5 quotes
`test_sprite_dma.c`'s header as *"Collision alone still does not exist
(F-SP11's fourth element, R0429)"*; the text is line-wrapped across
`:55-56` and matches on reflow. The second is harmless; the first, plus
(a), is why "swept" cannot yet be asserted.

**(f) The word "exhaustive" is doing work the list cannot support.**
D5 opens "bounds exhaustive". With (a)–(d) outstanding it is not, and
the 168-hit false-positive family is not named anywhere — a future
reader re-running the command has no way to know at a glance which 168
of 378 hits were considered and dismissed.

**Remediation (bounded):** replace the phantom quote with
`am_chipset.c:2482-2488`'s actual text; add dispositions for
`test_ports.c:107/112`, ADR-0028 `:360`/`:389`, ADR-0032 `:228`,
ADR-0033 `:506`/`:538`, ADR-0037 `:123`, `test_disk_dma.c:579`; name
the CPU/dispatch false-positive family once with its count; correct the
two approximate quotations; and either complete the list or drop
"exhaustive" for "complete as of HEAD `8f57918`, re-run at Gate 3".

### B2 — The `$0001` fact is now stated and correct, but it was NOT propagated: D5 mis-describes what happens to BOTH frozen suites, and four Gate 4 obligations become unsatisfiable

The fact itself is right (E9). Its consequences are not carried through.

**(a) `tests/machine/test_denise_sprites.c:2409-2412` goes RED. D5 says
it stays green.** D5's disposition reads: *"the 'collision stays
unclaimed' check … would stay GREEN while false (a wrong-direction read
of `$098` and an unset `clxdat` both read 0)"*. The premise "an unset
`clxdat`" is falsified by the ADR's own new fact. The suite's
`compose()` is `memset` + `am_machine_init` with no reset — but
`bus_write16`/`bus_read16` are `am_memory_write16`/`read16`, which run a
**timed** `bus_cycle` and therefore tick Denise before the value is
produced. A probe binary confirms it directly:

```
SPRITES check: after CLXCON write den_units=0;
  after $098 read den_units=8 hpos=2 vpos=0 window_open=1
```

Eight periods have already been emitted at `hpos` 1–2 (`p ∈ {2..5} <
256`, `vpos 0 < VSTOP 256`), all in-window, with `clxcon` either 0 or
`$1234` — and `$1234` leaves PF1 vacuous (no odd plane enabled) and PF2
matching (`ENBP4` set, `MVBP4 = 0`, `code` bit 3 = 0), so bit 0 sets
either way. Under R0429 the comparison becomes `0 == $0001` → **red**,
in whichever order the compiler evaluates the two calls. The *action*
D5 prescribes (turn the check positive) is right; the *reason* is wrong,
and the wrong reason is what attempt 1 supplied and the revision
inherited unchecked.

**(b) `tests/machine/test_denise_playfield.c` needs TWO assertions
edited. D5 says "in that one check only".** The `ecs_clean` check at
`:2218-2222` goes red (`$098`/`$00E` no longer decode `CLASS_NONE`) —
D5 has this. The check *immediately below*, `:2223-2229`, is:

```c
CHECK(bus_write16(&g_m, REG_BPLCON3, 0xFFFFu) == AM_OK
          && bus_write16(&g_m, REG_DIWHIGH, 0xFFFFu) == AM_OK
          && bus_read16(&g_m, REG_DENISEID) == 0x0000u
          && bus_read16(&g_m, REG_CLXDAT) == 0x0000u
          && bus_write16(&g_m, REG_CLXCON, 0xFFFFu) == AM_OK,
      "...and all five still answer the window's placeholder in both "
      "directions - which is what keeps the ECS extension and R0429 additive");
```

`test_group12_structural_consequences` composes at `:2167` and writes no
DIW register, so the window is the reset window. A probe replicating the
group's prefix (BPLCON1/2 writes, 32 COLOR writes, 34 reads) prints
`cck=134 hpos=134 vpos=0 den_units=536` at the moment of the CLXDAT
read: 536 periods emitted from `hpos` 1, of which every period up to
`hpos` 127 is in-window. `clxdat` is `$0001`, the fourth conjunct is
false, and **this check goes red too**. (Its last conjunct is a second
problem the short circuit hides: after R0429 `bus_write16(REG_CLXCON,
0xFFFF)` is a real write that programs every ENBP and every MVBP to 1.)
Obligation 9(iv) — "the only pre-R0429 suites edited are the three D5
names, each in the one assertion D5 names" — is therefore unsatisfiable
as written.

**(c) Four Gate 4 obligations assert "bit not set" oracles that `$0001`
makes impossible without a clearing read.** Because bit 0 is set before
any test writes a register, and is sticky until read:

- obligation 1's *"not set with the window closed on every line"* — the
  window cannot be closed during reset's own 20 colour clocks, so bit 0
  is already set when the test starts;
- obligation 7's *"two sprites overlapping in the border: no bit"* —
  bit 0 will be present regardless;
- obligation 3's *"bit 1 clear with ENSP1 = 0"* and obligation 2's
  *"bit 1 set exactly where plane 1 matches"* — both need a clearing
  read between positions, or they measure accumulation rather than the
  period's own result.

Obligation 1's positive half also over-narrows: with `BPU = 0` there is
no "displayed pixel" and bit 0 still sets. The rule is *any in-window
period*, which is what makes the reset fact true in the first place.

**Remediation (bounded):** correct D5's reason for
`test_denise_sprites.c` (it goes red, and why); extend the
`test_denise_playfield.c` disposition to both checks in the block,
naming the CLXCON-write conjunct; restate obligation 9(iv) to match
(three suites, four assertions); and give every "bit not set" oracle in
obligations 1, 2, 3 and 7 an explicit clearing read of `$DFF00E` as its
first step, with obligation 1's positive half restated as "any in-window
period" rather than "any displayed pixel".

---

## Conditions (apply before ratification)

### C1 — The Alternatives section still carries the node015B over-reading that D3 step 1 retired

Attempt 1's C2 named *two* places resting C-CX1 on node015B "speaking of
pixel positions 'on the screen'": D3 step 1 and the Alternatives
section. D3 step 1 was corrected, correctly and well — I verified the
node's two sentences and the qualifier does belong to the display
sentence, not the collision sentence. **The Alternatives bullet was
not**: it still reads *"possible under the model … but node015B speaks
of pixel positions 'on the screen'; chosen the narrower rule with a
trigger."* The ADR now argues C-CX1 two incompatible ways in two
sections. Restate the bullet on D3 step 1's grounds (structural absence
of the playfield operands in the border; node006F is about display, not
detection; narrower rule with a hardware trigger). The Gate 0 record's
F-CX6(a) carries the same retired reading and should get the same
one-line correction, since it is the record the ADR cites.

### C2 — D2's "the OCS map happens to keep every read row below $040" is inexact against node0060

I parsed node0060's direction column. Its read rows are BLTDDAT `$000`
(ER), DMACONR, VPOSR, VHPOSR, DSKDATR (ER), JOY0DAT, JOY1DAT, CLXDAT,
ADKCONR, POT0DAT, POT1DAT, POTGOR, SERDATR, DSKBYTR, INTENAR, INTREQR —
all below `$040`, all starred — **and DENISEID**, which the node lists
as `DENISEID  ~07C  R  D( E )`: a read row at `$07C`, above `$040`,
carrying `~` (CDANG-gated) rather than `*`. The model-level statement
survives — DENISEID is ECS and unclaimed (Roadmap §12) — but the
source-level one as written does not. Qualify it: "every read row the
OCS model claims lives below `$040`; node0060's one read row above it,
DENISEID `$07C`, is ECS and unclaimed."

### C3 — Closing C-DS4's register row retires a convention that is still live

D4 (*C10*) says this release "CLOSES the live register's C-DS4 row". The
row (`CUSTOM_CHIPSET_MILESTONE_STATE.md:471`) reads: *"**C-DS4**
(presence per channel = its own code ≠ 0, attach or not, recorded every
period, window-independent) | model choice, R0428 (D3, D5) | trigger:
R0429's Gate 0 decides the window question for collision; owner: the
R0429 release"*. What R0429 answers is the *trigger*, not the
convention: C-DS4 itself remains a live model choice, and ADR-0039's own
Gate 4 obligation 3 tests it ("an attached pair's odd channel counts by
its OWN bits (C-DS4)"). Closing the row outright drops a live convention
out of the register, which is precisely what the register exists to
prevent. **Re-row C-DS4 with a hardware trigger** (a capture of an
attached pair's presence), as C-CX7 is rowed, rather than closing it.

### C4 — The two standing facts D4 rows need their owner and trigger stated

D4 says the release opens "the two standing facts of the Consequences
(the reset-state `$0001`; no early-out on the continuous path)" but
gives owners and triggers only for C-CX1–C-CX7. The register's own idiom
for a fact of this kind already exists, at `:455` for R0427's twin:
*"trigger: none — a standing fact any future whole-chipset memcmp across
time must respect; owner: the milestone release flow."* Use it, for
both, verbatim in shape. (This is the repository's standing rule that
every disclosed residual carries an owner and a concrete reopening
trigger.)

### C5 — The Release Definition Document cites a decision that does not exist

`R0429_Denise_Collisions.md:49` reads "every pre-R0429 suite green and
unmodified except claim corrections **D8** lists". ADR-0039 has D1–D5;
the claim-correction list is **D5**'s. A stale pointer from the drafting
sequence — correct it, and check the same line against B2's corrected
count (three suites, four assertions).

### C6 — D5's *O4* disambiguation names two comments where there are three

D5 says the edited comment is "the READ-EFFECT guard's, NOT the strobe
default's twin". There are **three** `A select this entry point does not
own` comments in `am_chipset.c`: `:2615` (the strobe's default), `:2643`
(the read-effect guard — the one to edit), `:3120` (the beam read's
default). The site named is unambiguous by function; "twin" is not.
Say "the READ-EFFECT guard's at `:2643`, not the strobe default's
(`:2615`) nor the beam read's (`:3120`)".

### C7 — One sentence of D1 is true only inside the bound guard

D1 (*C6*) says the local values and the buffered ones "are identical".
The stores at `am_chipset.c:6933-6937` sit inside
`if (chipset->den_units < AM_CHIPSET_DEN_LINE_PERIODS)`, so on the
(declared unreachable, correctly documented) overflow path `den_collide`
would evaluate while `den_code`/`den_spr` would not be written. One
clause — "identical wherever the ADR-0037 D3 step 6 bound guard admits
the store, which it always does" — keeps the sentence true under §7.2.

---

## Observations (no action required)

**O1 — An inherited inaccuracy, surfaced while verifying C2; not
R0429's to fix.** `src/machine/am_chipset.c:2368` states *"$DFF07C is
NOT here and its absence is the source's: node0060 lists nothing at that
offset."* node0060 does list it: `DENISEID  ~07C  R  D( E )`. This is
R0416's sentence, outside R0429's blast radius, and I raise it only so
the owner is not left to discover it later. (`am_chipset.h:560-564` and
ADR-0033 D8 both treat DENISEID as present in node0060's column, so the
repository already disagrees with itself here.)

**O2 — The evaluation is correctly pre-priority.** D3 step 2 now says
so, and the code makes it true by construction: `den_sprites` writes
`*out_present` before the resolver. A sprite hidden behind a playfield
still collides, which is what "attempt to overlap" requires.

**O3 — D3's `pf1`/`pf2` are not `den_tick`'s `pf1`/`pf2`.** The names
D3 step 2 uses for the two collision predicates are already taken, in
the very function D3 places the call in, by `den_colour`'s
dual-playfield three-bit codes (`den_tick:6757-6758`, assigned at
`:6877`). Since the predicates live inside `den_collide` there is no C
collision, but the ADR is the implementer's specification and a reader
will trip. A distinct spelling (`cpf1`/`cpf2`, or "PF1-present") would
cost nothing.

**O4 — §15.7 exposure, inherited not created.** Any bus read of
`$DFF00E` clears the register, a future trace instrument included. That
is DSKBYTR's existing exposure; the const `am_chipset_custom_read` path
remains the ownership-respecting way to inspect. D2 states it.

**O5 — `CLAUDE.md`'s effort claim remains untrue of the files** (see the
header). Seventh consecutive review to record it; still Francesco's to
fix or retire.

---

## Boundaries touched, and how

- **§14.2 Layer Responsibility** — touched, respected. The new state and
  the new evaluation live entirely in the chipset layer; memory gains no
  new path (the READ_EFFECT dispatch is class-driven and select-agnostic,
  verified at `am_memory.c:439-465`); the HAL gains only a
  compiler-produced constant.
- **§14.3 No Leakage** — touched, respected, and this release is the
  point of it: collision is computed in the authoritative machine
  domain, as Exec §18.3 and Annex A.1 condition 1 require, so no
  presentation-side computation can feed back into machine history.
- **§14.4 HAL boundaries** — not touched. `main.c` and `mmu.h` change
  only by the `sizeof` figure.
- **§15.6 State Ownership** — touched, respected. `clxcon`/`clxdat` are
  chipset-owned with a single writer each (the CLXCON write case;
  `den_collide` plus the read-effect path for `clxdat`), pinned by the
  structural check. Field placement is now specified and correct (E10).
- **§15.7 State Visibility** — touched (O4): the observable is
  destructive by the hardware's own design; the const path is preserved.
- **§16.2 Component Isolation** — respected: one static helper, one call
  site, asserted structurally; `den_sprites`, `den_colour`, `bpl_tick`,
  `spr_tick`, `blt_tick` and the accessor untouched.
- **§16.3 No Hidden Coupling** — the sensitive one, and the reason B1
  and B2 matter beyond documentation. The forward coupling is explicit
  and traceable. What would be hidden is the reverse: two frozen suites
  whose assertions this release silently changes the meaning of, and a
  determinism `memcmp` whose result depends on where two fields are
  declared. The declaration hazard is now closed (E10); the assertion
  hazard is not, because D5 describes it wrongly (B2).
- **§19.3 / §21.3** — respected: video state originates in the recreated
  Denise; the Display Representation is unchanged, and D1 correctly
  refuses a fourth buffer.
- **§6.5 Smallest Correct Change** — respected in the mechanism (two
  scalars, two decode rows, one helper, one guard widened) and at risk
  only in the remediation: the edits B1/B2 require must stay confined to
  the falsified claims.
- **§7.3 Priority Order** — correctly applied. Historical fidelity
  drives every choice (the vacuous AND, the planar rather than colour
  code, mode independence, pre-priority evaluation); the one performance
  question — no early-out on the continuous path — is decided for
  fidelity and recorded as such (O3 of attempt 1, now in the
  Consequences). Development convenience never appears.
- **§11.1 Authority order** — respected: nothing asks code to override
  an approved specification; the ratified ADRs are annotated in place,
  not rewritten. The one gap is C-13 (B1(c)), which is an annotation
  *omission*, not an override.

---

## Scope and specification: does anything go backward?

**Gate 0 — no.** The record reproduces exactly (E1), its figure sentence
is now accurate (E2), its quotations are verbatim (E3), and its
conventions are correctly split between sourced (C-CX5) and
conventional. One line of F-CX6(a) needs C1's correction; that is a Gate
1-level edit to a Gate 0 artifact, not new research.

**Gate 1 — no change of scope, but two changes of content.** Both
blockers and all seven conditions are repairs to ADR-0039 (and one line
of the Release Document, C5). None requires new research, none changes
what the release does, and none touches D1–D4's mechanism. The scope
statement in the Release Document is correct as it stands, except for
C5's stale pointer.

---

## Verdict

**FAIL with bounded remediation.** Two blockers (B1, B2) and seven
conditions (C1–C7).

The mechanism is, as far as I can verify it against the corpus and the
code, **correct in every particular** — and this is the first Denise
release where I found no defect at all in the derivation, the
quotations, the Gate 0 sweep, or the reset-state arithmetic. What fails
is again the ring around it: D5's blast-radius list and the Gate 4
oracles. Both blockers are narrow, both are mechanical, and both are
recurrences of the two species attempt 1 named — which is itself the
finding worth recording, because the remediation closed the *instances*
attempt 1 cited and not the *classes* it described.

**Re-attempt criterion:** B1's remaining dispositions recorded (the
phantom quote replaced by `am_chipset.c:2482-2488`'s real text;
`test_ports.c`, ADR-0028 C-13, ADR-0032, ADR-0033, ADR-0037 `:123`,
`test_disk_dma.c` all dispositioned; the false-positive family named
once); B2's two suite descriptions corrected (the sprite check goes
red; the playfield block needs two edits), obligation 9(iv) restated to
match, and a clearing read added to every "bit not set" oracle in
obligations 1, 2, 3 and 7; C1–C7 applied.

**This is a recommendation for Francesco, not a gate-pass.** Approval of
ADR-0039 and of R0429's passage past Gate 2 rests with him alone
(Manifest §6.3 and *Human and AI Collaboration*; Roadmap §3). My
recommendation is that ADR-0039's architecture is ratifiable and that
the remediation above should be applied before ratification rather than
after — because as D5 now stands, Gate 3 would take a red build it was
told to expect green, and Gate 4 would write four oracles that cannot
pass.
