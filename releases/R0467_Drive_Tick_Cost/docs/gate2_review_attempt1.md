# ADR-0061 Amendment A1 — Gate 2 attempt 1, the review as returned

Blind review by the `gate-architecture-review` subagent, **Opus 5**, against
commit **`279da864`**, clean tree, on **revision 1**. Effort not configured by
the invocation, recorded as **unknown** (rule 14(a)). The Machine Timing
design-phase override is closed, so the frontmatter default governs and **no
fallback or substitution occurred**. `src/`, `include/` and `tests/` are
byte-identical to `52895636`, so every anchor below was checked against the code
A1 itself claims to have checked. **No file was edited.**

Reproduced as returned. The session's verification and the repairs are in
`gate2_attempt1_disposition.md`.

---

## 1. What is genuinely new

Not the fallback — D4.6 pre-declared it, its constraints (A4-C3) and its price.
Three things are genuinely new architecture:

1. **The project's first self-scheduling participant.** Until now
   `enter_one_cck` decided who runs on each colour clock. After A1 a *device*
   names the colour clock at which it next wants to be entered, and the bus's hot
   path reads that name every clock. The bus stops being the sole owner of "who
   runs when."
2. **A second, mutating edge in the Memory → Bus → Drive direction.** Today that
   direction carries only a `const` getter (`am_memory.c:600`). After A1 a CIA
   register write synchronously steps a head, latches a motor, ends a written run
   and can decode 11 sectors into the medium.
3. **A correctness argument that is a property of where code sits, not of what
   the machine does** (E-DT1's closure), load-bearing for behaviour for the first
   time, and guarded only by a new structure check.

The fourth item — `am_drive_dresb` gaining `now` — is not new architecture but is
permanent public surface and is correctly escalated.

---

## 2. The load-bearing claims, checked independently

**(1) The closure for PB0–PB3 — VERIFIED, not blocking.** I swept rather than
accepted: `prb`, `ddrb`, `crb`, `port_b_input` are assigned **only** inside
`src/machine/am_cia.c`; no `-&gt;prb`/`.prb`/`-&gt;ddrb`/`.ddrb`/`-&gt;port_b_input`/`.crb`
assignment exists anywhere else in `src/` or `include/`; **no whole-struct copy
or `memcpy` of an `am_cia_t`/`am_chipset_t` exists in `src/`** — the one blind
spot that would have broken the sweep. `port_b_input` has **no setter**.
`am_cia_write` has exactly one `src/` caller, `am_memory.c:679`. `am_cia_reset`
is reached only through `am_chipset_reset` (`am_chipset.c:1000`, `:1004`), whose
`src/` callers are `am_machine.c:163` and `:499`. Every CIA register write passes
`timed_byte_write`, including 16-bit ones (`am_memory.c:801-802` decomposes to
two byte writes), and `cia_for_cycle` selects CIA-B only on even bytes, so **one
word access can never produce two port-B writes**. Bits 0–3 of `prb_read` have no
PBON term (`am_cia.c:243-258`).

**The event set {P1, P2, P3} is closed for PB0–PB3. No pin edge is lost.**
CONV-DT1 is therefore exact, not a shortcut.

**(2) PB7 and PBON — VERIFIED, honestly bounded.** PB7 is read at exactly one
place: `am_drive.c:729`, inside the `!sel0_prev && sel0_now` branch.
`prev_pins`'s PB7 bit is stored (`:775`) and **never consumed**. SEL0\* is PB3,
which PBON cannot move, so every SEL0\* falling edge is P1/P2/P3, where PB7 is
read live. H-DT1 is the complete residue, it is registered, and no behaviour
rests on it. **A1's asymmetry is right and is the single most important clause in
the amendment.**

**(3) Exactness — DERIVED independently, holds.** At the end of tick *n* the next
boundary is at `n + 1 + ((112 − r_n) mod 112)`, which is exactly
`next_boundary_cck`, and `rot_hold = next_boundary_cck − (now+1)` reproduces
`(112 − r_n) mod 112`. Checked case by case: motor ON with held phase (equal,
including `rot_hold == 0`); motor OFF (equal); DRESB with the motor on (equal —
`am_drive.c:661-662` touches neither `rot_cck` nor `word` today, so "the phase is
kept" is the same statement); DRESB with the motor off, insert, eject, flush
(equal); `am_machine_reset` (equal); deselected or empty while spinning (equal).
`t = now + 1` is correct: `am_memory_write8` charges the bus cycle at `:1122`
*before* `timed_byte_write` at `:1128`, and `am_bus_cpu_cycle` elapses the whole
ESYNC duration before returning. **Two events between two consecutive ticks
cannot arise**, because every CIA write is an ESYNC cycle of 5–9 CCK fully
elapsed, so consecutive events are ≥ 5 ticks apart.

The disclosed `word`-moves-111-CCK-earlier difference is real and correctly
bounded: `ks_disk_run.c:237-239` counts `w == 0 && prev_word != 0` per step, so
the count per revolution is unchanged and only its frame attribution can shift.

**(4) The five public surfaces — enumeration is complete for entries.**
`am_drive_tick` has no caller outside `am_bus.c:128`; `am_drive_dresb` has
exactly one `src/` caller plus `test_disk_drive.c:647` and `:1196`. No other
entry needs the clock. A1's three rejected avoidance routes are each genuinely
wrong — route 1 leaves a public entry armed with the motor off (I-1 broken) and
is the decisive one. **There is no sixth entry.**

**(5) The attribution — sound in substance, defective in one citation.** See
Blocker 1. The decision itself verifies: `busy+output = 104`, `none x4 = 110 110
110 110`, `throttled=0x0`, 30–39 °C are in the committed capture; ADR-0052 D4's
validity condition is met; and the withdrawal of the D8-counter argument is
correct — the board capture reads `max_drain_gap_us=143` at t = 5 s and 420 only
from t = 15 s. **The withdrawn-then-re-established shape is exemplary and should
stay in the record.**

**(6) The stale anchor — verified, and it is not the only one.** See Condition 1.

**(7) The must-not-change split — correct.** Every row in spec §9.2 is a
mechanism assertion; none of the behavioural floor is weakened.
`test_disk_sense.c` reaches the machine only through `am_memory_write8`/`read8`
and reads no `am_drive_t` field, so it is a genuine independent floor.

**(8) The bar and the fork — sound; it can fail.** RTF-3 must move 104 → ≥ 115,
an 11-point gain the cost model predicts will be ~25. Demoting the D8 counters
restores D4.6's ratified single go/no-go and is justified by the
identical-workload finding; the fork is declared before the sitting. **This does
not let the release discharge on a criterion it cannot fail.**

**(9) Source citations — all five verified verbatim against the node cache**,
which matters because §6.4 makes a misattribution blocking: Table 8-5's
motor-latch and "remember" sentences and "All drive motors turn off after system
reset" (node018F); node01AA's D flip-flop and the **1.4 µs setup and hold**;
node0110 pin 8; node0135's PBON sentence; node0153's reset-level sentence. Every
one carries the claim A1 makes of it.

---

## 3. Boundaries touched

§14.2 — touched, held: the new edge is Memory → Bus → Drive, the direction D3.6
already established; a direct `am_memory.c` → `am_drive.c` call would have
breached it, and A1 rejects that explicitly. §14.3 / §14.4 — not touched. §15.6 —
touched, held, and **improved**: removing `am_drive_t.cck` takes a second clock
away. §16.2 — held. §16.3 — **the clause to watch, and it holds, but only just**:
`am_drive_pins_event` calls no fallible chipset entry and no bus function, so no
re-entrancy into memory can form, and `check_bus_discipline.sh`'s checks continue
to hold **as written** — the forbidden pattern applies to the participant TUs,
not to `am_memory.c`, which already calls `am_bus_*`.

**§7.3.** Historical Fidelity is the driver, not Performance. Architectural
Correctness is served — the event model is closer to node01AA's stated 1.4 µs
contract than the per-CCK sample. **Maintainability takes a real but declared
hit**: a changed signature, a sentinel that is not zero, and a correctness
argument that lives in a shell script. Nothing is decided by Development
Convenience. **The order is respected.**

**§7.5 / new ADR?** No, and this is a conclusion: D4.6 pre-declared this exact
fallback, its constraints and the instrument that would trigger it, and
ADR-0061 remains the single document that owns the drive's state, reset mapping
and boundary entries.

---

## 4. Blocker

**B1 — A figure attributed to a source that does not carry it (§6.4).**

A1 attributes **`busy+output` 118 … 130** to R0454 at `:983`, and repeats it at
`:1401`, `:1523` and implicitly at `:1554`. R0454's committed target logs give
**125–130**: `04-R0454a1_boot4_rpo_target.log:144` → 130,
`06-R0454a2_bootB_rpo_target.log:144` → 125,
`08-R0454a3_boot2_rpo_target.log:191` → 130.

**118 is R0444's figure** (`01-R0444_target.log:58`), pinned as ADR-0052 C1's
baseline and dated 2026-09-08 — before R0447 and R0454 changed the output sinks.
So the low bound is not R0454's, and it is not "at identical guest workload" in
the sense the sentence claims, because the *output* half of `busy+output` is a
different configuration.

Compounding it, the evidence file cites the wrong logs for both rows of its own
table (`uart_rtf3_before.txt:23-25` names `03-`, `05-`, `07-`). Those three files
contain **zero** occurrences of "R-PO".

The same misattribution is carried in `research_gate0.md:53` and `:333`, in
`specs/drive_tick_cost.md:791` and `:811`, and in the R0467 row of
`PLATFORM_INPUT_MILESTONE_STATE.md`.

**Why blocking:** a numeric claim, inside the text Francesco is asked to ratify,
sourced to a document that does not carry it. **Why cheap:** the decision does not
move — `none 138/137/133 → 110` is correct, `104 < 115` is in the capture, and
against the true band (125–130) the loss is *larger*. Repair by sweeping for the
string, not from this list.

---

## 5. Conditions

**C1 — the in-place anchor correction is an enumeration where a sweep is
required.** Nine anchors are stale at HEAD: the drive-tick call
(`am_bus.c:127-132`, not `:96-98`), `am_drive_flush` (`:585`, not `:509-519`),
`am_bus_drive_attach` (`:132`, not `:524-540`), the sense call (`:599-600`),
`am_chipset_disk_sense` (`am_chipset.c:3415`, not `:3272`), the CIA-B edge block,
the `_Static_assert` (`main.c:171`, not `:150`), the Kickstart guards (`:285`,
`:959`, not `:848`), and the lead instrument (`:837-841`, not `:895-907`). Either
sweep them all or say only one was corrected — the present wording reads as the
former while doing the latter.

**C2 — A1's declared amend-set is incomplete.** Two ratified sections A1
supersedes are missing: **Future implications** (`:783-784`), whose event-driven
sampling line A1 spends, and **Decisions for Francesco items 6 and 7**
(`:875-885`, `:886-907`), which ratify the per-CCK tick and enumerate the public
surfaces A1 adds five to. §24.2 requires the redefinition to be *declared*.

**C3 — `UINT64_MAX` is a sentinel zero-initialisation does not produce, and
nothing enforces I-1.** A zero-filled drive attached without `am_drive_init` has
`next_boundary_cck == 0` and `motor == 0`; `am_bus_drive_attach` then sets a valid
`trk_len`, so the `NOT_INITIALIZED` guard stops firing, the compare matches at
clock 0, and the boundary **arms a stopped drive** — silently, for ever, where
the per-CCK model failed loudly. Close it in the amendment. Same root: at site A
the status is discarded, so a `NOT_INITIALIZED` drive that today propagates out
of `enter_one_cck` becomes invisible.

**C4 — the closure guard's clause 4 cannot pass as specified.** It requires
`am_cia_reset(` to be referenced *"from exactly one site"*; there are **two**
calls (`am_chipset.c:1000`, `:1004`) inside one function, and seven references in
all. **The guard fails on the unmutated tree** and gets relaxed under pressure —
which is exactly how a structure check dies.

**C5 — name where R0467's own opening finding goes in the middle branch.** In the
fork's middle branch R0467 freezes with its titular finding undischarged. Say in
one sentence that the D8 finding is **transferred, not closed**, and that Gate 5
opens the successor §28.3 row.

---

## 6. Minors

1. `:1087` states the DRESB `rot_hold` capture unconditionally; read alone the row
   computes `UINT64_MAX − (now+1)` truncated to `uint8_t`.
2. Spec §11.2 cites `docs/gate4/cost_reading_configuration.md` with no release
   prefix; from R0467's folder that path does not exist.
3. "Five changed public surfaces" is exact for *entry points*; `am_drive_t`'s
   layout also changes in a public header.
4. `test_disk_drive.c:487` for `prev_pins == 0x8F`; the assertion begins at `:484`.
5. D3.6's `test_disk_sense.c:74` / `0x0Eu` anchors describe the pre-R0462 file.

---

## 7. Should this send the release backward?

**No.** Gate 0's finding stands and its self-correction is the best part of the
record. Gate 1's specification is unusually complete and is *ahead* of Gate 0 in
two places it declares honestly. C3 and C4 are specification repairs inside the
current Gate 1; B1, C1, C2 and C5 are corrections to the amendment's own text.

---

## 8. Verdict

**PASS WITH CONDITIONS** — as a recommendation to Francesco, not a gate-pass.
A1 must be **ratified by him before R0467's Gate 3 opens**, as the amendment
itself says.

Conditions in order: **B1**, **C1**, **C2**, **C3**, **C4**, **C5**.

**This should go to Francesco for ratification once B1 and C1–C5 are applied.**
The engineering is right: the closure verifies by independent sweep, the
exactness derivation holds case by case including the frozen-phase and motor-on
cases that were the places to break it, the PB7 asymmetry is the correct and
non-obvious call, and the five escalated surfaces are genuinely unavoidable. The
defects are integrity-of-record and two contract holes — none of them touches the
decision he is being asked to make.
