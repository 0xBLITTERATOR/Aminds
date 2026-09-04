# Gate 2 — Architecture Review (attempt 2, TARGETED) — R0434 / ADR-0043

**Date:** 2026-09-04. **Reviewer:** blind subagent
(`gate-architecture-review`), invoked by name.

**Model in force, read from the settings files (Manifest §7.2 — stated,
not assumed):**

- project `/home/francesco/projects/Aminds/.claude/settings.json` —
  carries a `permissions` block and **no `model` and no
  `fallbackModel` key**; the Machine Timing design-phase pin is closed
  and was never committed (`CLAUDE.md`);
- user `/home/francesco/.claude/settings.json` — `"model": "opus"`,
  no `fallbackModel`, no `effortLevel` key present in the file as read.

So this pass ran **configured on Opus**, which is also this subagent's
frontmatter default and what the Gate Model Policy's rule 13 escalation
calls for (Gate 0 escalated Gates 2 and 3). The Machine Timing override
does not apply: that milestone's design phase closed 2026-08-24. **No
fallback was observable in this session's context**; a session-level
fallback only Francesco can see remains his to flag (rule 14).
**Effort:** the user file read here contains no `effortLevel` key, so
Max effort could not be confirmed from the settings text; the work was
performed at full depth and this is recorded rather than asserted.

**Scope of this pass, as the invoking session bounded it.** The revised
**D4**, **D5** and the **Amends clause** of
`docs/adr/0043-serial-quiescence-gate.md`, plus the corresponding
corrections in `releases/R0434_Serial_Quiescence_Gate/docs/research_gate0.md`
and `releases/R0434_Serial_Quiescence_Gate/R0434_Serial_Quiescence_Gate.md`.
Attempt 1's derivations of **D1–D3 stand** — checked (§1) that the
revision did not disturb them. Findings were formed from the artifacts
and the repository first; `gate2_review_attempt1.md` was opened
afterwards, only to verify closure item by item.

---

## 1. D1–D3 were not disturbed (checked, not assumed)

`git diff 3e99c02..4205dec -- docs/adr/0043-serial-quiescence-gate.md`
touches D1–D3 at four places only, none of them the mechanism:

- **D1** — the third TX term's *characterisation* changed from "1 for
  one clock" to "a whole bit interval, 372 clocks" (C-7). The predicate
  itself — `ser_tsr == AM_CHIPSET_SER_TSR_IDLE && ser_dat == 0 &&
  ser_tx_cnt == 0` — is byte-identical. The sharpening is **correct**,
  re-derived here from `ser_tx` (`src/machine/am_chipset.c`): the shift
  to `$0001` reloads `ser_tx_cnt = ser_bit_interval()`; the guard is
  `if (cnt > 1) { cnt--; return; }`, so the count runs 372→1 over 372
  ticks with terms 1 and 2 already true, and the rest arc zeroes it on
  the following clock. 372 = `SERPER_9600` 371 + 1 —
  `tests/machine/test_serial_uart.c:148-149` (`BIT_CCK_9600 372u`,
  node01A1's own rule). Arithmetic confirmed.
- **D2** — three annotations (C-1 name, C-8 init bullet, B-1 client
  note). The invalidation set is unchanged.
- **D3** — the trailing attribution sentence only. The code block is
  byte-identical.

Attempt 1's §1.1–§1.5 therefore carry over intact.

---

## 2. Targeted verification

### 2.1 B-1 — the keyboard path's independence of the seam

Confirmed by exhaustive grep over `src/`, `include/`, `tests/`,
`tools/`:

- **`am_chipset_serial_rx` has no caller in `src/` at all** (only its
  definition at `src/machine/am_chipset.c:3104`; the three other `src/`
  hits are comments naming the "any nonzero stores 1" convention). Its
  **only callers in the repository** are six sites inside
  `tests/machine/test_serial_uart.c` — `:367` (the receive driver,
  group 4), `:906/:911/:914/:918` (group 1 seam contract), `:1232` (the
  break-loopback, group 8), `:1274-1275` (the two-machine determinism
  run, group 8).
- The keyboard path goes through **`am_cia_serial_input`**
  (`src/machine/am_cia.c:311`), driven from
  `src/machine/am_kbd_model.c` (ten call sites). It never touches any
  `chipset->ser_*` field.

So the corrected fact is right, and obligation 3's "the keyboard suites
are unaffected by construction" is sound.

**D4's scenarios now rest on real clients** — the loopback harness at
`:1232` is a genuine seam client and does exactly what D4 says
(`am_chipset_serial_tx` fed back into the seam every clock, under
UARTBRK, for forty bit times). But see **C-1** and **C-2** below: it is
in **group 8**, not group 7, and it is *not* the seam's heaviest
client.

**The "seam clear removed" mutation has a detector that can fire** —
verified by working the mutation through:

| named detector | does it fire? |
|---|---|
| scenario (iv) — RXD 1→0→1 between one tick pair | **not in the golden.** With the clear removed the RX bit stays 1, `ser_rx` never runs, and the pin is back at 1 before the tick — every recorded scalar is identical. It fires **only through obligation 5's own bit assertion** and obligation 2's `bit ⟹ predicate` (which is violated the instant the seam stores 0). |
| scenario (v) — break held, then released | **yes, in the golden**: no character, no RBF, `ser_datr` never loaded. |
| R0417's receive group through the seam (`:367`, group 4) | **yes** — the mutation makes group 4 fail outright (obligation 3). |
| obligation 2 (`bit ⟹ predicate`, both bits, every inter-tick instant) | **yes**, and this is the strongest of the four. |

The detector set is adequate. The only correction owed is precision
about *which instrument* kills it in (iv) — see **O-1**.

### 2.2 B-2 — ADR-0032 D7 vs the code comment

Both underlying facts confirmed independently:

- **ADR-0032 D6 is the register table** ("Registers: SERDAT $030 W …
  Three rows; ADKCON bit 11 consumed", `docs/adr/0032-serial-uart.md`
  item 6). **D7 is the ordering decision** ("`ser_tick` with aud/dsk
  before `derive_ipl`; ordering among the three FREE (disjoint state
  and INTREQ bits {0,11} vs {7-10} vs {1,12} …)", item 7).
- **"so the order between them is FREE" is the code comment's**, at
  `src/machine/am_chipset.c:5522-5527`, and appears nowhere in
  ADR-0032's text.

**The Amends clause (lines 23-39) and D3 (lines 135-137) now attribute
each to its source correctly.** The planned Gate 3 annotation lands in
**D7** per the Amends clause, which is the normative instruction.

**But B-2 is not closed.** Attempt 1 enumerated four sites; two survive
unrepaired, and one of them is the site attempt 1 named by line number:

- `docs/adr/0043-serial-quiescence-gate.md:272` (Consequences) — "**ADR-0032
  D6's** 'order between the halves is free' is re-verified and kept."
  Wrong decision number *and* wrong document: that sentence is not in
  ADR-0032 at all. This is attempt 1's `:216`, named explicitly in its
  bounded remediation and not applied.
- `:179` (D5's file list) — "the engine header's 'every DMA channel
  off' and **D6's** 'order … FREE' comments annotated, not deleted."
  Read charitably this means the *code comment*, which does self-label
  "(ADR-0032 Decision 6)" — but this is the line Gate 3 executes, and
  at face value it names the wrong decision.

See **B-1 (attempt 2)** below.

### 2.3 C-1 — `am_chipset_serial_tx`, no `_level` anywhere

Closed. Zero hits for `am_chipset_serial_tx_level` or `serial_tx_level`
anywhere in the repository outside attempt 1's own review text. The
ADR carries `am_chipset_serial_tx` three times (D2, D4, D5 context) and
the Gate 0 record twice. The function's real behaviour matches D2's
claim: the UARTBRK mask is applied at the observable, and the TX arc's
own comment says so — "UARTBRK IS NOT HERE, deliberately: it masks the
PIN (am_chipset_serial_tx), never the shifter"
(`src/machine/am_chipset.c:5370-5372`).

### 2.4 C-2 — CC-28 everywhere, "C-SR" gone

Closed. `CC-28` appears in the ADR (:37), the release document (:31,
:71) and the Gate 0 record (:110, :167). The only surviving "C-SR" is
inside the ADR's own erratum annotation at :38 ("the first draft called
the phase convention 'C-SR', a name that exists nowhere in the
register") — correct, and the register confirms it:
`CUSTOM_CHIPSET_MILESTONE_STATE.md:454` carries **CC-28** as the RX
sampling-phase convention, R0417's, and no row named C-SR exists.

### 2.5 C-3 — every D5 sweep term matched at least once (terms run)

Run, term by term, against the file each is for:

| term | src/machine/am_chipset.c | include/aminds/am_chipset.h | tests/ |
|---|---|---|---|
| `ser_tick` | 4 | 1 | 3 files |
| `ser_quiet` | **0** | **0** | **0** |
| `at rest` | 5 | 0 | 3 files |
| `hunting` | 2 | 1 | 1 file |
| `UARTBRK IS NOT HERE` | 1 | — | — |
| `every DMA channel off` | 1 | — | — |
| `order between them is` | 1 | — | — |
| `am_chipset_serial_rx(` | 1 | 1 | 1 file |
| `chipset->ser_rx_prev` | 7 | — | — |
| `chipset->ser_tx_cnt` | 6 | — | — |
| `chipset->ser_dat =` | 5 | — | — |
| `every colour clock` (tests/) | — | — | **4 in `test_serial_uart.c`**, exactly as D5 says |

Every term matches except **`ser_quiet`**, which matches nothing and
*cannot*: it is the new field's name and the sweep's purpose for it is
the opposite one — proving the name is unused. D5's blanket sentence
"every term checked to match at least once in the file it is for" is
therefore false of its own list, in the very clause installed to fix
C-3. See **C-4** below. Substantively the sweep is sound: the
non-matching term is the one that *should* not match, and no live term
is dead.

### 2.6 C-4 — the structural decision, and the counts

**The counts are right.** Cleared in exactly two places (the SERDAT
write case; `am_chipset_serial_rx`) — D2's invalidation set, which
attempt 1 verified writer by writer. Set in exactly four:
`am_chipset_init`, `am_chipset_reset`, and the two re-derivation
helpers. Verified against the code:

- `am_chipset_init` memsets the struct and then writes the nonzero
  reset values explicitly (`ser_tsr`, `ser_rxd`, `ser_rx_prev`);
  `ser_quiet`'s reset value 0x03 is nonzero, so it needs its own line
  there — D1/D2 say so.
- `am_chipset_reset` may not memset (`initialized` must survive) and
  writes all eleven serial scalars explicitly; the twelfth line is the
  same requirement.
- The two helpers are called only from `ser_tick` (D3's code block);
  nothing else can call them, they are new statics.

**One precision the count depends on (condition C-6 below):** the helpers must be
`|=`-only. They are entered only when the bit is already 0 (that is the
condition under which the arc ran), so a set-only helper is sufficient
and correct; a helper written as a full re-assignment would introduce a
third and fourth *clearing* site and falsify the very assertion D5
pins. D3's comment ("the one place bit 0 is SET") implies this; D2's
word "re-derived" admits the other reading.

**The precedent cited for the mechanism does not hold.** D5 says the
constraint is pinned "IN THE NEW SUITE as a structural assertion over
the source", and that "the precedent is R0432, which … pinned the
constraint in its suite instead". Checked:

- `tests/machine/test_audio_quiescence.c` uses `AM_SOURCE_DIR` **only
  for the golden path** (`:981`), and contains **no assertion over
  source text**; the same is true of `test_denise_quiescence.c`
  (`:1757`). R0432 pinned its invalidation *behaviourally* (e.g. the
  ascending-order check at `:1454`), which is a different instrument
  from a site count.
- The project's **only** C test that reads source text is
  `tests/machine/test_cpu_move_matrix.c` (`:1405`, `:1442`), for opcode
  table disjointness.
- The nearest and contrary precedent is **R0433**, which needed exactly
  this constraint shape ("cleared in exactly N functions / set in
  exactly N functions") and put it in a **shell structural script** —
  `tests/check_denise_structure.sh` check (15), `:130-136`, `:466-503`.

So the "no fourth engine script" conclusion is defensible on §6.5
grounds, but the mechanism named is new to this project for an engine
flag, and it is justified by a precedent the repository contradicts.
See **C-5**.

### 2.7 C-5 — both reset paths in obligation 2

Closed, and the claim is verified. Obligation 2 requires `ser_quiet ==
0x03` directly after `am_chipset_reset` **and** after
`am_machine_reset`. The latter's "twenty colour clocks" is exactly
right: `am_machine_reset` (`src/machine/am_machine.c`) ends with
`am_bus_instruction_boundary(..., AM_MACHINE_RESET_SEQUENCE_CLOCKS,
...)` and its own comment states "40 clocks = 20 CCK … Reset ends at
cck == 20". Both halves are quiescent across those twenty clocks (no
SERDAT write, no seam call), so the assertion is meaningful and will
hold.

### 2.8 C-6 — the host base is stated, and the number is right

Closed on substance. The post-R0433 host base is **24.15 ns/CCK**
(median 3.255 s over 134,782,603 CCK) — `releases/R0433_Denise_Quiescence_Gate/docs/gate3_implementation_notes.md`
§10. D5 obligation 7's "about 24 ns/CCK" is therefore correct, and its
statement that `attribution.md` §4's 62.77 is the pre-gate base and no
longer applies is correct too (R0433's own "before" figure, post-R0432,
was 56.89). One traceability nit: the ADR cites `attribution.md` for
what the 62.77 *is*, but gives no citation for the 24 — whose source is
R0433's Gate 3 notes, not `attribution.md`, where no post-R0433 host
figure exists. See **O-3**.

The expectation "≈ 1 ns/CCK, i.e. ≈ 4% of that base" is coherent
(`NO_SERIAL` saved 1.25 of 62.77; the gate keeps an entry cost, so ≤
1.25 against a 24.15 base ⇒ ≤ 5.2%, ≈ 4% as the expectation), and it is
labelled an expectation, not a criterion. Correct.

### 2.9 C-7 — the 372-clock window at all four sites

Closed, all four carry it and all four agree:

- **D1** (:74-77) — "372 colour clocks at the suite's 9600-baud SERPER";
- **F-SQ1** (`research_gate0.md`, the C-7 diff hunk) — "372 clocks at
  9600 baud … the rest arc zeroes it on the clock after it reaches 1";
- **scenario (iii)** (:166) — "372 clocks at 9600 baud";
- **obligation 4** (:221-223) — "on EVERY clock of the final bit
  interval … 372 clocks at 9600 baud".

Independently derived above (§1): 372 clocks with bit 0, then 1 on the
next. Obligation 4's own reason ("the one-sample form would have killed
the `ser_tx_cnt == 0` mutation by a single clock") is correct — a
single-clock sample at the interval's end would pass under a mutant
that dropped the term, since the term only matters *during* the
interval.

### 2.10 C-8 — D2's reset-and-init bullet

Closed. D2 gained the explicit bullet "**Reset and init** both set 0x03
with their own lines (D1; *attempt 1: C-8* — init is a required sibling
site, R0432's R-7 and R0433's R-2)", and the seam bullet now reads "the
only writer of `ser_rxd` **outside reset and init**". Both match the
code (§2.6). The `am_chipset_init` comment block at the R0433 flags
already records this sibling-site reasoning in the source, so the
convention is consistent.

### 2.11 `sizeof` with the byte inserted — measured, confirming attempt 1

Measured independently, not restated: the header was copied to a
scratch tree, `uint8_t ser_quiet;` inserted after `den_spr_quiet` (D1's
placement — after `den_hist`, beside R0433's flags), and a probe
compiled against both trees:

| | `sizeof(am_chipset_t)` | `sizeof(am_machine_t)` |
|---|---|---|
| current header | 8,056 | 1,319,000 |
| with `ser_quiet` | **8,056** | **1,319,000** |

**Unchanged** — the byte lands in existing tail padding. Attempt 1's
figures are confirmed. D5's HAL bound ("`main.c`/`mmu.h` ONLY if the
measured `sizeof` changes") therefore keeps those files out of scope,
and the §14.3 no-leakage boundary is not crossed.

The placement constraint is also verified: `test_timing_master_clock.c:919`
and `test_denise_collisions.c:1252` compare the chipset prefix up to
`offsetof(am_chipset_t, den_hist)`, and the new field is after it — so
neither frozen assertion moves.

---

## 3. Closure table

| item | verdict |
|---|---|
| **B-1** keyboard/seam fact, D4 scenarios, mutation detector | **PARTIALLY CLOSED** — the fact is corrected in the header, D2, D4, obligations 3 and 8, the release document and the Gate 0 record; attempt 1's remediation **(c)** was not applied (Alternatives (B) still asserts it), and the replacement scenario carries two new factual errors of the same class |
| **B-2** ADR-0032 D7 vs the code comment | **PARTIALLY CLOSED** — Amends clause and D3 correct; **two of four sites unrepaired**, including the one attempt 1 named by line |
| **C-1** `am_chipset_serial_tx` | **CLOSED** |
| **C-2** CC-28 / "C-SR" | **CLOSED** |
| **C-3** sweep terms match | **CLOSED on substance**, one wording defect (`ser_quiet` cannot match) |
| **C-4** structural decision recorded | **RECORDED**, counts correct, **precedent wrong** |
| **C-5** both reset paths | **CLOSED** |
| **C-6** host base stated | **CLOSED**, number correct, citation missing |
| **C-7** 372-clock window, four sites | **CLOSED** |
| **C-8** D2 reset-and-init | **CLOSED** |
| `sizeof` | **CONFIRMED by measurement** (8,056 / 1,319,000, unchanged) |
| D1–D3 undisturbed | **CONFIRMED** |

---

## 4. Findings

### Blockers

#### B-1 (attempt 2) — three statements that are still false, at sites attempt 1 enumerated

Not a defect of the mechanism; a defect of the document that is about
to be **ratified**, i.e. frozen (§11.1: while the release is open the
approved ADR outranks the implementation). Three sentences in
`docs/adr/0043-serial-quiescence-gate.md` are false as written:

1. **`:252-254`, Alternatives (B):** "*Rejected: **the keyboard bridge
   drives the seam** while the transmitter is at rest (and DiagROM
   transmits while nothing is received)*." The keyboard bridge does not
   drive this seam — §2.1. This is attempt 1's bounded remediation
   **(c)**, verbatim ("Correct alternative (B)'s first ground, keeping
   the second"), not applied. The rejection of (B) survives on its
   second ground and on the release's own scenarios, so the *decision*
   is unaffected; the *recorded reason* is fabricated, which §6.4 and
   §7.2 do not permit in a ratified record.
2. **`:272`, Consequences:** "*ADR-0032 D6's 'order between the halves
   is free' is re-verified and kept*." Wrong decision number, and the
   sentence is not ADR-0032's at all — §2.2. This is attempt 1's
   `:216`, named by line in its remediation and not applied.
3. **`:179`, D5's file list:** "*the engine header's 'every DMA channel
   off' and **D6's** 'order … FREE' comments annotated, not deleted*."
   This is the line **Gate 3 executes**. It is rescued only by the
   coincidence that the code comment self-labels "(ADR-0032 Decision
   6)".

**Why blocker-class rather than condition-class.** Each is a single
sentence and none voids an instrument — that is why the verdict below
is not FAIL. But they are the *unclosed remainder of two blockers*, and
the pattern is diagnostic: the remediation was applied from each
finding's headline rather than from its enumerated site list. That is
exactly the failure mode this project's standing blast-radius
discipline exists to prevent — disposition every hit of a sweep, never
enumerate from memory.

**Bounded remediation.** Repair the three sentences. Then run a
confirming sweep and paste it: `grep -n "D6\|keyboard\|order between"
docs/adr/0043-serial-quiescence-gate.md` must return only the erratum
annotations and `ADR-0032's D1–D6 are R0417's` at `:22`. While `:179`
is being touched, adopt attempt 1's **O-6** and have Gate 3 correct the
code comment's own "(ADR-0032 Decision 6)" →
"Decision 7" (`src/machine/am_chipset.c:5522`) in the same edit — it is
the line being annotated anyway, so §6.5 is satisfied, and leaving a
known-wrong citation in the file this ADR has just drawn attention to
is the worse outcome.

### Conditions

#### C-1 — the loopback harness is R0417's **group 8**, not group 7

`docs/adr/0043-serial-quiescence-gate.md:158`: "*the loopback harness
R0417's **group 7** uses*". Group 7 is "timing precision: PAL and NTSC
agree exactly" (`test_serial_uart.c:1106`) and drives no seam. The
loopback harness is at `:1232`, inside **group 8** ("determinism, the
reset postures, the absent-bridge posture", header `:1168`). D4's own
mapping of groups 2–7 in the preceding clause is correct — it is only
the harness's group that is misnumbered. Same class as B-1 (an
unchecked claim about what the suite contains); it costs a Gate 3
implementer a lookup, not correctness.

#### C-2 — the harness named is not "the seam's heaviest client"

Same sentence. The break-loopback at `:1232` makes `40 × RX_INTERVAL =
320` seam calls. **Group 8's two-machine determinism run (`:1274-1275`)
makes `AM_TIMING_CCK_PER_FRAME_PAL` = 70,824 seam calls per machine**,
with the level toggling every 5 clocks and a SERDAT write every 2,003
clocks — two orders of magnitude more, with both halves active. Either
correct the superlative or, better, **adopt that run as the scenario**
(see O-2, which makes it the strongest instrument available).

#### C-3 — D2's client list is imprecise, in B-1's own class

`:95-98`: "*its only clients today are R0417's own suite and the
DiagROM/loopback harness*". Two inaccuracies: the loopback harness *is
part of* R0417's suite (`test_serial_uart.c`, group 8), and **the
DiagROM instrument never calls this seam** — group 9 (`:1300-1330`) is
a TX-only hand-rolled smoke ROM, and `grep` over `tools/` returns zero
hits for either seam function. The accurate and stronger statement:
*the seam has no caller in `src/` at all; its only callers in the
repository are six sites in `tests/machine/test_serial_uart.c` (groups
1, 4 and 8)*.

The release document inherits this at `:48-49` ("*R0417's suite, its
loopback harness and **DiagROM's serial path** produce byte-identical
serial-state goldens*"): DiagROM is gitignored, not in `verify`, and
not among D4's scenarios, so no golden of it will exist.

#### C-4 — D5's own sweep-validity sentence is false of its own list

`:198-199`: "*every term checked to match at least once in the file it
is for*". `ser_quiet` matches nothing and cannot (§2.5). Mark it as the
deliberate zero-hit term whose validity criterion is **zero**, not ≥ 1
— a name-collision check, the opposite instrument from the others. One
clause; but it is the clause installed to fix C-3, and a
self-validating sweep that mis-states its own criterion validates
nothing.

#### C-5 — re-justify the structural mechanism on a precedent that exists

§2.6. Keep the "no fourth engine script" conclusion if it survives, but
state the mechanism accurately and choose it explicitly:

- R0432 pinned its invalidation **behaviourally**, not as a source-text
  site count; `AM_SOURCE_DIR` in both quiescence suites addresses only
  the golden path.
- **R0433's `check_denise_structure.sh` check (15)** is the project's
  only precedent for a "cleared in exactly N / set in exactly N"
  constraint, and it lives in a shell structural script.
- A site count inside a C suite is feasible (`test_cpu_move_matrix`'s
  `AM_SOURCE_DIR`, and `test_serial_uart` already takes a compile
  definition), but would be **the first of its kind for an engine
  flag** — say so, since §7.2 forbids a mechanism whose stated reason
  does not hold.

#### C-6 — record the helpers as `|=`-only, with the reason

§2.6. D5's pinned assertion ("cleared in exactly two places") is
true only if `ser_requiet_tx`/`ser_requiet_rx` never clear. They need
not: each is entered only when its bit is already 0. One sentence in
D2, and the assertion becomes checkable.

### Observations (no action required)

- **O-1 — scenario (iv)'s detection route.** For the "seam clear
  removed" mutation, (iv) produces an **identical golden**; it kills
  the mutant through obligation 5's bit assertion and obligation 2's
  `bit ⟹ predicate`, not through the recorded scalars (§2.1). Worth one
  clause in obligation 8 so a Gate 3 implementer does not go looking
  for a golden difference that cannot exist. Scenario (v) and group 4
  do kill it in the golden, so the mutation is not at risk.
- **O-2 — a detector already in the suite, free.** `machine_state_equal`
  (`test_serial_uart.c:406`) `memcmp`s the whole `am_chipset_t`. The
  moment `ser_quiet` exists, **group 8's existing determinism checks
  cover the new field's determinism and cross-machine agreement with no
  new code** — including under 70,824 seam calls and periodic SERDAT
  writes. This is the strongest single argument for C-2's suggestion.
- **O-3 — cite the 24 ns/CCK base.** Its source is
  `releases/R0433_Denise_Quiescence_Gate/docs/gate3_implementation_notes.md`
  §10, not `attribution.md`, which carries no post-R0433 host figure.
  §35.8's own rule (a captured number outranks a remembered one) is
  best served by naming the capture.
- **O-4 — R0417's 111 checks: confirmed.** `grep -c "CHECK("
  tests/machine/test_serial_uart.c` = **111**, exactly. Obligation 3's
  and the release document's figure are right.
- **O-5 — the boundaries touched are unchanged from attempt 1.**
  §14.2 layer responsibility: the change lives entirely in the machine
  layer. §14.3 no leakage: the HAL is out of bounds and the measurement
  (§2.11) keeps it out. §15.6 state ownership: `ser_quiet` is owned by
  `am_chipset_t` and derived only from that struct's own serial fields.
  §16.2 component isolation: the gate reads no DMACON and no other
  engine's state — the engine header's "can run with every DMA channel
  off" stays true, as the Amends clause says. §16.3 no hidden coupling:
  the invalidation set is complete and stated, and D2's "not
  invalidated, with the reason" list is the discipline §16.3 asks for.
  **None of attempt 2's findings touch a boundary**; all are statements
  about the repository, not about the design.
- **O-6 — no new ADR beyond ADR-0043, and no scope or specification
  regression.** ADR-0043 is itself the §7.5 record for the genuinely
  new surface (attempt 1 §0), and nothing found here is a new
  architectural choice: the group numbers, the client list, the
  precedent and the three false sentences are all corrections *within*
  ADR-0043's existing decisions. Nothing sends the release back to
  Gate 0 (scope unchanged: the two-bit mask, its invalidation, the
  golden, the host figure) or to Gate 1 (D1–D3 stand, §1).

---

## 5. Verdict

**PASS WITH CONDITIONS** — recommended to Francesco, not granted here
(Manifest, *Human and AI Collaboration*; Roadmap §3: approval authority
is his alone).

The engineering is sound and I re-derived the load-bearing parts rather
than accepting them: the two predicates are exact no-op characterisations
of the two idle arcs, the invalidation set is complete over every writer
of every predicate input, the 372-clock window is right and its
obligation is correctly shaped, the mutation kill-set has a live
detector for each entry, the reset and init sibling sites are both
required and both named, the placement keeps two frozen prefix
assertions intact, and the byte costs nothing — measured, 8,056 /
1,319,000 unchanged. Attempt 1's D1–D3 derivations survive the revision
untouched.

What is not sound is the document's text at six points, three of which
are false statements and two of which are the unrepaired remainder of
attempt 1's own blockers, at sites attempt 1 enumerated.

**Conditions, all textual and all grep-verifiable — none requires
re-derivation, new research, or a Gate 3 experiment:**

1. **B-1(2)** — repair the three false sentences (`:252-254`, `:272`,
   `:179`) and paste the confirming sweep; carry attempt 1's O-6 into
   Gate 3's annotation of `src/machine/am_chipset.c:5522`.
2. **C-1** — group **8**, not group 7.
3. **C-2** — drop or re-point "the seam's heaviest client".
4. **C-3** — correct D2's client list, and the release document's
   DiagROM clause.
5. **C-4** — mark `ser_quiet` as the deliberate zero-hit sweep term.
6. **C-5** — re-justify the structural mechanism on R0433's check (15)
   and `test_cpu_move_matrix`, not on R0432; state that a source-text
   site count inside a C suite is new for an engine flag.
7. **C-6** — record the re-derivation helpers as `|=`-only, with the
   entry invariant that makes it sound.

**Is ADR-0043 ratifiable?** **Not as it stands** — ratification freezes
the text, and three of its sentences are false. **It becomes
ratifiable once conditions 1–7 are applied**, with no further review
pass required: every condition is a verifiable text repair against
facts established in this document, and none touches a decision, a
boundary, an instrument or a proof. My recommendation is that the
conditions be applied and the ADR then go to Francesco for
ratification in the same act, rather than through a third Gate 2
attempt.
