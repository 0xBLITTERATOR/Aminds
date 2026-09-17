# ADR-0061 Amendment A1 — review and ratification history

This file holds what the clean ratified text of the amendment leaves out
(Francesco's standing rule: the ratified ADR carries decisions, alternatives
and consequences; the Gate 2 history lives here). Moved out of
`docs/adr/0061-drive-and-medium.md` at R0467's Gate 5, 2026-09-17, verbatim and unedited.

**Ratified:** Francesco, 2026-09-17, *"Ratifico A1 rev 2"*, revision 2.

---

  *(Original status line, for the record: PROPOSED, revision 2, 2026-09-17.)*

  **Blind Gate 2 (Opus)
  returned PASS WITH CONDITIONS** — one blocker and five conditions, every one
  verified by the session and applied as this revision. The reviewer verified
  the load-bearing claims **by its own sweep and derivation**: the event set is
  closed for PB0–PB3 (no assignment to `prb`/`ddrb`/`crb`/`port_b_input` outside
  `am_cia.c`, no struct copy, one `am_cia_write` caller, one `am_cia_reset`
  enclosing function); PB7 is read at exactly one place and only inside the
  SEL0* falling branch; and the scheduled boundary is **exact case by case**,
  including the frozen-phase and motor-on cases that were the places to break
  it.

  | finding | what revision 1 got wrong | revision 2 |
  |---|---|---|
  | **B1** (§6.4) | `busy+output` **118 … 130** attributed to R0454. Its committed logs give **125 / 130 / 130**; **118 is R0444's**, a different image with different output sinks — so not at identical workload either. The evidence file also cited three logs containing **zero** occurrences of `R-PO` | corrected **by sweep** across five artifacts, log citations moved to `04-`/`06-`/`08-`. Against the true band the loss is **larger**, not smaller |
  | **C1** | revision 1 corrected **one** stale anchor while reading as though the problem were closed; **eight more** were stale | all nine corrected in one pass, and anchors A1 does not touch are explicitly **not** claimed swept |
  | **C2** | the amend-set omitted *Future implications* (which would have gone on offering as future work the thing A1 decides) and **Decisions for Francesco items 6 and 7** | both added |
  | **C3** | I-1 was stated but **enforced nowhere**, and `UINT64_MAX` is a sentinel zero-initialisation does not produce: a zero-filled drive would have **armed with its motor off**, silently and for ever | `am_drive_word_boundary` refuses when `motor == 0`, and the bus does **not** discard that status at site A |
  | **C4** | the closure guard's clause 4 required `am_cia_reset(` to be referenced from *"exactly one site"*; it appears **seven** times — **the guard would have failed on the unmutated tree** | both clauses rewritten as *"one enclosing function"*, comments stripped before matching |
  | **C5** | the fork's middle branch left R0467's own opening finding implicitly closed | stated: **transferred, not closed**, with Gate 5 opening the successor §28.3 row |
  | **m2-1…m2-5** | a DRESB row unqualified for the motor-off case; a path without its release prefix; "five public surfaces" ambiguous between entries and fields; two line anchors | all applied |

  **Next: Francesco's ratification**, and then
  Francesco's. **R0467's Gate 3 may not open before ratification**: five public
  surfaces change, and every one of them is his under §6.3.
- **Model (rule 14(a)).** Drafted in the main session on the model its own
  environment reports (Opus 5, `claude-opus-5`); effort not configured,
  recorded as unknown. No milestone model pin is in force
  (`.claude/settings.json` carries a `permissions` block and nothing else).
- **Release:** R0467, milestone Platform Input.
  - **Gate 0:** `releases/R0467_Drive_Tick_Cost/docs/research_gate0.md`,
    investigated on the `gate-deep-investigation` subagent (Fable 5.1) and
    **re-verified in full by the orchestrating session** against the code and
    the committed captures.
  - **Gate 1:** `releases/R0467_Drive_Tick_Cost/specs/drive_tick_cost.md`,
    closed 2026-09-17. Where that file and this amendment disagree, **this
    amendment wins** (§11.1) and the disagreement is a defect there.
- **Evidence:** `releases/R0467_Drive_Tick_Cost/docs/evidence/uart_rtf3_before.txt`
  — the pre-change RTF-3 reading, run by Francesco on the physical Raspberry
  Pi 4 on 2026-09-16 and committed **before** any change. It is perishable:
  once the tick changes, the pre-change value can never be obtained again.
- **Line anchors** in this amendment were verified at commit `52895636`.
- **Amends (§24.2 controlled redefinition, declared):**
  - **D3.1's field table** — three fields change;
  - **D3.2's reset table** — those three fields' rows, and the
    RESET-instruction note;
  - **D3.3 "Pins"** — pins are sampled **at events**, not once per colour
    clock, and the *"No step pulse is missed"* paragraph is **replaced**;
  - **D4.1** — a **scheduled word boundary** replaces *"Every CCK: sample the
    pins"*;
  - **D4.4** — *"per-CCK participant"* becomes *"a scheduled participant in
    the terminating chain"*;
  - **D4.6** — the criterion is read, it **fails**, and the fallback is
    engaged;
  - **alternative (L)** becomes the decision, and the per-CCK tick moves to
    the alternatives with its measured cost;
  - **the Register** — one row discharged, six rows added;
  - **Future implications** — its *"Event-driven sampling (D4.6's fallback) if
    Gate 4's criterion fails"* line is **spent by this amendment**, and must not
    keep offering as future work the thing A1 decides *(Gate 2, condition C2)*;
  - **Decisions for Francesco, item 6** — it ratifies *"the per-CCK drive tick …
    with event-sampled pins as the fallback"*, which A1 **reverses**;
  - **Decisions for Francesco, item 7** — the enumerated list of new public
    surfaces Francesco ratified, to which A1 **adds five** *(§6.3; see A1.8)*.

  **Anchors swept, not enumerated** *(Gate 2, condition C1)*: revision 1
  corrected one stale line anchor (`am_machine.c:462` → `:522`) while reading as
  though the problem were closed. Eight more were stale and are corrected in the
  same pass — the drive-tick call site, `am_drive_flush`, `am_bus_drive_attach`,
  `am_chipset_disk_sense`, the sense call site, the `_Static_assert`, the
  Kickstart-image guards and the lead instrument. Anchors elsewhere in the ADR
  that this amendment does not touch are **not** claimed swept.
- **What does NOT move, stated so the blast radius is not read wider than it
  is:** D1 (the medium), D2 (synthesis), **D3.4's mechanism rules themselves**
  (motor latch, step, direction, refusal, clamp, side), D3.5 (the sense
  lines), D3.6, D4.2 (a write completes whatever the drive does), D4.3 and
  I-DM5, D4.5 (FLAG and its disclosed one-CCK EXTER latency), the whole of D5,
  D6, D7's behavioural obligations, and D8. **The boundary's own work is
  unchanged in every respect.** The word period stays **112 CCK** and must
  still equal `AM_CHIPSET_DSK_WSER_PERIOD`. C-DM11 and C-DM13 come out
  unchanged. `tests/check_bus_discipline.sh`'s participant lists are
  **unchanged**.

