# R0416 — Disk DMA

**Status:** FROZEN — **Date:** 2026-08-28 — **New ADR:**
ADR-0031 (Proposed) — Gate 2 via `gate-architecture-review`;
Gate 3 escalation per rule 13.

## Scope

The disk controller on the fixed grid's three disk slots (their
first consumer): the double-write arming interlock, the named
drive boundary (this release's test seam; the ADF layer will EXTEND it — M-9), read/write DMA
with WORDSYNC/resync, DSKBYTR/DSKDATR, the two interrupts, the
two documented hardware bugs recorded-not-modeled. NO drive, NO
medium, NO ADF (triggers intact).

## Gate history

- **Gate 0 (2026-08-28):** record under the protocol — 90-node
  union dispositioned, F-DK1…F-DK8.
- **Gate 1 (2026-08-28):** ADR-0031 + design. Gate-1 verification
  shown: NO existing test writes DSKLEN (sweep: zero hits), so
  the interlock keeps every existing DMACON.DSKEN write inert by
  construction. *(Corrected at Gate 2: this sweep missed READ
  selects — see the attempt-1 entry; one witness casualty exists.)*
- **Gate 2, attempt 1 (2026-08-28): FAIL** — five blockers; the
  decisive B-1 is structural: the chipset's storage view is CONST
  (ADR-0026 D4's explicit decision) and this is the model's first
  memory-WRITING channel — **the write-path choice (fold into
  R0416 amending ADR-0026 D4, vs a preceding corrective) is
  FRANCESCO'S, pending**. B-2 DSKBYTR's read-effect route
  (strobe-shaped, applied); B-3 the DMACON run condition
  (applied); B-4 the binding spec (written at B-1's resolution —
  it must state the write path); B-5 the $DFF008 witness casualty
  (silent rot; claims restated everywhere, the test edit at
  Gate 3). M-1…M-8 (SRC-7, the per-bug reasons, the contract
  claim deleted, the M-4 merge, CC-26, the ungated input path,
  CC-27, M-8's disclosure) and m-1…m-8 applied. Report archived.
- **Gate 1 line, corrected per B-5:** the "no casualty" claim was
  too narrow — reads of the seven new selects were unswept; one
  silent-rot witness exists ($DFF008), repaired at Gate 3.
- **Gate 2, attempt 2 (2026-08-28, scoped): FAIL** — the fold's
  accounting: B-6 the cascade deeper than declared; B-7 the
  amendment surface wider (ADR-0015 D2(b), ADR-0022, the header
  contract block — all amended in place at rev 3); B-8 CC-27's
  "unsourced" premise FALSE (node0060 defines ER; the silent-grep
  cause became the guide's A-iv-bis); B-9 the witness pinned
  ($DFF1F6); B-10 the re-arming assertions. Francesco's option (A)
  confirmed viable: the de-consted tree built and ran 133/133.
  Applied as rev 3. Report archived.
- **Gate 2, attempt 3 (2026-08-28, scoped): FAIL** — B-11 the
  cascade is FOURTEEN signatures (minimal closure; attempt 2's
  seven was its own miscount — 26,908/0 re-confirmed on the
  minimal fold); B-12 B-8's repair had missed the design's two
  copies; B-13 the Consequences bullet and the ADR-0026 note
  carried retracted claims. M-18…M-22 (check-4 scope pinned to all
  of src/machine/; the witness ground corrected to the manual's
  own RESERVED rows — exactly twelve never-listed offsets),
  m-17…m-20 (including the SECOND rot-prone witness at $DFF180,
  named for the Denise release). Applied as rev 4. Report
  archived.
- **Gate 2, attempt 4 (2026-08-28, scoped): PASS WITH
  CONDITIONS** — the fourteen-signature enumeration verified exact
  in both authority documents (the reviewer re-derived both
  inherited numbers rather than trusting them: the fourteen
  against the four public headers, the twelve never-listed offsets
  against node0060 — third derivation); B-12/B-13 verified
  repaired. Four one-line conditions (the last "SEVEN" surviving
  ACROSS A LINE BREAK in S-6 — invisible to line-based grep, the
  guide gains A-iv-ter; the revision labels; the attempt-3 status
  entry; check (4) excluding am_memory.c and matching call sites)
  + m-21/m-22, all applied. ADR-0031: **Accepted subject to
  ratification**.
- **Gate 3 (Opus, rule 13, 2026-08-28): COMPLETE.** Acceptance tests
  written before implementation (Sec 5.1/5.5). `verify` **27,017 PASS /
  0 FAIL** (baseline 26,908; delta +109 = test_disk_dma's 108 checks +
  check_bus_discipline's new check-(4) line). Every prior suite is
  check-for-check identical: exactly ONE line in the whole corpus
  differs, the reported witness repair. `check_bus_discipline.sh`
  reports FOUR checks, all green.
  - **The fold, as specified:** the FOURTEEN signatures and nothing
    else. Non-comment diff = 14 signature lines + the one new writer
    (`am_chipset.c` `dsk_tick`, the single
    `am_memory_storage_write16` call site in `src/machine/`) + the
    READ_EFFECT routing in `am_memory.c`. ZERO casts added, ZERO call
    sites edited. The four inherited engines (`bpl_tick`, `cop_tick`,
    `spr_tick`, `aud_tick`/`aud_service`) keep `const struct am_memory
    *` — minimal closure, confirmed. The untimed READ trio
    (`am_memory_storage_read8/16/32`) keeps its `const` too, so
    observation (Sec 15.7) still has a provably read-only path.
  - **Check (4) added**, scope exactly as M-19+M-25 pin it: sweeps
    `src/machine/*.c` excluding `am_memory.c` (defining TU) and
    `am_chipset.c` (the licensed writer), comments stripped as check
    (3) does, call shape matched. It reports on its OWN result, not the
    script's, so an unrelated failure cannot swallow its line.
  - **Witness repair (B-5/B-9), count-preserving:** `test_agnus_skeleton.c`
    :1077 → the probe moved from `$DFF008` to `$DFF1F6` and its label
    corrected ($008 is DSKDATR, not "DSKPTH's low word"). One CHECK
    before, one CHECK after. The $DFF180/COLOR00 witness at :1073 is
    deliberately untouched — it is Denise's (m-20).
  - **RULE-14 DEVIATION, ONE, OWED TO GATE 4 — ADR-0031 D1 says NINE
    scalars; the implementation has TEN.** `dsk_datpend` ("the buffer
    holds a word the transfer has not moved yet") is structurally
    required by D3's own text: "accepted words land in `dsk_dat` and
    are written to chip RAM at the channel's next fixed slot" needs the
    model to know the buffered word has not moved, or one arrival would
    be written at three slots per line, and CC-26's "a word arriving
    before the buffered one moves OVERWRITES it" would have no
    "before". None of D1's nine can carry it: `dsk_dat` holds the datum
    and every 16-bit value is legal, so no sentinel exists; `dsk_byt`
    is DSKBYTR's flag, which a program's own read clears (node0193), so
    using it would make a DSKBYTR read silently drop a DMA word — a
    coupling no source states. ONE field, ONE meaning, BOTH directions
    (read: waiting for RAM; write: waiting for the drive). This is
    R0413's `aud_datpend` in the same struct one release earlier,
    exactly: found at Gate 3, recorded not silently made, D1 amended at
    Gate 4. **Owner: Gate 4. Trigger: fired — the amendment is owed
    before freeze.**
  - **Two test-authoring bugs found and fixed, recorded not silently
    corrected** (both in the suite, neither in the model): (i) the
    absent-drive assertion expected DSKBYTR empty on a freshly reset
    machine, but DSKSYNC and the buffer are both 0 there, so WORDEQUAL
    reads TRUE by the model's own rule — the comparator's answer, now
    asserted explicitly so nobody "fixes" it; (ii) the trace recorder
    sampled DSKSYN as a per-colour-clock edge, and it never fired,
    because the input path raises it synchronously inside
    `am_chipset_disk_input`, OUTSIDE any colour clock — the edge is now
    sampled at the feed, and the per-CCK probe is kept with its silence
    asserted (`syns_in_cck == 0`), which is why that path re-derives the
    level itself.
  - **Sweeps re-run at Gate 3:** zero DSKLEN writes anywhere outside
    this release (Gate 1's claim holds); reads of the seven new
    addresses in existing tests — the single B-5 casualty and no
    second; one `am_memory_storage_write*` call site in `src/machine/`.
    The TWELVE `machine_state_equal` definitions needed no edit
    (verified: no test file but `test_agnus_skeleton.c` is in the
    diff); `test_disk_dma`'s is the THIRTEENTH.
  - **Bare-Metal Target Validation: NOT PERFORMED and not simulated.**
    It is Francesco's alone. What this release will eventually need
    there: the `build-rpi4` tree rebuilt against the fourteen changed
    signatures (four public headers moved), and a confirmation that the
    disk channel's three fixed slots and the new non-const threading
    behave identically on the ARM64 target — no new HAL surface is
    introduced, so the expected scope is a rebuild plus the standing
    per-component check, not new target-side machinery.
- **Gate 4:** next — and it OWNS the D1 amendment above.

- **Gate 4 (2026-08-28, independent confirmation):** `verify`
  re-run: **27,017 PASS / 0 FAIL** (26,908 + test_disk_dma's 108 +
  check (4)'s line); four discipline checks green; the engines'
  const-ness verified per-line (`bpl/cop/spr/aud_tick` keep
  `const struct am_memory *`; only `dsk_tick` is non-const); the
  untimed READ trio stays const (the §15.7 observation path
  provably read-only); exactly one changed line across all prior
  suites — the reported witness repair (111/111 preserved). **The
  one rule-14 deviation adjudicated and ACCEPTED: `dsk_datpend`,
  the TENTH scalar — D1 amended (the R0413 `aud_datpend`
  precedent, same shape: found at Gate 3, recorded not silently
  made, amended at Gate 4).** The two test-authoring findings
  accepted as recorded (the WORDEQUAL-true-at-reset comparator
  answer asserted against future "fixes"; DSKSYN as a
  feed-synchronous edge with the per-CCK silence asserted).
- **Gate 5 (2026-08-28): FROZEN.** ADR-0031 awaits Francesco's
  ratification.
