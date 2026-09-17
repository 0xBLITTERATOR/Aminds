# ADR-0061 Amendment A1 — Gate 2 attempt 1, disposition

**Review:** blind, `gate-architecture-review` on Opus 5, against commit
`279da864`, on **revision 1**. Verdict **PASS WITH CONDITIONS** — one blocker,
five conditions, five minors. Reproduced verbatim in
`gate2_review_attempt1.md`.

**Every finding was verified by the orchestrating session before being applied.
All eleven were valid. None was rejected.** They are applied as **revision 2**.

---

## What the reviewer established by its own work, not by inheritance

This is the part that matters most, because the design rests on a property
nothing running can assert:

- **The closure for PB0–PB3 — verified by an independent sweep.** `prb`, `ddrb`,
  `crb` and `port_b_input` are assigned **only** inside `am_cia.c`; there is no
  whole-struct copy or `memcpy` of an `am_cia_t`/`am_chipset_t` anywhere in
  `src/` — the one blind spot that would have broken the sweep; `port_b_input`
  has no setter; `am_cia_write` has exactly one `src/` caller; `am_cia_reset` is
  reached only through `am_chipset_reset`, whose callers are the two known
  paths. It also checked something the session had not: a 16-bit CIA access
  decomposes into two byte writes and `cia_for_cycle` selects CIA-B only on even
  bytes, so **one word access can never produce two port-B writes**.
- **PB7's asymmetry — verified.** `AM_DRIVE_PIN_MOTOR` is read at exactly one
  place, `am_drive.c:729`, inside the `!sel0_prev && sel0_now` branch;
  `prev_pins`'s PB7 bit is stored and **never consumed**. Its verdict: *"A1's
  asymmetry is right and is the single most important clause in the
  amendment."*
- **Exactness — derived case by case**, including the frozen-phase and motor-on
  cases, DRESB with the motor on and off, `am_machine_reset`, and the
  deselected-while-spinning case. It also confirmed the `t = now + 1` anchor
  from the bus's own ordering, and established that two events between two ticks
  **cannot arise**, because every CIA write is an ESYNC cycle of 5–9 CCK fully
  elapsed before the write lands.
- **All five AHRM citations verified verbatim** in the node cache — which
  matters because §6.4 makes a misattribution blocking.

## Blocker

| id | session's verification | disposition |
|---|---|---|
| **B1** (§6.4) | **Confirmed, and it is the session's own.** R0454's committed logs give `busy+output` **125 / 130 / 130**; **118 is R0444's** (`01-R0444_target.log:58`), pinned as ADR-0052 C1's baseline and dated before R0447 and R0454 changed the output sinks — so the *output* half of `busy+output` is a different configuration and the "identical workload" claim did not hold for the low bound. Worse, the evidence file cited `03-`, `05-` and `07-R0454…_ks_target.log`, which contain **zero** occurrences of `R-PO`: the figures live in `04-`, `06-` and `08-` | **Repaired by sweep**, not by the reviewer's file list: five artifacts (the amendment, the evidence file, the Gate 0 record, the release document, the live register) plus the log citations. The control sweep is clean. **The decision does not move** — against the true band the loss is *larger*, not smaller |

## Conditions

| id | session's verification | disposition |
|---|---|---|
| **C1** | **Confirmed, and wider than revision 1 admitted.** Verified at HEAD: the drive-tick call is `am_bus.c:127-132` not `:96-98`; `am_drive_flush` is `am_machine.c:585` not `:509-519`; `am_bus_drive_attach` is `:132` not `:524-540`; `am_chipset_disk_sense` is `am_chipset.c:3415` not `:3272`; the `_Static_assert` is `main.c:171` not `:150`; `lead_min5_us` is `main.c:837` not `:895-907`; the sense call is `am_memory.c:599-600`; the Kickstart guards are `main.c:285`/`:959` not `:848` | **Applied**: all nine corrected in one pass, and the amendment now states that anchors it does not touch are **not** claimed swept — the enumerate-versus-sweep distinction the project's own blast-radius rule requires |
| **C2** | **Confirmed.** *Future implications* still offers event-driven sampling as future work; Decisions items 6 and 7 ratify the per-CCK tick and enumerate the public surfaces A1 adds five to | **Applied**: both joined the amend-set. §24.2 requires the redefinition to be **declared**, and A1's own headline claim is that its blast radius is exactly what it says |
| **C3** | **Confirmed, and the failure mode is new.** `UINT64_MAX` is not what zero-initialisation produces: a zero-filled drive attached without `am_drive_init` has `next_boundary_cck == 0` and `motor == 0`, and `am_bus_drive_attach` then sets a valid `trk_len` so the `NOT_INITIALIZED` guard stops firing — the compare matches at master clock 0 and the boundary **arms a stopped drive**, silently and for ever, where the per-CCK model failed loudly on every tick | **Applied**: `am_drive_word_boundary` refuses when `motor == 0`, and site A does **not** discard that status. Closed in the amendment, not left to Gate 3's discretion |
| **C4** | **Confirmed by count.** `am_cia_reset(` appears **seven** times in `src/` — two real calls (`am_chipset.c:1000` CIA-A, `:1004` CIA-B) and five in comments — so the clause **would have failed on the unmutated tree** | **Applied**: both clauses rewritten as *"one enclosing function"*, comments stripped before matching as `check_bus_discipline.sh` already does. A guard that fails green gets relaxed under pressure, which is how a structure check dies |
| **C5** | **Confirmed.** R0467 was opened under §28.3 **as** the D8-margin finding; in the fork's middle branch it would freeze with its titular finding implicitly closed | **Applied**: the finding is **transferred, not closed**, and Gate 5 opens the successor §28.3 row rather than let the ledger imply the margin was recovered |

## Minors

All five applied: the DRESB row qualified for the motor-off case (read alone it
computed `UINT64_MAX − (now+1)` truncated to `uint8_t`); the
`cost_reading_configuration.md` path given its release prefix; "five changed
public surfaces" disambiguated into **five entry points plus D3.1's three field
changes**; `test_disk_drive.c:487` → `:484`; and D3.6's historic anchors noted
in C1's sweep so a future reader is not sent to the wrong place.

## What the reviewer recorded in the amendment's favour

- **The genuinely new architecture, named more precisely than A1 did:** the
  project's **first self-scheduling participant** — a device that names the
  colour clock at which it next wants to be entered, so the bus stops being the
  sole owner of "who runs when"; a **second, mutating edge** in the
  Memory → Bus → Drive direction, where today only a `const` getter travels; and
  a correctness argument that is a property of **where code sits**, load-bearing
  for behaviour for the first time.
- **§7.3 respected, and Maintainability's hit declared rather than hidden**: a
  changed signature, a sentinel that is not zero, and a correctness argument
  living in a shell script.
- **No new ADR needed, as a conclusion**: D4.6 pre-declared this exact fallback,
  its constraints and its trigger, and splitting the scheduling rule out would
  put D3.2's reset table and the rule maintaining it in two documents.
- On the bar: *"This does **not** let the release discharge on a criterion it
  cannot fail"* — RTF-3 must move 104 → ≥ 115, an 11-point gain against a cost
  model predicting ~25.

**Recommendation adopted:** apply B1 and C1–C5, then take revision 2 to
Francesco. **R0467's Gate 3 may not open before he ratifies it.**
