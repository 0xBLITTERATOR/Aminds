# CORRECTNESS CAMPAIGN — Persistent State

> **CLOSED AS THE ACTIVE STATE FILE, 2026-08-26.** Francesco opened
> the **Custom Chipset milestone**; the active state file is now
> `CUSTOM_CHIPSET_MILESTONE_STATE.md`, whose §2 indexes this file's
> §5.4 register with the R0404 deltas (H-M4 ground truth established,
> H-6 three-quarters discharged, H-9 limb 1 verified and limb 2
> corrected, Q1/Q2 answered as documented silences, P1-f resolved).
> This file stays as the register's full text and the campaign's
> history. The campaign's two open debts (the exception priority
> arbiter; H-M4's implementation half) carry forward there.

**Read this file first.** It is the resumption point for the work
currently in progress, the way `CPU_MILESTONE_STATE.md` and
`MEMORY_SYSTEM_MILESTONE_STATE.md` were for the milestones they
governed. Both of those are now closed history; this file is live.

Opened 2026-08-25 at Francesco's instruction, retroactively covering
R0359 onward. Non-normative: where this file and the Manifest, the
Roadmap, or an ADR disagree, **they win** (§11.1) — fix this file.

---

## 1. What this campaign is

Not a Roadmap milestone. It follows the **work** — making the MC68000
model correct against independent oracles — rather than a Roadmap
phase, under the autonomy grant Francesco gave on 2026-08-25:

> *"ok includiamo MCL68 per le verifiche e prosegui ad eseguire la
> sonda e ad implementare le fix eseguendo tutte le release che
> serviranno senza chiedere più il mio consenso."*

Explicitly unbounded in release count. Gate 0–5 discipline, ADR
boundary analysis, ground truth from the Authorized sources, and
complete release documentation are **not** waived — only the approval
pause between releases is.

### The one inviolable exception, which has no exceptions of its own

**Bare-Metal Target Validation on physical Raspberry Pi 4 hardware is
performed by Francesco alone. Never attempt it, never simulate having
done it, and stop and hand off cleanly when a release reaches that
step.**

Two releases have reached it: R0374 and R0375. Both were handed off and
both came back PASSED, with the captures recorded in their own
`host/validation_report*.md`.

---

## 2. Where the work stands

**Last frozen release: R0397** — the post-group-0 brief is CLOSED, §1–§6.

**Nothing is owed to Francesco.** All three items are closed:
ADR-0020 is **ratified** (2026-08-26, after the independent pass and its
nine conditions); the independent review pass **was run** (R0398, blind,
PASS WITH CONDITIONS); and the prefetch question is **deferred** by his
decision, with a reopening trigger recorded.

**Next action: Francesco's, and it is one question** — whether to open
the Custom Chipset milestone. The Custom Chipset milestone is
**prepared and not opened** — see
`releases/R0397_Campaign_Closeout_And_Chipset_Preparation/docs/custom_chipset_opening_plan.md`.

**Next action: R0390 — §3.2**: DIVU/DIVS (`sr` investigated separately;
the manual's maximum already published), and TAS quarantined citing the
corpus README. **Vector 5's unadded Table 8-14 "+" belongs to that
release** (R0388 specs/ S-1).

### Headline state of the model

| | |
|---|---|
| reference corpus | **317,500 cases, 127 families, 0 refused, 0 unparsed** |
| dispatch table | **1,514 rows**, 54,024 opcodes covered, 11,512 uncovered |
| host suite | `verify` — **25,447 PASS, zero FAIL** |
| MCL68 | runs to `ALL_DONE`; 16 quarantined assertions, each justified in place |

Every family in the corpus is now decoded. What remains is **agreement**
inside decoded families, not coverage.

---

## 3. The instruments, and how to run them

Everything below regenerates a number rather than trusting one written
in a document (§4.4, §30.11).

### Build and full suite

```
cmake --build build --target verify
```

Prefer whatever a recent release used successfully over inventing a new
invocation. `CMakeLists.txt` at the repo root is authoritative.

### Reference vectors — SingleStepTests/m68000

**Not committed** (~138 MB) and **not an Authorized source**. Decoded
corpus lives outside the repo; the sweep scripts take its directory as
an argument. `tools/fetch_vectors.sh` obtains it.

```
python3 tools/vecflat.py <family>.json > cases.flat
./build/am68k_vectors < cases.flat
```

Two properties of this corpus that cost real time to rediscover:

- its `pc` is MAME's `m_au`, which is **our pc + 4** (finding F-V3);
- transactions `r`/`w` are normal accesses, `re`/`we` are
  address-error accesses.

### MCL68 opcode suite

MIT-licensed, **vendored** at `tests/mcl68/Test_Suite.bin` (61,480
bytes). Success is `ALL_DONE` at `$F000`; failure is a branch-to-self.
Frontier ratchet: **1,611,724** instructions.

### Group-0 frame instrument

```
tools/frame_sweep.sh <decoded-v1-dir> [build-dir]     # ~73 s, all 127 families
tools/vecquery_frame.py <family>.json <ours> [--per-field] [--terse]
```

---

## 4. Standing rules this campaign established

These are conventions later releases must keep, not history.

### S-6 (R0367) — an oracle is a question, not a verdict

A divergence reported by MCL68 or by the reference vectors is a
**question**. Neither oracle outranks the MC68000 manual. Every fix
must be justified against the Authorized Technical Ground Truth first,
and a divergence the manual contradicts is recorded as a **disclosed
deviation** rather than "fixed" toward the oracle to raise a
percentage.

### Quarantine (R0370 S-6)

A quarantined assertion needs a written justification, **prints every
run**, and must be removed if it never fires.

### Derived conventions stay labelled (R0387 S-3)

Where the manual does not tabulate a value, the value published is
labelled a derived convention **at the point of use in the source**,
with what would overturn it. It must not quietly harden into a fact.
Live example: the Line A/F entry cost cell in
`timing_exception_entry_cell`.

### A test's "undecoded opcode" must be derived (R0387 S-4, amended R0402)

Never a named constant. Every fixed sentinel of that kind rots, because
every opcode not decoded today is one that should be decoded in the end.

**Amended at R0402.** The rule does not expire — its **source** changes.
ADR-0021 makes `am_cpu_execute_instruction` total over the opcode space,
so "ask the dispatcher for a rejection" finds nothing. The derivation is
now **"ask `k_opcode_table` for an opcode no row matches"**, which is
where coverage was always defined and which
`test_cpu_dispatch_index.c` already does.

R0387 wrote the instruction for this day into the tests themselves:
*"when this check one day FAILS because the 68000 model decodes all
65,536 opcodes, this test has outlived its subject and should be
deleted, not repaired."* One of the two was deleted on that instruction.
**The other was not, and the difference matters**: its subject was never
an undecoded opcode but ADR-0015 Decision 6, which does not expire, so
it was restructured onto an injected accessor failure. *Read what a test
is FOR before applying an instruction it carries.*

### An instrument may not drop a case silently (R0387 S-5)

Any case an instrument cannot parse **must be counted, and the count
printed unconditionally, including when it is zero**. A dropped case
leaves the denominator and makes every percentage above it wrong.
`am68k_vectors.c` hid five MOVEM.l cases for many releases this way.

### Analysis errors are recorded as a pattern (R0381)

Three false counterexamples were produced by analysis bugs, not model
bugs. Before reporting a divergence as real, check: is the filter
complete; is A7's frame delta what you assumed; is the width you are
computing at the width the corpus transaction actually used.

---

## 5. Open items

### 5.1 Decided by Francesco

- **The prefetch question (R0383 §6.3) — DEFERRED, 2026-08-26.**
  Francesco ruled *"non ora"*. This is a **deferral with a reopening
  trigger, not a rejection**, and the distinction matters: the question
  is architecturally live, it is simply not this project's next work.

  *What was decided.* Aminds does **not** model the MC68000's prefetch
  pipeline for now, and keeps disclosed simplification **S-1**.

  *What that costs, so nobody re-derives it.* 8,026 corpus cases across
  eight families (BSR, RTS, JMP, RTR, JSR, Bcc, DBcc, RTE) continue to
  place an odd-target address error one `am_machine_step` later than
  the corpus does, and the instruction-register word of every group-0
  frame continues to diverge. **Nothing about the exception itself
  differs** — same vector, same fault address, same status word, same
  fourteen stacked bytes, verified by direct execution at R0383. Only
  which step boundary contains it.

  *Why the cost is acceptable.* No historical Amiga software depends on
  which step boundary contains an address error. This is fidelity of
  attribution, not of behaviour.

  *What would reopen it.* Any of: the Visual68000-derived cycle-exact
  validation track, which compares per-cycle traces and would see the
  boundary; a chipset or DMA question that turns out to depend on
  instruction-fetch overlap; or Francesco simply changing his mind.
  Reopening means its own ADR, its own Gate 2, and very likely its own
  milestone — a pipeline is CPU state every instruction touches.

  *One thing a pipeline would still NOT fix.* The stacked **program
  counter** would keep diverging: the manual calls it *"unpredictable"*
  (R0378 Gate 0). A pipeline closes the IR word, not the PC words.

- **Consequence: §2 of the post-group-0 brief stays VOID permanently**,
  not pending. Its precondition was that R0379's Gate 0 had concluded a
  68000 detects an odd instruction address within the transferring
  instruction; R0383 concluded the opposite, and the residual question
  is now deferred rather than open.

### 5.2 Open Gate 0 items — recorded, deliberately not guessed

- **Does Kickstart 1.3 install handlers for vectors 10 and 11?**
  (R0387.) Unanswerable from the sources present: no RKM Exec material
  and no 1.3 ROM here, and static ROM inspection could not settle it
  anyway because Exec populates the vector table at run time. Closes
  with the RKM Exec material, or a real 1.3 boot in the Historical Boot
  milestone. Blocks nothing.

### 5.3 The remaining brief items, in the order the brief sets

- **§3.1 — DONE (R0388, R0389).** CHK's only real defect was cycles.
  BCHG/BCLR/BSET had **no defect at all** — the instrument was
  reporting disclosed maxima as divergences. ADD.w and AND.l reduce to
  two flagged cells needing a page image (below).
- **Those two flagged cells are CLOSED (R0390).** Francesco supplied
  Table 8-5 on 2026-08-26; it agrees with the PDF text layer 37/37 and
  confirms both values this model already published. The asymmetries
  are real: `ADDQ.W #imm,An` = 4(1/0) against `SUBQ.W #imm,An` = 8(1/0),
  and `ANDI.L #imm,Dn` = 14(3/0) against its siblings' 16(3/0). **Do
  not "correct" them toward the corpus** — see R0390 specs/ S-4.
- **That cell is CLOSED too (R0391).** Francesco supplied page images
  of Tables 8-2 and 8-3 on 2026-08-26; they confirm 216 of 216 printed
  cells and settle `MOVE.L (d16,PC),(xxx).L` at the printed **32(5/2)**.
  Its read count disagrees with both the table's structure and the
  physical access count, which give 6 — **left as printed on purpose**,
  because ADR-0014 Decision 1 defines r/w as the DOCUMENTED counts. A
  future need for the PERFORMED count is a new field, never a
  correction of this one (R0391 specs/ S-2).
- **Nothing is withheld any more.** Across all 317,500 corpus cases,
  every execution publishes a figure; `UNAVAILABLE` is zero.
- **Old §3.1 text, kept for the record:** Its brief figures did not reproduce;
  only `cycles` was a defect, and the other three columns were correct
  where the manual defines them. **Remaining: BCHG/BCLR/BSET
  cycles-only, then ADD.w/AND.l/MOVE.l cycles.**
- **Vector 5 (Zero Divide) carries the same unadded Table 8-14 "+"**
  that CHK's vector 6 did until R0388 — an identical one-line defect,
  deliberately left for the DIVU/DIVS release that owns it. Do not
  miss it (R0388 specs/ S-1).
- **§3.2 — TAS: DONE (R0392).** Its cycles were never a model defect;
  the corpus README disclaims TAS's read-modify-write timing. TRAPV,
  also disclaimed there, measures 2500/2500 and was deliberately NOT
  quarantined.
- **§3.2 — DONE (R0392, R0393).** The maximum was already published and
  is never exceeded. Vector 5's "+" is applied, closing the class — no
  other Table 8-14 row carries the marker. DIVU/DIVS `sr` was
  investigated and has **zero divergences on any defined bit**: every
  one is N and/or Z in an overflow case, where the manual says
  undefined. **DIVU 76.60% and DIVS 65.04% are not defect measurements
  and must not be "improved"** (R0393 specs/ S-5).
- **NEXT: §4's four recorded debts** — the exception priority arbiter,
  the H-3/F-13 slot grid, the H-M4 CIA E clock, and machine profiles
  (`AM_MACHINE_VIDEO_STANDARD`). Debts 2 and 4 are cheap and the brief
  says to settle them before the chipset opens. Then §5's bus trace
  instrument, then §6's chipset order.
- **§3.3 — finished, do not reopen.** ABCD/SBCD/NBCD V flag and BTST
  H-1 are closed on documentary grounds.
- **§4 — four recorded debts**: the exception priority arbiter; the
  H-3/F-13 slot grid; the H-M4 CIA E clock; machine profiles
  (`AM_MACHINE_VIDEO_STANDARD`). **Debts 2 and 4 are cheap and should
  be settled before the chipset opens.**
- **§5 — DONE (R0396).** Per-cycle trace with instruction boundaries in
  the stream, `am_bus_trace_compare` naming the first differing field,
  off by default, caller-owned storage, drops counted. Measured at
  19.52 ns/cycle off versus 20.85 on. **No hypothesis is settled by it**
  — H-2, H-3, H-6, H-7 remain event-accurate; gathering the evidence is
  separate work and is the natural next use of the instrument.
- **§6 — PREPARED, NOT OPENED (R0397).** Order: CIA A, CIA B, Agnus,
  Paula, Denise. Opening a milestone is a Roadmap decision and
  Francesco's. What is already in hand for each of the five is recorded
  in R0397's `docs/custom_chipset_opening_plan.md`.
- **§4's debts 1 and 3 remain OPEN, with triggers.** Debt 1, the
  exception priority arbiter, is CPU work for the release that lets
  interrupts, trace and address errors coincide. Debt 3, H-M4's CIA E
  clock, discharges naturally in the CIA release and not before.

### 5.4 The live register — hypotheses, disclosed simplifications, exceptions

**Reconstituted at R0400.** This section previously named nine items in
one sentence. It is the register the project's own §5.3 refers to when
it says *"H-2, H-3, H-6, H-7 remain event-accurate"* — items it named
in prose while omitting them from the enumeration meant to carry them.

**Derived from `MACHINE_TIMING_MILESTONE_STATE.md` and
`MEMORY_SYSTEM_MILESTONE_STATE.md` directly**, not copied from any
summary. Where a closed state file and this register disagree, **this
one is live and that one is history.**

#### Naming convention (R0400) — `DS-n` for simplifications, `Rxxxx-Sn` for spec items

`S-n` meant two unrelated things and collided inside this very file:
§5.4 wrote **S-4** for the MOVE-from-SR simplification while §5.3, a
few paragraphs above, wrote **"R0390 specs/ S-4"** for two confirmed
asymmetries in Table 8-5.

**From R0400: the four global disclosed simplifications are `DS-1` …
`DS-4`.** A release-local specification item is always cited with its
release — `R0390-S4`, never bare `S-4`.

Renaming four globals costs less than prefixing the dozens of
release-local items that already exist, and `DS` says what they are.
**Frozen release documents are not rewritten** (§36.2); the
disambiguation happens at the point of citation, which is what this
convention governs.

#### A. Machine Timing hypotheses

| ID | What it asserts (the convention in force) | Why a convention, not a reading | Discharge trigger |
|---|---|---|---|
| **H-1** | NTSC long lines alternate; line 0 of frame 0 is short. *Carrier changed at R0431 (ADR-0040): a free-running line flop, reset 0 — under LACE = 0 identical to the R0325 "odd vpos is long" rule, and under interlace the flop node004D's four-field pattern requires; the phase itself remains conventional* | the AHRM says "every other line" and never states the phase | a primary-source statement of the phase, or hardware evidence — the Custom Chipset beam-counter work (R0409, R0431) cannot reach it under LACE = 0, 262 being even (annotated 2026-09-04) |
| **H-2** | Bus cycles fall in the handler's own access order, each at the earliest grant; the remainder of the documented `n` is charged at instruction end | Section 8 tabulates **totals only** — placement appears nowhere | bus-trace evidence. **The instrument now exists (R0396)**; this is gatherable work, not a blocked one |
| **H-3** | A CPU access is granted at the first CPU-eligible (even) free slot at or after its start CCK; a mis-phased access waits exactly one CCK *[ADR-0036 A2 / C-BL22, R0496: one exception — an odd slot the blitter RELEASED (`blt_released`) is granted to the 68000; every other odd slot is still the grid's.]* | the AHRM says only that the CPU "must wait until its next available memory slot" | same as H-2. **R0396 records the wait count per grant**, which is exactly this quantity |
| **H-6** | *(no convention adopted yet)* Autovector IACK duration and E-clock phase | Table 8-14's 44(5/3) assumes a 4-clock IACK; the Amiga's is VPA/E-synchronised and the E phase is undefined at power-on | **the CIA release** — it is that release's own subject. Consult User's Manual §3.7, §5, Appendix B |
| **H-7** | IPL is sampled at the start of the step, the same CCK as the previous boundary *[AMENDED by ADR-0023 A2 (R0563), RATIFIED 2026-11-18: the reason is inaccurate (Figure 5-11, UM p.5-10, places the sample at the end of S4 of the last bus cycle; G0 t1 §2). H-7 now covers chipset-event level changes only ("sampled at the boundary CCK", kept, reason rewritten in A2.3 D-A2.3, trigger: bus-trace evidence). Register-write changes are CC-41 / R-IPL-LAT.]* | Figure 5-11 does not fix the point relative to the instruction's last bus cycle | bus-trace evidence; Figure 5-11 re-read at the CIA/interrupt work |
| **H-8** | The published cost of an Address-Error-consumed execution is **the entry cost alone** (convention X-C2) | Table 8-14 documents the entry; Section 8 documents totals for *completed* instructions; the pre-fault time appears nowhere | bus-trace evidence would show the aborted instruction's pre-fault cycles directly |

**H-8's illustration, corrected at R0400 (item D5).** The register
entry carried, from a R0352 Gate 3 correction: *"the originally-cited
`MOVE.L (xxx).L,(xxx).L` has no dispatch row in this codebase — no
memory-to-memory MOVE is decoded."* **That was true at R0352 and is
false now.** Verified by direct execution: `0x23F9`, `0x2090`, `0x22D8`
and `0x2119` all decode — R0361's generic `<ea>` layer closed the full
280-cell MOVE matrix, memory-to-memory included.

Either illustration now works. The tested instance stays
`ADDI.L #imm,(xxx).L` trapped on its destination read (14 word cycles =
28 CCK against a published 25), because it is the one an acceptance
test actually exercises.

*Why it went stale is worth more than the correction:* a **coverage**
fact was embedded inside a **timing** hypothesis, so a release that
changed coverage invalidated a sentence in a register nobody was
re-reading. **Rule (R0400): a hypothesis entry states its own subject
and cites coverage facts by reference, never by embedding them.**

**Discharged, recorded so they are not re-opened by mistake:**

- **H-4** (are ROM/fast accesses phase-aligned or unconditioned) —
  discharged at **R0356**, which adopted the UNCONDITIONED access class
  as its convention.
- **H-5** (exact refresh slot indices in `$00–$07`) — **answered at
  R0395**, by arithmetic rather than a re-reading: four slots, four odd
  positions, no freedom left.

#### A-bis. Registered at the v1.4 consolidation of the multi-core architecture

| ID | What it asserts (the convention in force) | Why a convention, not a reading | Discharge trigger |
|---|---|---|---|
| **H-9** | CIA TOD wiring: **CIA-B TOD counts horizontal sync** (machine-internal, derivable from Master Machine Time, never via the HAL); **CIA-A TOD counts the mains-derived power-supply tick** (historically external and asynchronous), modelled as a machine-time-derived fixed-period source with a stated phase convention | recalled knowledge — stated in `Aminds_Bare-Metal_Multi-Core_Exec` §16 and never verified against a primary source. Registered here on the R0403 review's condition 22, so nothing builds on it before discharge: **the §16 external-reference HAL path is conditional on this hypothesis** and is removed if CIA-A's source proves machine-internal | **the CIA release**, against the AHRM and the A500 schematics (§6.4). Same trigger family as H-M4 |

#### B. Memory System hypotheses

All open, each with its trigger.

| ID | Convention in force | Discharge trigger |
|---|---|---|
| **H-M1** | unmapped space behaves as the documented `UNMAPPED` class | an owner claims that window |
| **H-M2** | **no mirrors are modelled** — documented windows respond, everything else follows H-M1 | schematics admitted as a source by Francesco, hardware probing on the target, or Historical Validation *[R0565: re-decided for $080000-$1FFFFF by ADR-0016 A1, CC-46 (RATIFIED 2026-11-22, his Q2 a): chip RAM repeats there at address AND $7FFFF; every other window keeps H-M2]* *[R0584 FROZEN 2026-12-11: closed for the CIA block by ADR-0016 A2 (CC-49); open for every other window; the corners A13 = A12 stay UNMAPPED, rows R-CIA-CORNER-00/-11 in `SIMD_PATHS_MILESTONE_STATE.md`.]* |
| **H-M3** | the `DEVICE` placeholder convention | an owner claims that window |
| **H-M4** | the CIA pages are `UNCONDITIONED` | **the E clock — the CIA release** |
| **H-M5** | a write to ROM is silently ignored | a primary source showing otherwise |
| **H-M6** | the overlay maps the 256 KB ROM image at `$000000–$03FFFF` **once**, no repetition | evidence of mirroring |
| **H-M7** | the custom-register window is `ARBITRATED`, by inference | **has a failing observable**: R0356's 3-CCK pin (C8) |
| **H-M8** | disk takes the **three lowest** odd slots in `$08–$0F`, leaving `$0F` free | a legible reading of Figure 6-9 at that region, or the Paula disk release |

**H-M7 is the one to watch.** It is the only hypothesis here with an
observable that can actively fail rather than merely stay unconfirmed.

#### C. Disclosed simplifications (global)

| ID | Was | What is not modelled | Trigger |
|---|---|---|---|
| **DS-1** | S-1 | the 68000's fetch-ahead. Documented to exist (Section 8, Tables 8-9, 8-14) | **IMPLEMENTED (level-1) at R0425, FROZEN 2026-09-02** (ADR-0035). The opcode fetch is placed at the instruction tail on the R0395 grid (fresh-consume model); X-C1/STOP discharged. The 2-word-prefetch read-attribution half (X-P1/8/9/11/15/16) is an explicit **level-2 residual** (extension-from-queue / Visual68000), Francesco's scope decision. Done before the Blitter as planned |
| **DS-2** | S-2 | TAS's indivisible (locked) read-modify-write bus cycle. All seven memory forms do a plain read then a plain write | the Custom Chipset **arbiter** — trigger transferred by ADR-0015 Decision 12, because with no DMA participant a lock is unobservable |
| **DS-3** | S-3 | MOVEM memory-to-register's extra word | **NOT prefetch (corrected 2026-09-02, R0425 Gate 2 C1):** R0347 §5 established this extra word is a hardware behaviour of the MOVEM transfer loop, not instruction prefetch (X-P12). It does **not** discharge with DS-1; it discharges only when the MOVEM transfer loop is modelled. The earlier "prefetch class; discharges with DS-1" label was wrong. |
| **DS-4** | S-4 | MOVE from SR's documented access shape (exception entry X-P14) | **NOT prefetch; ALREADY DISCHARGED (corrected 2026-09-02, R0425 Gate 2 C1):** R0349 §7 established X-P14 as a two-handler inconsistency, neither prefetch nor a manual artefact; **R0379 (FROZEN 2026-08-25) repaired it.** It neither discharges with DS-1 nor is still open. The earlier "prefetch class; discharges with DS-1" label was wrong. |

#### C-bis. Registered at R0402 by ADR-0021's Gate 2 review

Four items the review surfaced that R0402 deliberately did **not** fix,
each with explanation, impact and path (§24.3).

| ID | What | Impact | Path |
|---|---|---|---|
| **G-1** | **16 opcodes are OVER-decoded**: `44C8`–`44CF` (`MOVE An,CCR`) and `46C8`–`46CF` (`MOVE An,SR`). Both are illegal — those instructions take **data** addressing modes, which exclude `An`. Cause is in the header: each `MOVE to CCR` handler is a copy-adaptation of its `handle_movea_w_*` counterpart, and `MOVEA.W` legitimately takes `An`, so the restriction was never applied. Confirmed independently: the corpus's `MOVEtoCCR`/`MOVEtoSR` families skip exactly those blocks | 16 encodings execute where hardware traps — **the opposite direction from ADR-0021**, which is why that release does not touch them | its own release; §6.5 keeps it out of R0402. **The covered/uncovered boundary does not track the ISA exactly, and no document may imply it does** |
| **G-2** | **X-C8 is labelled `CONVENTION` here and published `EXACT` in code.** Vector 4's cell is genuinely tabulated so ADR-0021 Decision 3 is unaffected; vectors 10/11's is the derived one | a derived convention reads as a fact in one of its two homes | the register's own correction |
| **G-3** | **The R0366 restore-hole's failure shape got worse at R0402.** Was "every opcode reports `NOT_IMPLEMENTED`" — loud. Now "every opcode raises vector 4" — a machine that appears to run while trapping forever | none today: the guard stands and the hole is unreachable | annotated in ADR-0018; revisit if the guard is ever touched |
| **G-4** | **The odd-SSP double fault.** `am_cpu_raise_exception` pushes to an odd SSP and completes; there is no double-bus-fault/halt | pre-existing and unchanged, but R0402 routes 11,512 more encodings into that path | the exception priority arbiter (Debt 1), which is where halt semantics belong |

#### D. The per-form exception list

Three classes, defined in R0326's `specs/instruction_timing_semantics.md` §8.

- **Class C — numbered conventions** (`kind = CONVENTION`):
  **X-C1** (STOP), **X-C2** (executions consumed by an Address Error —
  hypothesis H-8, and the reason the `cycles` column is not comparable
  for exception cases), **X-C3**/**X-C4** (MOVEM's two, R0347),
  **X-C5** (RTR, R0353), **X-C6** (the odd-`n` refusal invariant),
  **X-C7** (autovector entry cost, R0353), **X-C8** (**registered
  R0388** — Line 1010/1111 emulator entry cost, 34(4/3), derived
  because Table 8-14 has no row for either vector).
- **Class M — tabulated maxima** (`kind = MAXIMUM`): DIVS/DIVU, the
  starred Table 8-8 bit-manipulation register forms, MULS/MULU.
  **Corpus-wide, no published maximum is ever exceeded** — 0 in
  317,500 cases, visible only since R0389 taught the instrument to
  check the bound instead of equality.
- **Class P — documented counts this model does not reproduce**
  (`kind` stays EXACT): **X-P1 … X-P16**. **Most** entries are a
  consequence of **DS-1**: the documented `n` is published and charged
  exactly, and only the *actual* access stream differs, by the
  fetch-ahead the model omits — and those discharge when DS-1 is
  implemented (R0425). **Corrected 2026-09-02 (R0425 Gate 2 C1): the
  class is NOT one single DS-1 debt.** Three members have distinct,
  non-prefetch roots and do NOT discharge with DS-1: **X-P7** (S-2, TAS
  locked RMW — R0340 §7), **X-P12** (S-3, MOVEM transfer loop — R0347
  §5), and **X-P14** (S-4, a two-handler inconsistency already repaired
  at R0379). The prior "whole class discharges when DS-1 is
  implemented / one debt not sixteen" claim over-reached across these
  three roots.

**Status register divergences: 1,047 remain** (R0381). No statable rule
was found; deliberately left open rather than papered over.

**IR, PC and the undefined SSW bits of the group-0 frame are out of
scope on documentary grounds** — the manual calls the stacked PC
*"unpredictable"*. The frame's **defined SSW bits and access address
are both at 47,389/47,389 = 100%**.

*[R0565: the stacked PC is in scope since R0565 (UM 6.3.9.1's 2-10 bytes), ADR-0011 A1 (CC-47, RATIFIED 2026-11-22): a data-access Address Error stacks X + 2 + E; the instruction-fetch case keeps the odd fetch address (R-AE-FETCHPC).]*

---

## 6. Architectural state

All ADRs are **Accepted and ratified**; **none is pending Francesco's
ratification**. ADR-0005 is Superseded; **ADR-0019 was WITHDRAWN
(2026-08-25) after failing Gate 2** — its central claim did not
survive.

The ratified reference machine: **512 KB chip RAM + 512 KB A501
trapdoor slow RAM at $C00000–$C7FFFF, no fast RAM, Kickstart 1.3 as the
Historical Boot target.** The 1 MB Fat Agnus option was **deliberately
rejected** — part of the 1.3-era library assumes 512 KB of chip RAM.
Do not propose enlarging chip RAM.

Manifest **§4.3.1 was amended 2026-08-25** to add the Arm ARM (DDI
0487) and the BCM2711 ARM Peripherals document, **for host-platform
questions only** — they are not authority on 68000 or Amiga behaviour.

---

## 7. Release ledger, R0359 → R0387

| | |
|---|---|
| R0359–R0364 | first 68000 execution host; MOVE matrix; generic `<ea>` layer (ADR-0017); timed guest; measurement honesty; build repair |
| R0365–R0366 | direct dispatch index (ADR-0018) and its restore hole |
| R0367 | reference vector track adopted — **S-6** |
| R0368 | BTST immediate, Scc memory |
| R0369 | MCL68 adopted as a standing instrument |
| R0370–R0373 | decimal correction; side-effect investigation; vacuous assertion removed; SR reserved bits |
| **R0374–R0375** | **Raspberry Pi 4 — first machine-model execution on the reference platform, validated by Francesco. Both PASSED.** |
| R0376–R0377 | boot trace diagnostics; target performance measurement |
| R0378–R0385 | the group-0 frame campaign — instrument, MOVE-from-SR destination read, PC-relative function code, SR commit ordering, long-access first cycle, odd-target fault boundary, PC-relative program space, A7 disclosure |
| R0386 | decode gaps — `An` as source, AND's `(d16,PC)` |
| **R0387** | **Line 1010 / Line 1111 emulator traps; corpus refusals to zero** |
| R0388 | CHK's trap cost gains Table 8-14's "+"; X-C8 registered |
| R0389 | cycles column compares by KIND; DIVS overflow publish restored |
| R0390 | Table 8-5 confirmed 37/37; 202 timing constants re-derived; 2 flagged cells closed |
| R0391 | Tables 8-2/8-3 page-verified 216/216; F-10 closed; corpus UNAVAILABLE to zero |
| R0392 | oracle quarantine register; TAS to 100%, TRAPV measured and NOT quarantined |
| R0393 | vector 5's Table 8-14 "+" applied; DIVU/DIVS sr investigated, no defect |
| R0394 | machine profiles; ADR-0020 (ratified at R0399) |
| R0395 | fixed DMA slot grid from AHRM Figure 6-9; F-13 closed, H-5 answered, H-M8 registered |
| R0396 | bus trace instrument: per-cycle trace + divergence compare, off by default |
| R0397 | brief closed §1–§6; Custom Chipset prepared, not opened |
| R0398 | ADR-0020's independent Gate 2 pass run blind: PASS WITH CONDITIONS, all nine applied |
| R0399 | profile `name` removed (the stricter repair); **ADR-0020 RATIFIED 2026-08-26** |

Identifiers are **sequential and permanent** (§10.1) — never reused,
even for an abandoned release. Note that the group-0 campaign ran as
R0378–R0385, not the R0374–R0379 its brief assumed, because those
identifiers were already spent on the Raspberry Pi 4 work.
