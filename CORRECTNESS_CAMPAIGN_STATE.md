# CORRECTNESS CAMPAIGN — Persistent State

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

### A test's "undecoded opcode" must be derived (R0387 S-4)

Never a named constant. Every fixed sentinel of that kind rots, because
every opcode not decoded today is one that should be decoded in the
end. Two tests broke on this at R0387; both now ask the dispatcher.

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

### 5.4 Disclosed deviations and hypotheses still standing

Numbered deviations **X-P13, X-P14, X-C5, X-C7** and hypotheses **H-1,
H-3, H-M4, S-1, S-4** remain live; each is stated in its own release.
Convention **X-C2** — an execution consumed by an Address Error
publishes the *entry's* cost, not the instruction's — is why the
`cycles` column is not comparable for exception cases, and it is the
reason MOVEM.l's memory and cycles columns sit where they do.

**Status register divergences: 1,047 remain** (R0381). No statable rule
was found; deliberately left open rather than papered over.

**IR, PC and the undefined SSW bits of the group-0 frame are out of
scope on documentary grounds** — the manual calls the stacked PC
*"unpredictable"*. The frame's **defined SSW bits and access address
are both at 47,389/47,389 = 100%**.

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
