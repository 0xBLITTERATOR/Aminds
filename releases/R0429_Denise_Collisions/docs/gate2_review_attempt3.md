# Gate 2 — Architecture Review (attempt 3) — R0429 / ADR-0039

**Reviewer:** Opus 5 (`gate-architecture-review`), blind and independent.
No sight of the drafting session. Every in-repo fact, every AHRM
quotation, every derived number and every sweep below was re-derived
here — from the mirrored corpus, from the code at HEAD, and from my own
greps and parses. The two prior reviews were opened only AFTER my own
findings were complete, and solely to verify attempt 2's B1–B2 / C1–C7
and to spot-check attempt 1's closures, as the charge required.

**Model in force:** Opus (`claude-opus-5`), this subagent's ordinary
frontmatter default. The Machine Timing design-phase override does NOT
apply — this is the **Custom Chipset** milestone, and that phase closed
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
the files as they stand — the eighth consecutive review to record it
(Observations, O5).

**Date:** 2026-09-03. **Artifacts reviewed at HEAD `1df446f`:**
`docs/adr/0039-denise-collisions.md` (ADR-0039, Proposed, revised twice);
`releases/R0429_Denise_Collisions/docs/research_gate0.md`;
`releases/R0429_Denise_Collisions/R0429_Denise_Collisions.md`.
**Context read:** ADR-0037, ADR-0038 (both RATIFIED), ADR-0028 (D6, C-13
and the ADR-0033/R0418 amendment block), ADR-0031 (Decision 6 and
Decision 9), ADR-0032, ADR-0033 D8, ADR-0026,
`CUSTOM_CHIPSET_MILESTONE_STATE.md`,
`docs/guides/GATE0_RESEARCH_PROTOCOL.md`,
`docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`, Manifest
§4.1/§6.3–§6.5/§7.2–§7.5/§11.1/§14.2–§14.4/§15.6–§15.7/§16.2–§16.3/
§19.3/§21.3/§30, Exec Architecture v1.4 §18.3,
`ANNEX_Reactivity_Mechanisms.md` §A.1. **Code read:**
`src/machine/am_chipset.c` (the decode table's five relevant comment
blocks, `am_chipset_custom_read_effect` with its header and its three
sibling guards, `cop_move_allowed`, `bpl_vertical_open`, `den_colour`,
`den_sprites`, `den_tick`), `src/machine/am_memory.c` (`bus_cycle`,
`custom_reg_for_cycle`, `custom_read_word`, `am_memory_read16`),
`include/aminds/am_chipset.h`, `tests/machine/test_denise_playfield.c`,
`test_denise_sprites.c`, `test_sprite_dma.c`, `test_ports.c`,
`test_disk_dma.c`, `test_timing_master_clock.c`,
`tests/check_denise_structure.sh`, `src/hal/rpi4/main.c`,
`src/hal/rpi4/mmu.h`.

---

## Verdict in one line

**PASS WITH CONDITIONS — no blockers; eleven conditions, the first three
blocker-adjacent.** This is a **recommendation for Francesco's approval,
not a gate-pass**; final authority over architecture and release
approval rests with him (Manifest §6.3 and *Human and AI
Collaboration*; Roadmap §3).

The mechanism (D1–D4) is right, and I now consider it verified to the
limit of what a review can verify without running it — I re-derived it
end to end rather than inheriting attempt 2's word for it. Attempt 2's
two blockers and all seven conditions are **genuinely closed**, item by
item, and I re-ran D5's own recorded sweep command at the HEAD it names
and reproduced its arithmetic exactly (378 hits; 84 in the ADR; 168 in
the named CPU/dispatch family; 126 remaining). Attempt 1's closures
still hold.

What I found that neither prior attempt did is the *third* generation of
the same species, and it is now small enough to be a condition rather
than a blocker: **two live claims that R0429 falsifies are still
undispositioned** (one of them in the header of the very function D2
extends), and **one Gate 4 oracle is still unsatisfiable** for exactly
the `$0001` reason attempt 2 fixed in four other oracles and missed in
this one. Each is a single named edit at a named line, verifiable by
inspection; none is architectural; none needs new research; none would
be caught only by another blind review. That is the difference between
this attempt and the last two, and it is why the verdict moves.

I also raise one finding that is genuinely new in kind, not a residue of
the earlier reviews: **C-CX3 records a resolution to a race the model
cannot express** (C2 below).

Nothing sends the release back to Gate 0. Nothing changes its scope.

---

## What is genuinely new (this Gate's own charge)

Gate 0's escalation finding stands and I do not re-litigate it. Stated
precisely, three things are new, and I agree with all three:

1. **The machine's first software-readable state derived from pixels.**
   Everything Denise has published so far (ADR-0037 D5, ADR-0038 D5)
   crosses the §21.3 boundary *outward*, to a host harness that owns
   nothing. `clxdat` is the first pixel-derived datum that flows back
   *inward*, into the CPU's address space. This is precisely the
   constraint Exec Architecture v1.4 §18.3 named when it deferred the
   publication boundary to Denise's Gate 2 — "pixel generation has
   machine-visible side effects … Every effect software can observe must
   be computed in the authoritative domain" — and it is what makes
   ADR-0037 D5's option (b) real rather than prospective. Annex A.1's
   condition 1 ("Collision detection is pixel-exact … VERIFY the exact
   register-level semantics against the AHRM at the Denise release") is
   discharged here, and this release is the release its own text names.
2. **The Denise window's first read-and-clear register** — the second
   member of the READ_EFFECT class ADR-0031 Decision 6 created for
   DSKBYTR. The class is not new; a *second member* is, and it turns a
   single-register `if` guard into a routing decision, and turns a
   function written as one register's into the class's.
3. **A new consumer relationship inside `den_tick`**: a per-period
   evaluation that reads the playfield path's output and the sprite
   phase's output *together*, in the same period, and writes chipset
   state that is neither a display buffer nor a colour.

**Does this need a new ADR (§7.5)? Yes.** New CPU-readable chipset
state; a second member of an access class that exists precisely because
it perturbs a const contract; and the discharge of a named
cross-document condition of admission — each is independently
sufficient, and together the question is not close. ADR-0039 is the
right instrument and is at the right granularity: one ADR, five
decisions, no attempt to re-open ADR-0037 D5's publication boundary,
which this release consumes rather than revisits.

---

## Endorsed — verified independently here; preserve through remediation

**E1 — The Gate 0 corpus sweep reproduces EXACTLY, from my own parse.**
I ran the record's own regex
(`CLXCON|CLXDAT|collision|collide|ENSP|ENBP|MVBP|overlap`,
case-insensitive, tags stripped, entities decoded) over the mirror:
**745 node files, 45 nodes hit**, and my hit set is identical to the
record's table — node for node, with no node in mine absent from the
record and none in the record absent from mine. A-i and A-ii are
satisfied and independently reproducible.

**E2 — Every quotation in both artifacts is verbatim.** I diffed each
against the node text I extracted myself: node0025's complete CLXCON bit
table and its NOTE ("Disabled bitplanes cannot prevent collisions.
Therefore if all bitplanes are disabled, collisions will be continuous,
regardless of the match values"); node015D's Table 7-4, its three-
sentence gloss and its NOTE; node0026's "This address reads (and clears)
the collision detection register" and the Playfield-1/2 NOTE; node015C's
read-only/auto-clear sentence, Table 7-3 and the single-vs-dual-
playfield paragraph; node015B's two sentences; node0157's grouping
sentence; node01CF's glossary entry; node0004's "Dynamically
controllable inter-object priority, with collision detection" (which
straddles a line break in the source and is joined correctly).
node01AD's chapter-7 figure list is 7-1/7-2/7-3/7-4 exactly as the
record's corrected A-iv-quater sentence says, and none concerns
collision. **No quotation defect anywhere in either artifact.**

**E3 — Appendix B's two rows and the legend are exact, and D2's DENISEID
qualification is correct.** I parsed node0060's direction column myself:
`CLXDAT *00E R D Collision data register (read and clear)` and
`CLXCON 098 W D Collision control`; the legend is "`*` Address not
writable by the Copper." Every `R` row in the whole table is below
`$040` **except** `DENISEID ~07C R D( E )` — which carries `~`, not `*`,
and is ECS. D2's revised clause ("every read row the OCS model CLAIMS
lives below $040 — node0060's one read row above it, DENISEID `~07C`, is
ECS and unclaimed") is exactly right, and I confirmed against the decode
table that every `CLASS_READ` row the model actually claims ($002, $008,
$00A, $00C, $010, $012, $014, $016, $018, $01A, $01C, $01E) is below
$040. **Attempt 2's C2 is closed and correct.**

**E4 — D3 step 4's fifteen bits are correct in every position.** Table
7-3 read directly from node015C, cross-checked against node0026's own
copy: bit 0 *Even bitplanes to odd bitplanes*; 1–4 *Odd bitplanes to
sprite 0(or 1)/2(or 3)/4(or 5)/6(or 7)*; 5–8 the same for *Even
bitplanes*; 9 *Sprite 0(or 1) to sprite 2(or 3)*; 10 *0 to 4*; 11 *0 to
6*; 12 *2 to 4*; 13 *2 to 6*; 14 *4 to 6*; 15 *not used*. D3's
`cpf1∧cpf2`, `cpf1∧sp_k`, `cpf2∧sp_k`, `sp_i∧sp_j` assignment maps one
for one, with node0026's NOTE ("Playfield 1 is all odd-numbered enabled
bitplanes") supplying the PF↔parity identification. D1's "bit 15 never
set" is the table's own.

**E5 — The AND is load-bearing, and the plane↔code-bit mapping is
right.** "ENBPi = match required for collision" plus node015D's
"polarity (true-false condition)" gives the per-plane predicate
`code bit i−1 == MVBPi`; the *conjunction* over enabled planes is forced,
because a disjunction would render "all disabled ⇒ collisions will be
continuous" as its exact opposite. I checked the bit numbering against
the code rather than against the ADR: `den_colour` returns
`code = b & 0x3F` where `b` is assembled with plane *i* at bit *i−1*
(`am_chipset.c:6852-6854`), so "code bit i−1" is plane *i*. Correct.

**E6 — The pair rule is correct.** node0025's ENSP7/5/3/1 sit at bits
15/14/13/12 and map to pairs 3/2/1/0, so D3's `ENSP(2k+1)` is CLXCON bit
12+k; "The even-numbered sprites always are included in the collision
detection" (node015D) is the unconditional term; node0157 supplies the
grouping. `sp_k := present[2k] ∨ (ENSP(2k+1) ∧ present[2k+1])` is
exactly what the three nodes say together.

**E7 — The three silences are real, and I verified them under A-iv-ter's
own flattening discipline** (the record does not show that it did — C6
below). Flattening every node to a single line and scanning ±250
characters around every `collision|collide` occurrence: the only nodes
that put an *attach* token anywhere near a collision token are the
Glossary index (node01AE) and the Sprites index (node0284), neither
substantive — **no source relates ATT to collision** (C-CX7's silence is
real). The only nodes that put *display window / DIWSTRT / DIWSTOP /
border* near a collision token are index nodes — **no source relates the
display window to collision** (C-CX1's silence is real). No node puts
*reset / power-up / initialize* anywhere near CLXDAT or CLXCON —
**C-CX4's silence is real**. All three conventions are over genuine
silences, all three carry concrete hardware triggers, and all three
choose the reading that invents the fewest new meanings. This is §6.4
and §7.2 applied correctly.

**E8 — The reset-state `$0001` is correct, and I re-derived it from the
code rather than from attempt 2's probe.** `am_chipset_reset` sets
`diwstrt = diwstop = 0` (`:362-363`). `bpl_vertical_open` (`:3310-3317`)
computes `vstart = 0` and
`vstop = 0 | ((~(0 >> 15)) & 1) << 8 = 256`, so `vertical_open` is true
for `vpos` 0–255. `den_tick` (`:6747-6748`) computes `hstart = 0`,
`hstop = 0 + 256 = 256`, and `p = 2*hpos + (q>=2)` (`:6875`), so every
period of reset's own twenty colour clocks (`hpos` 1–20, `p ≤ 41`) is
in-window. With `clxcon = 0` no plane is enabled, both playfield
predicates are vacuously true, and bit 0 sets. `test_timing_master_clock.c:890`
independently confirms the period count (80 emitted at reset, 880 after
100 NOP steps). **`clxdat == $0001` when `am_machine_reset` returns**,
and stays `$0001` with no sprite armed. D1's, the Consequences' and
obligation 9(ii)'s statements are all exactly right, and the Release
Document's "which is the RESET state, so an unprogrammed machine reads
CLXDAT = $0001 from reset onward" is right too.

**E9 — D1's field-placement rule is correct and load-bearing.**
`test_timing_master_clock.c:885-886` really does
`memcmp(&chipset_before, &m.chipset, offsetof(am_chipset_t, den_hist))`,
and `den_hist` really is the first Denise field, so two scalars declared
after it are outside the compared prefix by construction. The two
`sizeof(am_machine_t)` sites are exactly the two D1 names —
`src/hal/rpi4/main.c:91` (`_Static_assert(… == 1318984u)`) and
`src/hal/rpi4/mmu.h:22` (prose) — and 1,318,984 is today's figure at
both. "The struct figure is the COMPILER's" is the right discipline.

**E10 — The Copper mechanism is stated correctly.** `cop_move_allowed`
(`:3601-3611`) returns 0 for every offset below `$0040`
unconditionally, gates `$0040`–`$007E` on CDANG, and returns 1 at or
above `$0080`. `$00E` is unreachable whatever its class; `$098` is
reachable without CDANG. D2 and obligation 6 name the offset gate as the
mechanism and keep node0060's `*` as the source fact it reproduces —
which is the correct separation.

**E11 — The READ_EFFECT route is right and `am_memory.c` genuinely needs
no code change.** `custom_reg_for_cycle` rejects writes to a READ_EFFECT
offset (`:375-389`); `custom_read_word` routes reads to the non-const
`am_chipset_custom_read_effect` (`:439-465`) through an already-non-const
`memory->chipset`, leaving `am_chipset_custom_read`'s const contract
intact. The dispatch is class-driven and select-agnostic, so a second
member costs zero code there. D5's "two comment blocks" are the right
two. And ADR-0031's **Decision 6** is indeed the registers decision that
created the class ("6. **Registers:** 7 selects join the ONE decode
table…"), while Decision 9 is "Deferred, named" — **attempt 1's C1 is
closed and correct.**

**E12 — C6's precision is right and matters.** `den_tick`'s locals
`code` and `present` are the values later stored into `den_code`/
`den_spr` (`:6933-6937`); `code` is set to 0 outside the window by the
code itself (`:6876-6881`), which is what makes D3 step 1's structural
argument true rather than asserted; `den_sprites` fills `*out_present`
on every period, window or border alike, and before the priority
resolver, so presence is pre-priority and window-independent exactly as
ADR-0038 D5/C-DS4 promised. Placing `den_collide` immediately after
`den_sprites` is the only placement with both values in hand. The two
line buffers keep their §21.3 publication role and gain no in-machine
reader. The `attempt 2 C7` clause about the bound guard is correct: the
stores at `:6933` sit inside `if (den_units < AM_CHIPSET_DEN_LINE_PERIODS)`,
the declared-unreachable guard.

**E13 — D4's register-row accounting is accurate against the live
register, which I read rather than took on trust.** C-DS4's row
(`CUSTOM_CHIPSET_MILESTONE_STATE.md:471`) carries the trigger "R0429's
Gate 0 decides the window question for collision" — so answering it and
**re-rowing** the convention with a hardware trigger, rather than
closing it, is right (attempt 2's C3, closed). The "F-SP11 after R0428"
row (`:479`) carries trigger "R0429" — closing it is right. And the
idiom D4 quotes for the two standing facts is verbatim the register's
own, already used at `:455` for R0427's twin ("trigger: none — a
standing fact any future whole-chipset memcmp across time must respect;
owner: the milestone release flow"). **Attempt 2's C3 and C4 are both
closed**, and the result satisfies this repository's standing rule that
every disclosed residual carries an owner and a concrete reopening
trigger.

**E14 — C-CX1 is now argued the same way in all three places.** D3 step
1, the Alternatives bullet and the record's F-CX6(a) now all rest on the
same grounds — node015B's "on the screen" qualifies its *display*
sentence and its collision sentence carries no window qualifier; the
playfield operands are structurally absent in the border; node006F is
about display, not detection; the narrower rule is chosen with a
hardware trigger. **Attempt 2's C1 is closed**, including the record
correction it asked for.

**E15 — The three-comment disambiguation is right.** There are exactly
three `A select this entry point does not own` comments in
`am_chipset.c`: `:2615` (the strobe default), `:2643` (the read-effect
guard — the one D5 edits), `:3120` (the beam read's default). Naming it
by function is unambiguous. **Attempt 2's C6 is closed.**

**E16 — `tests/check_denise_structure.sh` extends cleanly.** Its engine
order check greps only `spr_tick|den_tick|blt_tick`, so a new static
helper cannot perturb it; its reset-line check is a literal field list
that takes two more names. The D5 bound is coherent with the script as
it stands.

---

## Verification of attempt 2's blockers and conditions, item by item

Run at HEAD `8f57918` (the HEAD D5 names) in a detached worktree, with
D5's own command:

```
LC_ALL=C /bin/grep -rn -a -i -E "clxcon|clxdat|collision|R0429|READ_EFFECT" \
    src include tests tools docs/adr
```

**378 hits — the ADR's figure, reproduced.** 84 in `docs/adr/0039`
(exactly the ADR's own; the record contributes 0, because
`releases/` is not in the swept path list — see C7). The named
false-positive family sums to **exactly 168**: `am_cpu.h` 101,
`am_cpu.c` 2, the `test_cpu_*` suites 55, `test_chipset_slot_grid.c` 3,
`am_bus.h` 1, `test_machine_skeleton.c` 1, ADR-0015 3, ADR-0018 2.
378 − 84 − 168 = **126**, the ADR's own remainder. The arithmetic is
sound and the family is correctly bounded — I read a sample from each
member file and every one is the opcode/dispatch sense of "collision".

| attempt 2 item | status |
|---|---|
| **B1(a)** phantom quote replaced | **CLOSED.** D5 now quotes `am_chipset.c:2486-2488` verbatim ("$098 CLXCON and $00E CLXDAT are COLLISION, which is R0429's (ADR-0037 D9), so they keep the placeholder for one more release and not for ever") — I diffed it character by character against the file. |
| **B1(b)** `test_ports.c` | **CLOSED.** Both hits (`:107`, `:112`) are now in the "left as written, with the reason" bucket, with the correct reason (scoped to `$016`; "not ours" = not a port register). |
| **B1(c)** ADR-0028 C-13 | **CLOSED.** `:360` and the ratified ADR-0033/R0418 amendment block's `:389` are both named and dispositioned as rule text whose example list is now entirely historical, with the rule itself preserved. Annotating in place rather than rewriting a ratified block is the right instrument (§11.1). |
| **B1(d)** ADR-0032 `:228`, ADR-0033 `:506`/`:538`, ADR-0037 `:123`, `test_disk_dma.c:579` | **CLOSED**, all four named with reasons I checked and agree with. |
| **B1(e)** two approximate quotations | **CLOSED.** The `den_code` doc line is now quoted as "is what R0429's collisions read" (matches `am_chipset.h:2188`), and the `test_sprite_dma.c` header sentence is flagged "line-wrapped" and matches `:55-56` on reflow. |
| **B1(f)** name the family / drop "exhaustive" | **PARTLY CLOSED.** The family is named with its count. "bounds exhaustive" still opens D5 — see C8. |
| **B2(a)** the sprite suite goes RED | **CLOSED.** D5 now says red, with the right reason (the timed bus cycle ticks Denise before the value is produced — I confirmed the ordering myself at `am_memory.c:996-1001`: `bus_cycle` runs, *then* `path_word_read`). |
| **B2(b)** the playfield block needs TWO edits | **CLOSED.** Both `:2218-2222` and `:2223-2229` are named, including the `bus_write16(REG_CLXCON, $FFFF)` conjunct that becomes a real write. |
| **B2(c)** clearing reads in the oracles | **CLOSED FOR 1, 2, 3, 7 — NOT FOR 4** (C2 is not the issue; see **C1** below). Obligation 1's positive half is also correctly restated as "any in-window period", not "any displayed pixel". |
| **C1** Alternatives + record F-CX6(a) | **CLOSED** (E14). |
| **C2** DENISEID qualification | **CLOSED** (E3). |
| **C3** re-row C-DS4 | **CLOSED** (E13). |
| **C4** owner/trigger for the two standing facts | **CLOSED** (E13). |
| **C5** Release Document's stale "D8" | **CLOSED** — `:49-50` now reads "ADR-0039 D5 … (three suites, four assertions/sentences)". |
| **C6** three "A select" comments | **CLOSED** (E15). |
| **C7** D1's "identical" clause | **CLOSED** — the bound-guard qualification is present and correct (E12). |

**Attempt 1's closures spot-checked and still holding:** C1 (ADR-0031 is
Decision 6 — E11), C3 (C-CX7 is a rowed convention), C4 (C-CX6 is a
rowed convention in R0427's C-DN3 family), C5 (the Copper offset gate —
E10), C6 (period values, not buffers — E12), C8 (the figure sentence —
E2), C9 (both `sizeof` sites — E9), C10 (register rows — E13).

---

## Blockers

**None.** Every remaining item is a single named edit at a named line,
verifiable by inspection without a further blind review. C1–C3 are what
a blocker would have been had they been architectural, had they needed
fresh research, or had they been able to hide from an inspecting reader.

---

## Conditions (apply before ratification)

### C1 — Gate 4 obligation 4 is still unsatisfiable: the `$0001` propagation closed four oracles and missed this one

Obligation 4 reads: *"two consecutive bus reads of `$DFF00E` — the
second returns 0."* On any machine where the continuous rule holds, the
second read does **not** return 0. Every bus read runs `bus_cycle`
before `path_word_read` produces the value (`am_memory.c:996-1001`), so
the second read advances Denise by its own colour clocks; with the reset
window open and CLXCON = 0, bit 0 re-sets during those clocks and the
second read returns `$0001`. This is precisely the defect attempt 2's
B2(c) identified and closed for obligations 1, 2, 3 and 7 — the same
sentence, one obligation further down, left uncorrected.

**Remediation (bounded):** state the CLXCON programming under which the
oracle is meaningful, e.g. *"with CLXCON programmed so at least one
playfield is ABSENT (ENBP1 set, MVBP1 = 1, no plane-1 bits, no sprite
armed) — which is what suppresses the continuous bit — two consecutive
bus reads: the second returns 0."* Then keep the existing "bits set
again after further pixels" half, which is correct.

**And extend the same sweep one line further:** obligation 8's hires
oracle ("the bit set where any of the sprite pixel's two periods
matches") measures a *position*, so it needs the bracketing clearing
reads obligation 2 was given, or it measures accumulation. One clause.

### C2 — C-CX3 resolves a race the model cannot express; the real convention is the granularity, and it is not recorded

C-CX3 reads: *"a CPU read clears at its cycle; a later overlap in the
same colour clock sets bits after the clear"*, and D3 glosses it "the
read lands between ticks, as every CPU access does."

`den_tick` evaluates all four hires periods of a colour clock inside one
call, in a single `for (q = 0; q < 4; q++)` loop (`am_chipset.c:6751-6941`),
and a CPU access is ordered *after* the whole tick (`bus_cycle` then
`path_word_read`). **There is therefore no such thing as "a later
overlap in the same colour clock" in this model** — the clause describes
a scenario the architecture forecloses, which is exactly the sort of
sentence §7.2 exists to prevent.

The real modelling choice is one level up and is worth recording,
because it is a disclosed divergence from the hardware: **real Denise
sets collision bits per pixel and a CPU read falls at a specific pixel;
this model quantises the collision/read ordering to the colour clock,
because `den_tick` is atomic per colour clock (ADR-0013's machine step,
ADR-0037 D3's four-periods-per-CCK loop).** Software that reads CLXDAT
mid-line therefore sees the bits as of the end of the last completed
colour clock, never mid-clock.

**Remediation (bounded):** restate C-CX3 in D3, D4 and the record's
F-CX6(c) as the granularity convention it actually is, with its own
hardware trigger (a trace showing a CLXDAT read landing between two
pixel positions of one colour clock). The *behaviour* does not change;
only the recorded reason does, and the reason is currently a race that
cannot happen.

### C3 — Two live claims R0429 falsifies are still undispositioned, and both were missed for the same methodological reason

The sweep's term list has no `DSKBYTR`, no `read and clear`, no `side
effect` token, so a claim about the READ_EFFECT class phrased in those
words is invisible to it. Two such claims exist, one of them in the very
function D2 extends:

**(a) `src/machine/am_chipset.c:2624-2630`** — the header of
`am_chipset_custom_read_effect` itself:

```
 * R0416 (ADR-0031 Decision 6) - THE READ WITH A SIDE EFFECT, DSKBYTR
 * $01A, the FIRST register in this model with both a readable value and
 * a documented read effect. am_chipset.h carries the class's own
 * argument; what follows is node0193's Table 8-7, field by field, and
 * nothing else.
```

After D2's edit, what follows is **not** "node0193's Table 8-7, field by
field, and nothing else" — a CLXDAT read-and-clear case follows too, and
the function stops being DSKBYTR's and becomes the class's. D5 names the
*guard* comment inside this function (`:2643`) and does not name its
header. Under D5's own "bounds exhaustive", a Gate 3 implementer either
leaves a false comment or exceeds bounds.

**(b) `tests/machine/test_denise_sprites.c:84-86`** — the R0428 suite's
own "WHAT IS DELIBERATELY NOT ASSERTED" entry:

```
 *   - COLLISION. CLXCON $098 and CLXDAT $00E stay on the window's
 *     placeholder; R0429 reads den_spr and den_code (ADR-0038 D7).
 *     This suite asserts that the placeholder is still there.
```

All three clauses are falsified: the placeholder is gone; `R0429 reads
den_spr` is the very claim C6 corrects everywhere else (it reads the
period's local `present`); and "this suite asserts that the placeholder
is still there" stops being true the moment D5's own edit turns
`:2409-2412` positive. This is not dated history the way `am_chipset.h`'s
release chronicle is (whose "left as written" disposition I accept, on
ADR-0038 `:346`'s explicit precedent) — it is a live description of what
the file does, invalidated by this release's own edit to that file.

**(c) A third, smaller:** `tests/machine/test_denise_playfield.c:72-74`,
the same suite-header idiom — "ANY SPRITE PIXEL, PRIORITY OR COLLISION.
R0428 and R0429 (ADR-0037 D9)" — while D5's edit makes group 12 assert a
positive collision *decode*. One clause.

**Remediation (bounded, and the methodological half matters more than
the three edits):**
1. Add (a), (b) and (c) to D5's edited-sites list, with their text.
2. Add to obligation 9(iv)'s count: `test_denise_sprites.c` is edited in
   **one assertion and one header entry**, `test_denise_playfield.c` in
   **two assertions and one header entry**.
3. **Extend the recorded sweep command** — the one D5 instructs Gate 3
   to re-run — to
   `clxcon|clxdat|collision|R0429|READ_EFFECT|DSKBYTR|read.and.clear|side.effect`,
   and add one standing rule to D5 in the R0428-lesson's own shape:
   *every function whose body this release edits has its own header
   comment re-read, whether or not the sweep matched it.* Attempt 2's
   own closing finding was that the remediation "closed the instances
   attempt 1 cited and not the classes it described"; this is the change
   that closes the class.

### C4 — `am_chipset.c:2356`'s disposition rests on a truncated quote, and the claim is not in fact falsified

D5 disposes: *the DSKBYTR row comment "the table's first READ_EFFECT
row — the only" → "the first of two"*. The comment's actual sentence
(`:2356-2358`) is:

```
 * $01A DSKBYTR is the table's first READ_EFFECT row - the only
 * class in this enumeration that answers a read AND changes the
 * chip while doing it.
```

"the only" attaches to **class**, not to **row**. The sentence remains
true after R0429 in both halves: DSKBYTR is still the table's first
READ_EFFECT row *in table order* (CLXDAT's row joins the Denise block,
below it), and READ_EFFECT is still the only class that answers a read
and changes the chip. The prescribed edit is therefore an edit to a true
statement, made on a reading the full sentence does not support, and
"the first of two" risks losing the class clause.

**Remediation:** quote the sentence in full; disposition it as **true as
written**, with one optional clarifying insertion — "the table's first
READ_EFFECT row *in table order* (CLXDAT $00E joins at R0429, lower in
the table though lower in address)" — and keep the class clause intact.

### C5 — "reworded to name the class's two members" must not damage the true "first register" claims

Four sites state that DSKBYTR is the **first** register in this model
with both a readable value and a read side effect: `am_memory.c:446-447`,
`am_chipset.h:408-409`, `test_disk_dma.c:33-35` and `:1009-1010`. Every
one stays true for ever. D5's blanket instruction for `am_memory.c`
("its two comment blocks describe the route as DSKBYTR's alone —
reworded to name the class's two members") could reasonably be read as
licence to convert "first" into "one of two", which would erase a true
historical fact and replace it with a weaker one.

**Remediation:** one clause in D5 — *the "first register in this model
with both" claims stay as written; what is reworded is only the
description of the ROUTE and of the class's membership.* And add
`am_chipset.h:408-409` to the swept list as "left as written, still
true" so a Gate 3 reader meeting it has an instruction.

### C6 — The Gate 0 record does not show the A-iv-ter method behind its silences

`docs/guides/GATE0_RESEARCH_PROTOCOL.md` A-iv-ter requires that before a
phrase is asserted ABSENT from a hard-wrapped document, newlines are
flattened first — the rule installed after R0416's B-14, when a phrase
survived three consecutive line-based review greps by straddling a break.
F-CX6 asserts four absences and C-CX7 asserts a fifth ("no source
relates ATT to collision"). The record states the conclusions and not
the method.

I ran the flattened check myself and **all the absences hold** (E7), so
this is a recording condition, not a research defect: add one line to
the record's A-v/F-CX6 area naming the flattened-corpus method and its
result (the only attach/collision and window/collision co-occurrences in
745 flattened nodes are two index nodes; no reset/power-up statement
occurs anywhere near CLXCON or CLXDAT).

### C7 — Residual undispositioned hits, and one arithmetic phrase

None of these is a live claim; each costs a clause, and D5's own promise
("the remaining 126 dispositioned here") is what makes them owed:

- **A second false-positive family is unnamed.** `docs/adr/0026-bitplane-dma.md`
  `:306`, `:335`, `:467` use "collision" in F-BP6's sense — the
  BPLCON1-scroll / sprite-7 **DMA-slot** collision, nothing to do with
  CLXDAT. D5 names the 168-hit CPU/dispatch family and not this one;
  name it too, with its three hits, so a future re-run of the command
  can dismiss it at a glance.
- **`docs/adr/0028-sprite-dma.md` `:74`, `:259-261`, `:411`** — F-SP11's
  original list and two forward pointers, all dated, all made accurate
  by the D6 annotation D5 already prescribes. One clause: "covered by
  the D6 annotation; dated forward references, left as written."
- **`docs/adr/0037-denise-playfield.md` `:58`, `:67`, `:89-90`, `:186`,
  `:385`, `:407`, `:436-447`** — Amends, Ground truth, Context and the
  D4/D5 discussion. Same disposition.
- **`src/machine/am_chipset.c:2381`** (SERDATR "deliberately NOT the
  READ_EFFECT class its neighbour DSKBYTR two addresses away belongs
  to") and **`:6538`** (node0157's grouping sentence quoted inside
  `den_sprites`) — both true for ever; D5 dispositions ADR-0032's
  identical class-membership statement but not this code twin.
- **The arithmetic phrase.** D5 says "84 in this ADR **and its record**".
  The record lives under `releases/`, which is not in the swept path
  list, so it contributes 0 and 84 is the ADR alone. Either say "84 in
  this ADR" or add `releases/` to the path list. (I checked
  `CUSTOM_CHIPSET_MILESTONE_STATE.md` separately: its 22 hits are the
  C-DS4 and F-SP11 rows D4 already handles, plus ledger history. D4 is
  the right owner for those; say so in D5, so the omission of the live
  register from the swept paths is a decision and not a gap.)

### C8 — Drop "bounds exhaustive"

D5 still opens *"Gate 3 (Opus, `gate-new-mechanism-implementation`),
bounds exhaustive:"*. The sweep bullet at the end of the same list
already says the honest thing ("Complete as of that HEAD, not
'exhaustive' for ever"). With C3 and C7 outstanding the heading is not
earned, and it is the heading a Gate 3 implementer reads first. Replace
it with "bounds, complete as of HEAD `<sha>` and re-derived at Gate 3".

### C9 — The Release Document contradicts obligation 1

`R0429_Denise_Collisions.md:56` says bit 0 "sets on **every displayed
pixel** ('continuous')". Obligation 1 says, correctly and explicitly,
that the rule is *"any in-window period", not "any displayed pixel"* —
BPU = 0 sets it too, and that is what makes the reset fact true. Correct
the Release Document's sentence to match. (This is attempt 2's B2(c)
propagated into the ADR but not into the Release Document.)

### C10 — Name the per-playfield vacuous-truth generalization as a derivation

D3 step 2 writes *"vacuously TRUE with no odd plane enabled ('collisions
will be continuous')"*, attaching node0025's quotation to the
**per-playfield** case. node0025 and node015D both speak only of the
case where **all** bitplanes are disabled. The per-playfield reading —
CLXCON = ENBP1 alone leaves PF2 vacuously present, so bits 5–8 fire
wherever a sprite is — is a *derivation* from node0026's "Playfield 1 is
all odd-numbered **enabled** bitplanes" plus the AND structure, not a
corpus statement. I believe the derivation is right and I would not
change the behaviour; but under §6.4/§7.2 it should be labelled, exactly
as C-CX6 was labelled after attempt 1's C4 made the same objection about
BPU.

**Remediation:** either one clause in D3 step 2 ("the per-playfield
vacuous case is derived from node0026's 'all odd-numbered *enabled*
bitplanes' plus the AND; the corpus states only the all-disabled case"),
or a convention row C-CX8 with the trigger "a hardware capture with one
playfield's planes enabled and the other's all disabled".

### C11 — One clause distinguishing C-CX1 from Annex A.1's forbidden rectangle test

Annex A.1's condition 1 — the condition this release discharges — says
in terms: *"Approximations (bounding boxes or any rectangle test) are a
fidelity violation."* C-CX1 makes collision depend on a rectangle (the
display window) in addition to bit overlap. The two are not in conflict
(A.1 forbids replacing the bit test with a rectangle test; C-CX1 gates a
bit-exact test), but a future reader auditing the discharge will meet
"rectangle" in both documents and should not have to reconstruct the
distinction. One clause in D5's A.1 disposition or in D3 step 1.

---

## Observations (no action required)

**O1 — Two identical sentences, two different dispositions, and the
asymmetry is defensible.** "The corpus's only 'read and clear' is CLXDAT
$00E, which is not ours" exists verbatim at `am_chipset.c:2403` and
`test_ports.c:107`. D5 date-stamps the first ("R0418 … (claimed at
R0429)") and leaves the second as written. I agree with both, for the
reason D5 does not state: the code comment sits in the decode table two
screens above where CLXDAT's own row will now appear, where a reader
would be actively misled; the test comment sits beside a `CHECK` scoped
to `$016`, where nothing misleads. Worth half a clause if the ADR is
being edited anyway.

**O2 — The evaluation is correctly pre-priority, by construction.**
`den_sprites` writes `*out_present` before the resolver, so a sprite
hidden behind a playfield still collides — which is what node015B's
"attempt to overlap" requires, as against "is displayed". D3 step 2 says
so and the code makes it true without a flag.

**O3 — C-CX1 has a practical argument the ADR does not use, and I do not
think it should.** Sprites parked off the display are the classic
false-positive source for a window-independent rule; but a parked sprite
with no DMA data has code 0 and is not present anyway, so the argument
is weaker than it looks. The ADR's structural argument plus a hardware
trigger is the honest basis, and it is the one it uses.

**O4 — §15.7 exposure, inherited not created.** Any bus read of
`$DFF00E` clears the register — a future trace instrument included.
That is DSKBYTR's existing exposure; the const `am_chipset_custom_read`
path remains the ownership-respecting way to inspect. D2 states it.

**O5 — `CLAUDE.md`'s effort claim remains untrue of the files** (see the
header). Eighth consecutive review to record it; still Francesco's to
fix or retire.

**O6 — An inherited inaccuracy, re-confirmed, still not R0429's.**
`src/machine/am_chipset.c:2368` states *"$DFF07C is NOT here and its
absence is the source's: node0060 lists nothing at that offset."*
node0060 does list it: `DENISEID ~07C R D( E )`. Attempt 2 raised this
as its O1; I confirm it independently and agree it is outside R0429's
blast radius. `am_chipset.h:560-564` and ADR-0033 D8 both treat DENISEID
as present in node0060's column, so the repository still disagrees with
itself. It belongs in the live register as an open erratum with an
owner, whoever ends up owning it.

---

## Boundaries touched, and how

- **§14.2 Layer Responsibility** — touched, respected. The new state and
  the new evaluation live entirely in the chipset layer. Memory gains no
  new path: its READ_EFFECT dispatch is class-driven and select-agnostic
  (`am_memory.c:439-465`), which I verified rather than assumed. The HAL
  gains only a compiler-produced constant.
- **§14.3 No Leakage** — touched, respected, and this release is the
  point of it. Collision is computed in the authoritative machine
  domain, as Exec §18.3 and Annex A.1 condition 1 require, so no
  presentation-side computation can feed back into machine history. This
  is the first release where ADR-0037 D5's option (b) has anything to
  carry.
- **§14.4 HAL boundaries** — not touched. `main.c` and `mmu.h` change
  only by the `sizeof` figure, which is the compiler's.
- **§15.6 State Ownership** — touched, respected. `clxcon` and `clxdat`
  are chipset-owned; `clxcon` has one writer (the CLXCON write case),
  `clxdat` has exactly two (`den_collide` and the read-effect path),
  declared in obligation 10 and pinned structurally. The field-placement
  rule (after `den_hist`) is correct and load-bearing (E9).
- **§15.7 State Visibility** — touched (O4): the observable is
  destructive by the hardware's own design; the const path is preserved
  as the way to inspect without consuming.
- **§16.2 Component Isolation** — respected: one static helper, one call
  site, asserted structurally; `den_sprites`, `den_colour`, `bpl_tick`,
  `spr_tick`, `blt_tick` and the accessor untouched. The one isolation
  question this release actually raises is C3(a): a Denise register
  joining a function whose header still declares itself the disk
  controller's. The *code* placement is right (the entry point belongs
  to the class, not to a register); the *comment* has not caught up.
- **§16.3 No Hidden Coupling** — the sensitive one, and why C3 matters
  beyond tidiness. The forward coupling is explicit and traceable
  (`den_collide` reads two named locals and `clxcon`, writes `clxdat`).
  What would be hidden is the reverse: frozen suites whose assertions
  this release silently changes the meaning of. The two live assertions
  are now correctly described (attempt 2's B2, closed); the two suite
  *headers* that describe those assertions are not (C3(b), C3(c)).
- **§19.3 / §21.3** — respected. Video state originates in the recreated
  Denise; the Display Representation is unchanged and gains no fourth
  buffer, and D1's refusal to add one is right.
- **§6.5 Smallest Correct Change** — respected in the mechanism (two
  scalars, two decode rows, one helper, one guard widened) and at risk
  only in the remediation: C3–C5's edits must stay confined to the
  falsified or clarified claims and must not become a comment refactor.
- **§7.3 Priority Order** — correctly applied, and visibly so.
  Historical fidelity drives every choice (the vacuous AND, the planar
  rather than colour code, mode independence, pre-priority evaluation,
  the per-hires-period rate). Architectural correctness decides the
  field placement and the class routing. The one performance question —
  no early-out on the continuous path — is decided *for* fidelity and
  recorded in the Consequences and in the live register so nobody
  optimises it away later. Development convenience never appears.
- **§7.5 ADR necessity** — met; see "What is genuinely new".
- **§11.1 Authority order** — respected. Nothing asks code to override
  an approved specification; the ratified ADRs, including the block
  Francesco ratified in writing at R0418, are annotated in place and
  never rewritten.

---

## Scope and specification: does anything go backward?

**Gate 0 — no.** The record's sweep reproduces exactly from my own parse
(E1), its quotations are verbatim (E2), its figure sentence is accurate
(E2), its silences survive the protocol's own flattening discipline
(E7), and its conventions are correctly split between sourced (C-CX5)
and conventional. C6 asks it to *show* a method it evidently used; C10
asks one clause of D3's to be relabelled. Neither is new research and
neither reopens Gate 0.

**Gate 1 — no change of scope.** Every condition is a repair to ADR-0039
(C1–C8, C10, C11) or to one sentence of the Release Document (C9). None
changes what the release does, none touches D1–D4's mechanism, and none
requires anything the Gate 0 record does not already contain. The
Release Document's Scope, Exclusions and Constraints are correct as they
stand apart from C9's sentence.

**Gate 3 — one note for whoever runs it,** since the Machine Timing
override's scope boundary (`CLAUDE.md`) requires each escalated
release's own Gate 2 to decide Gate 3's model explicitly rather than
inherit it: Gate 0's dependency analysis assigned **Opus** to Gates 2
and 3, D5 records it, and I concur — the mechanism is small but it
lands inside three frozen suites and one ratified access class, which is
where the last two releases' Gate 3 departures came from. No Fable
escalation is warranted; nothing here needs primary-source
investigation beyond what Gate 0 already did.

---

## Verdict

**PASS WITH CONDITIONS.** No blockers. Eleven conditions, C1–C11; C1
(an unsatisfiable Gate 4 oracle), C2 (a convention that resolves an
impossible race) and C3 (two undispositioned falsified claims, and the
method change that closes their class) are the ones that must not be
deferred.

The architecture is ratifiable. D1–D4 are correct in every particular I
could check against the corpus and against the code, and — unlike the
two prior attempts — the ring around them is now mostly right too: the
sweep is real and its arithmetic reproduces, the frozen suites are
described accurately, the `$0001` fact is propagated to the places that
matter, the register rows are correct against the live register I read
myself, and C-CX1 is argued one way in all three documents. The residue
is eleven textual repairs, each at a line I have named, each verifiable
by inspection.

**Why this is not a third FAIL.** Attempt 1 blocked because the site
list was enumerated rather than swept; attempt 2 blocked because the
sweep was real but incomplete and because four oracles could not pass
and two frozen suites were described backwards — in both cases Gate 3
would have taken a red build it was told to expect green. That is no
longer true. What remains cannot derail Gate 3: it would leave two false
comments (which Gate 3's own re-run of the extended command in C3 will
now catch) and one oracle Gate 4 would discover in an afternoon. A
fourth blind review would find no more than a careful reading of C1–C11
against the ADR will.

**Re-attempt criterion:** none. I do not recommend a fourth blind Gate 2
attempt. C1–C11 should be applied and verified by inspection against the
line references above.

**This is a recommendation for Francesco, not a gate-pass.** Approval of
ADR-0039 and of R0429's passage past Gate 2 rests with him alone
(Manifest §6.3 and *Human and AI Collaboration*; Roadmap §3). My
recommendation is that ADR-0039 is ratifiable once C1–C11 are applied,
and that C1, C2 and C3 be applied before the ADR is put in front of him
rather than after — C1 because a Gate 4 oracle that cannot pass is a
promise the release cannot keep, C2 because a convention that resolves
an impossible race is exactly the kind of unexamined sentence §7.2
exists to catch, and C3 because the sweep's term list, not its
enumeration, is what has now failed three times.
