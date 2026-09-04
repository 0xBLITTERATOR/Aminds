# R0429 — Gate 3 implementation notes (Denise, the collisions)

**Gate:** 3 — Acceptance Test Definition and Implementation, per the
Aminds Development Manifest v1.3 §5.1, §5.5, §6.5.
**Branch:** `release/r0429-denise-collisions`, four commits, **not
merged**.
**Authority followed:** Manifest → `R0429_Denise_Collisions.md` →
**ADR-0039, RATIFIED by Francesco 2026-09-04** → the acceptance tests →
the code (§11.1). The ADR is the specification; nothing below overrides
it, and where it could not be followed literally the departure is named
here.

**Model and effort, stated rather than assumed (§7.2).** Configured
model: the `gate-new-mechanism-implementation` subagent's own frontmatter
`model: opus` — the Gate Model Policy's rule-13 escalation for R0429,
decided once by Gate 0's dependency analysis. This repository's
`.claude/settings.json` carries a `permissions` block and **no model
pin**; the user-level `~/.claude/settings.json` carries `"model":
"opus"`. **Neither settings file contains an `effortLevel` key** — the
same finding R0427's and R0428's Gate 3 reported — so the effort
actually applied cannot be observed from inside the session and is
recorded as **unobserved** rather than claimed. No fallback was
observed.

**Authority boundary observed.** Host-testing layer only. **No
Bare-Metal Target Validation was performed or simulated** — that step is
Francesco's alone — and **the release is NOT declared frozen**: Gate 4
and Gate 5 remain separate, explicit steps for the orchestrating
session. This branch is not merged.

---

## 1. Order of work (§4.1, §5.1)

1. **Specification first**, before any implementation code:
   `releases/R0429_Denise_Collisions/specs/denise_collisions_implementation.md`
   (commit `1cf1594`). It restates ADR-0039 D1–D4 by D-number, adds only
   the code-level rendering, and marks **[READING]** the five places the
   ADR was silent and a choice had to be made to compile at all. Its §S-6
   defines the ten acceptance-test groups — one per D5 Gate 4 obligation
   1–10 — and names the Bare-Metal Target Validation this release will
   eventually need without performing it.
2. **Acceptance tests written next** (commit `d84735d`), against a
   surface that did not exist yet — `tests/machine/test_denise_collisions.c`
   plus `check_denise_structure.sh`'s three new checks, the CMake
   registration, and the three frozen-suite claim corrections D5 names.
   **That commit does not build on its own, deliberately**: it is what
   "define the acceptance tests before writing implementation code"
   means here, and the commit message says so (the R0428 precedent).
3. **Implementation** (commit `3c29a41`), inside D5's bounds, with the
   ADR annotations in the same commit.
4. **Mutation testing, the added assertion it produced, and these
   notes** (this commit).

---

## 2. What was implemented, decision by decision

| ADR-0039 | where it landed |
|---|---|
| **D1** state | `uint16_t clxcon; uint16_t clxdat;` in `am_chipset_t`, **immediately after `den_hist` and before `bplcon1`** — the position D1 makes a constraint. Two explicit reset lines in `am_chipset_reset`'s Denise block. `am_machine_t` **1,318,984 → 1,318,992**, the COMPILER's figure read off a failing build and written at both sites that carry it (`main.c`'s `_Static_assert`, `mmu.h`'s prose): the ADR predicted "4 bytes of payload" and it is exactly that; the eight is the struct's own 8-byte alignment, and the comment at the assert says so. |
| **D2** registers | two enumerators (`CLXCON` = 185, `CLXDAT` = 186), two decode rows in their own R0429 block, one direct-register write case (stored WHOLE — every bit of CLXCON is a field, so nothing is masked), and `am_chipset_custom_read_effect`'s DSKBYTR-only guard turned into a **two-case switch**: DSKBYTR first (falls through to R0416's composition, untouched), CLXDAT returning then clearing, `default` rejecting. The header gains the CLXCON shift/mask macros and CLXDAT's fifteen bit names, all of them used by `den_collide`. |
| **D3** the evaluation | `den_collide(chipset, code, present, in_window)` — one static helper, **one call site**, in `den_tick` immediately after `den_sprites` and before ADR-0037 D3's step 6. Window guard first (C-CX1); `cpf1`/`cpf2` as one loop over planes 1–6 with the parity of `i` choosing the accumulator, both starting TRUE (the vacuous rule, C-CX8); the pair OR under ENSP (C-CX7); the fifteen bits, ORed into `clxdat`. **Bit 15 is never set because there are fifteen ORs and no sixteenth** — no mask keeps it clear. |
| **D4** conventions | not code by themselves: each is named in the comment of the code that implements it AND in the message of the check that exercises it, so the test output carries C-CX1, C-CX2, C-CX3, C-CX4, C-CX6, C-CX7, C-CX8 by name. |
| **D5** bounds | see §3 and §4 below. |

`am_memory.c` **gained no code**, exactly as D5 predicted: its
READ_EFFECT dispatch is class-driven, so the class's second member cost
nothing but the two comment blocks that described the route as
DSKBYTR's alone. That the second member was free is now stated at the
dispatch, because it is the argument for having made a class in the
first place.

**Every claim site D5 sweeps is edited or left exactly as D5 says.** In
`am_chipset.c`: the R0427 "FIVE NEIGHBOURING OFFSETS" comment (now
three), the R0412 sprite-block comment, the R0418 port-rows comment
(dated), the DSKBYTR row's optional clarifier (the "only the class"
clause kept intact, per attempt 3's C4), the read-effect function
header, the read-effect guard's own comment (now the two-case
contract), `den_colour`'s header (present tense), `den_sprites`' STEP 2
body comment ("made by ADR-0039 D3"), and the Denise block header's
reads/writes sentences. In `am_chipset.h`: the "TWO MORE are absent"
sentence, the chip-column-rule paragraph, the READ_EFFECT class
comment, the `den_code` and `den_spr` doc lines (present tense with
C6's local-value precision), the accessor's `sprites` note, the
read-effect prototype's whole doc block, and a new R0429 chronicle
entry. **The four "the FIRST register in this model with both a
readable value and a read effect" statements stay AS WRITTEN** (they are
true for ever), and only the descriptions of the ROUTE and of the
class's MEMBERSHIP were reworded — attempt 3's C5, obeyed literally.
**The dated chronicle entries** (R0427's "There is still no sprite
pixel, no priority and no collision", R0428's "which R0429's collision
logic will read") **are left as written**, on ADR-0038's own chronicle
precedent, even though the second is now imprecise about *which* value
R0429 reads: the precise statement is made in the `den_spr` doc line
and in D1's own annotation, where a reader looking for it will be.

---

## 3. THE RE-RUN SWEEP, AND WHAT IT FOUND

D5 requires the recorded sweep to be **re-run at Gate 3 before the
edits** and any new hit dispositioned here. It was, at HEAD `4fe271c`,
with the command exactly as D5 prints it:

```
LC_ALL=C /bin/grep -rn -a -i -E "clxcon|clxdat|collision|R0429|READ_EFFECT|DSKBYTR|read.and.clear|side.effect" src include tests tools docs/adr
```

### D-1 — D5's own hit count does not describe the command printed beside it

**872 hits**, not the 378 D5 records. The cause is documentary, not
substantive: attempt 3's C3 WIDENED the command with
`READ_EFFECT|DSKBYTR|read.and.clear|side.effect`, and the "378" was
never re-taken. The pre-widening command returns **385** today — 378
plus the seven the ADR's own growth added to itself. Every site D5
lists exists at HEAD and was checked; no bound is wrong. **Gate 4 should
decide whether D5 gains a dated annotation carrying the re-run figure**,
because a count that does not match its own command will mislead the
next release that re-runs it.

### D-2 — a THIRD false-positive family, which D5 does not name

D5 names two families (the CPU/dispatch sense of "collision", 168 hits;
ADR-0026's three DMA-slot "collision" hits). The widened `side.effect`
term adds a third and much larger one: **the CPU ADDRESSING-MODE sense
of "side effect"** — `docs/adr/0019-side-effect-commits-before-access.md`
(whose entire subject it is), ADR-0017, ADR-0011,
`tools/vecquery_sideeffect.py`, and the same `test_cpu_*` suites the
first family already covers. **Dismissed as a family, with its reason:
an addressing mode's register auto-modify is not a register read
effect, and nothing in it can be falsified by a new READ_EFFECT
member.** This accounts for the bulk of the 487-hit difference.

### D-3 — residual hits outside D5's per-site list, each dispositioned, all LEFT AS WRITTEN

| site | why it is left as written |
|---|---|
| `include/aminds/am_memory.h:81` — "DEVICE WINDOWS MAY CARRY DOCUMENTED READ SIDE EFFECTS, and two of them were live from R0406" | the "two" are the CIA's ICR and TOD, counted at R0406 and true then and now; it is not a claim about the READ_EFFECT class |
| `docs/adr/0022-cia-8520-pair.md:428` and its ADR-0031 amendment block (":434-436", "gains a second citizen (DSKBYTR's cleared-on-read)") | dated 2026-08-28 amendment text describing what R0416 changed *at its own date*; it counts citizens of the DEVICE-WINDOW READ SIDE EFFECT notion, not the class's cardinality. Annotating it would exceed D5's named ADR targets, so it is recorded here instead |
| `docs/adr/0027-copper.md:93` — the strobe's "DECLARED side effect on the const read path" | true, and about the STROBE class |
| `src/machine/am_chipset.c:991` — DSKDATR's "IT IS A PLAIN READ. Unlike DSKBYTR one register away, this one changes nothing" | true; CLXDAT is not one register away from $008 either |
| `src/machine/am_chipset.c:1505`, `am_chipset.h:289` — SPRxCTL/DATA's "TWO SIDE EFFECTS" | the WRITE path; unrelated |
| `src/machine/am_chipset.c:4747` — "intreq2 is read and cleared FIRST" | an internal pipeline register, not a program-visible read |
| `am_chipset.h:2631`, `:3142`, `:2619` — the beam read and ADKCONR having "no side effect" | true and unaffected |
| `tests/machine/test_ports.c` | D5's own "left as written", re-checked: "not ours" is scoped to $016 and means "not a port register" — true for ever |

Plus the standing rule D5 installs — **every function whose body this
release edits has its own header comment re-read, whether or not the
sweep matched it** — was applied to all four:
`am_chipset_reset`, `am_chipset_custom_decode`,
`am_chipset_custom_write`, `am_chipset_custom_read_effect` and
`den_tick`, plus the Denise block header above them. It found one site
the sweep alone would have missed again: **the Denise block header's
"WHAT IT READS / WHAT IT WRITES" sentences**, which name every register
the block consumes and would have gone stale the moment `clxcon` joined
them. R0428 had to record that same site as a departure from ADR-0038's
"exhaustive" bounds; here it is *inside* the bounds, because D5 turned
the lesson into a rule. The note in that comment is updated to say so.

---

## 4. Renderings the ADR did not fix, and the choice made (§6.4)

Each had to be decided to produce compilable, testable code. In every
case the rendering with the **least invented state** was taken, and each
is carried in the specification, in a code comment, or in the assertion
that exercises it.

**R-1 — `den_collide`'s parameter list, and where the window guard
sits (spec §S-4.1).** D5 fixes the name, that it is `static`, its single
call site and its position after `den_sprites`. The signature
`(chipset, code, present, in_window)` is this Gate's: every parameter is
a value the period has already computed, so nothing is re-derived and no
buffer is read (D1's C6). **The window guard is INSIDE the helper**, not
at the call site, because D3 step 1 states C-CX1 as a rule of the
evaluation and the convention's argument belongs next to the code it
governs, in one place.

**R-2 — where the two fields SIT (spec §S-2).** D1 says only "inside the
Denise block, AFTER `den_hist`". They are placed *immediately* after it,
where the prefix-memcmp constraint is visible to a reader — putting them
at the end of the block would have satisfied the same constraint while
hiding its reason. It also packs with no padding, which is why the
struct grew by 8 and not 16.

**R-3 — the CLXDAT bit-name spelling.** D5 asks for "the CLXDAT bit
names" without fixing one. `PF1_SP01`/`SP23`/`SP45`/`SP67` and
`SP01_SP23` … `SP45_SP67` are the manual's own "sprite 0 (or 1)" written
short. All fifteen are used by `den_collide`, so none is decorative.

**R-4 — the decode rows' place in the switch.** A new commented R0429
block after R0427's thirty-four, which is the table's own idiom (one
commented block per release) and the natural place from which to
*correct* R0427's "five neighbours" comment rather than duplicate it.

**R-5 — HOW A CLEARING READ IS PERFORMED, and this is the one Gate 4
should look at hardest.** D5's obligations 2 and 8 require *"positions
bracketed by clearing reads so the period's own result is measured, not
accumulation"*. A bus read of `$DFF00E` runs its own `bus_cycle` before
the value is produced — it is several colour clocks long — so **it
cannot bracket one colour clock**; using it would measure a position
plus an access. The rendering:

* **every group opens with a BUS clearing read** of `$DFF00E`, so the
  READ_EFFECT route through `am_memory.c` is exercised in all ten
  groups;
* **obligation 4, which is ABOUT the read**, uses bus reads for both
  reads and for everything it asserts;
* **obligations 2 and 8 bracket each measured colour clock with the
  same read effect taken through `am_chipset_custom_read_effect`**,
  which costs no machine time — the read counterpart of the `chip_write`
  helper every timed chipset suite since R0410 uses, for the identical
  recorded reason.

This is a reading of D5's words, not a departure from them: it is the
only rendering under which obligation 2's own sentence is satisfiable.
It is stated in the suite header, in the affected assertions, and here.

**R-6 — "immediately after `am_machine_reset`" is exact, and matters.**
`am_machine_init` composes a machine WITHOUT running reset's twenty
colour clocks (`clxdat` = 0, `den_units` = 0); `am_machine_reset` runs
them (`clxdat` = `$0001`, `den_units` = 80). Obligation 9(ii) says
"reset" and is asserted on `am_machine_reset`. Any future restatement of
the `$0001` fact should say *reset*, not *init* — a machine that is
composed and never reset reads `$0000` until its first timed access.
(The frozen-suite correction in `test_denise_sprites.c` is unaffected:
its `bus_read16` is a timed access, so `$0001` has accumulated by the
time the read lands, which is what Gate 2 attempt 2's probe found.)

**No MC68000 behaviour was uncertain at any point.** This release
touches no CPU, no bus arbitration and no memory behaviour, so §6.4's
stop-and-flag rule was not triggered. Nothing was guessed against the
Authorized Technical Ground Truth: every fact used is one of F-CX1–F-CX6
or a named convention C-CX1–C-CX8.

---

## 5. Test-authoring bugs found and fixed — recorded, never silently corrected

**Four, of which two survived to a commit and were found by the first
run.**

1. **Three oracles forgot that a playfield with NO enabled plane is
   VACUOUSLY PRESENT** — which is C-CX8's own sentence, in the ADR I was
   implementing. Group 2's ENBP1/MVBP1 cases and group 8's hires case
   expected `$0003` (bits 0 and 1) where the machine correctly produced
   `$0023`: with no EVEN plane enabled, playfield 2 is present
   everywhere, so **bit 5 (PF2 to sprite pair 0) is set on every clock
   the sprite covers, pattern or no pattern**, and bit 0 follows bit 1.
   Three of the five first-run failures. The implementation was right and
   the test was wrong. Fixed by correcting the oracles *and* by making
   the vacuous playfield the explicit subject of those assertion
   messages, plus one new case (group 2's "bit 5 stands ALONE" with both
   playfields enabled) that isolates the even-plane bit from the vacuous
   one. **The lesson is worth carrying: the first thing my own test got
   wrong was the convention the ADR spends a paragraph on.**
2. **Obligation 9(ii) was asserted after `am_machine_init` instead of
   `am_machine_reset`** — see R-6. Two of the five first-run failures.
   Fixed; the check now performs the reset explicitly and its message
   says why.
3. **`park_the_copper` passed the machine pointer where the chipset
   pointer belonged** (`am_chipset_custom_strobe(m, …)`). A type error;
   found while re-reading the harness before the first build, so it never
   reached a commit.
4. **Group 2's "plane above BPU" loop carried a tautological
   comparison** (`got[j] != ((j < 9u && j >= 0u) ? got[j] : 0u)`) that
   asserted nothing at all. Found on re-reading, before the first build;
   it never reached a commit. It is recorded because a tautology inside a
   loop is exactly the kind of check that passes for ever and means
   nothing.

**No implementation defect was found by the suite.** That is a claim
that deserves suspicion rather than credit, which is what §6 is about.

---

## 6. Why a suite that found no implementation defect was not taken at face value

**Every load-bearing rule of the release was mutation-tested.** A
deliberately broken copy of `am_chipset.c` was built for each mutation,
the failing check counts recorded, and the source restored and verified
byte-identical afterwards (`md5sum` before and after: `796d7e90…`, equal).

| mutation | suite checks failing | structural checks failing |
|---|---|---|
| the vacuous rule denied (`cpf1`/`cpf2` start FALSE) | 17 | 0 |
| bit 15 set whenever any bit is | 16 | 0 |
| MVBP polarity inverted | 14 | 0 |
| `clxdat` ASSIGNED, not ORed (C-CX2 denied) | 11 | 0 |
| the pair is an AND, not an OR | 9 | 0 |
| odd/even playfields swapped | 7 | 0 |
| PF1 and PF2 sprite bits exchanged | 7 | 0 |
| the read clears BEFORE reporting | 2 | 0 |
| pair bits 9 and 12 exchanged | 2 | 0 |
| CLXCON masked to twelve bits at the write | 2 | 0 |
| disabled planes are NOT skipped | 2 | 0 |
| the window guard removed (C-CX1 denied) | 2 | 0 |
| ENSP ignored — the odd sprite always joins | 1 | 0 |
| **structural:** a missing reset line | 0 | 1 |
| **structural:** `den_collide` called BEFORE `den_sprites` | 0 | 1 |
| **structural:** a second `den_collide` call site | 0 | 1 |

**All sixteen were caught, and two results are worth reading rather than
counting.**

* **"Disabled planes are NOT skipped" failed only ONE check on the first
  pass**, because every CLXCON the suite programmed happened to leave the
  disabled planes' match values at 0 against an all-zero code — where
  consulting them changes nothing. **A new assertion was added** (group
  1: all six MVBP bits set with NO plane enabled → bit 0 still sets;
  then plane 1 enabled against the same match values → nothing sets),
  which is node0025's *"regardless of the match values"* clause tested
  literally, and the mutation now fails two. The suite grew from 90 to
  95 checks because of this and because of §5's item 1.
* **The missing reset line is invisible to the suite and visible only to
  the structural check**, because reset's own twenty colour clocks put
  bit 0 back into `clxdat` whatever the reset line does. That is
  precisely why check (13) exists, and it is the clearest demonstration
  in this release of why a structural check is not a redundant
  behavioural one.

---

## 7. What `verify` actually says

```
cmake --build build && cmake --build build --target verify
VERIFY_EXIT = 0
28,096 [PASS]      0 [FAIL]
156 suite/step invocations
```

* **Baseline measured, not assumed.** `main` at `4fe271c` was built and
  its own `verify` run recorded BEFORE any edit: **27,997 [PASS], 0
  [FAIL], 155 invocations.** The delta is **+99 checks and +1
  invocation**, and it accounts for itself exactly:
  * `test_denise_collisions`: **95 checks, all PASS**, ten groups, 25 of
    them flagship (`***`) assertions;
  * `tests/check_denise_structure.sh`: **14 checks, all PASS** —
    R0427/R0428's eleven, untouched, plus R0429's three;
  * `test_denise_playfield.c`: **154 → 155**, the one check D5's claim
    correction splits in two (three ECS neighbours; the positive
    `$098`/`$00E` decode);
  * `test_denise_sprites.c`: **182 → 182**, one assertion replaced by
    one;
  * **no other suite's check count moved.**
* **The RPi4 freestanding syntax check ran** and the updated
  `_Static_assert(sizeof(am_machine_t) == 1318992u)` holds.
* **`tests/check_blitter_structure.sh` is unchanged and still green.**
* Every pre-R0429 suite is green. The only pre-R0429 files touched are
  `am_chipset.c`, `am_chipset.h`, `am_memory.c`, `main.c`, `mmu.h`,
  `check_denise_structure.sh`, `CMakeLists.txt` and the three witness
  suites `test_denise_playfield.c`, `test_denise_sprites.c` and
  `test_sprite_dma.c` — every one of them named in D5's bounds, and the
  three suites edited in exactly the assertions and header entries D5
  names (two + one, one + one, one).

---

## 8. What Gate 4 should look at

1. **D-1, D5's stale sweep figure** (378 against a command that returns
   872). Decide whether D5 gains a dated annotation with the re-run
   count. Nothing is wrong with the bounds; the number beside the
   command is.
2. **D-2, the third false-positive family** (the CPU addressing-mode
   sense of "side effect", introduced by attempt 3's own widening).
   Decide whether it is named in D5 beside the other two, so the next
   release that re-runs this command does not re-triage it.
3. **R-5, the two clearing-read routes**, and whether the reading is
   accepted: bus reads everywhere the measurement window allows one,
   the untimed chipset entry point where a colour clock is being
   bracketed. This is the single most consequential rendering in the
   Gate.
4. **R-6, `init` versus `reset`**, and whether the release document's
   and the ADR's "from reset onward" wording should say so explicitly.
   As written they are correct; a reader could still expect `$0001` from
   a composed-but-unreset machine, and would not get it.
5. **§5's item 1** — the three oracles that contradicted C-CX8 — and
   whether the two assertions added in response (the isolated bit-5
   case, the "regardless of the match values" case) are the right
   coverage for the two rules they defend.
6. **The conventions this release exercises but cannot settle** —
   C-CX1 (the window gate), C-CX2, C-CX3 (the colour-clock granularity),
   C-CX4, C-CX6 (a plane above BPU), C-CX7 (attachment), C-CX8 (the
   per-playfield vacuous case) — each is asserted with its own trigger
   named in the assertion message, so the Gate 5 register rows can be
   written from the test output. **C-CX3 is the one this suite cannot
   test at all**: it is a statement about a granularity the model does
   not expose, and its trigger is a hardware trace of a CLXDAT read
   landing between two pixel positions of one colour clock.
7. **The residual disposition in D-3 for `docs/adr/0022`** — a dated
   amendment whose "second citizen" counting is now arguably a third.
   It was left as written because annotating it would exceed D5's named
   ADR targets; Gate 4 may take a different view.
8. **Performance is unmeasured**, as ADR-0039's Consequences say it is:
   `den_tick` now does a window test, up to six plane comparisons, four
   pair evaluations and fifteen bit tests per period, unconditionally
   and with no early-out on the continuous path (which is deliberate and
   recorded at the code). The whole `verify` run is unaffected; the Core
   0 line budget on the Pi 4 is C-DN8's own reopening trigger and
   belongs to the Platform Output milestone.
9. **Bare-Metal Target Validation was not performed and must not be
   inferred from anything above.** §S-6 of the specification records
   what it will eventually have to show — a real A500 reading `$0001`
   from CLXDAT unprogrammed; whether sprite-to-sprite overlap registers
   in the border (C-CX1's trigger, the one convention whose answer
   changes an observable); whether an attached pair's odd channel counts
   by its own bits under ENSP (C-CX7); and the per-line cost — and the
   step is Francesco's alone.
