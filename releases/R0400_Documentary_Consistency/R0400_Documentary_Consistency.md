# R0400 — Documentary Consistency

**Status:** FROZEN — **Date:** 2026-08-26 — **New ADR:** none.

**Identifier substitution, recorded as the prompt requires.** This
release was specified as R0399. **R0399 was consumed the same day** —
the machine-profile `name` field removed and ADR-0020 ratified — so
this takes R0400 on Francesco's instruction, and prompts 02, 03 and 06
take R0401, R0402, R0403. Manifest §10.1: never reused.

**What was read.** `CLAUDE.md` and `CORRECTNESS_CAMPAIGN_STATE.md` in
full — they are the subject. Manifest §24.3, §28.3, §30.9, §33.7,
§35.2, §36.2 and §35.8 at the named sections. `CONCURRENT_RELEASE_PROTOCOL.md`
and R0398 skimmed for shape. `MACHINE_TIMING_MILESTONE_STATE.md`'s
hypothesis register and `MEMORY_SYSTEM_MILESTONE_STATE.md`'s inherited
inputs in full — D3 required deriving from them rather than from the
prompt.

## 1. Why this is a release

Manifest §30.9: *"Documentation inconsistency is considered an
engineering defect."* §35.8 makes project artifacts, not conversational
memory, the sole basis of continuity. Six defects sat in the documents a
session reads **at the moment it begins**, which is the worst place for
them: they do not mislead a little, they orient wrongly from step one.

`git diff` on `src/`, `include/`, `tests/` and `CMakeLists.txt` is
**empty**. Precedent: R0383, which froze the same way.

## 2. The six

### D1 — README pointed at R0002, 398 releases stale

Replaced, and **not with a corrected release number.** A "Current
Release" line must be hand-edited every release, so it will be wrong
most of the time — it had been wrong for 398. It now points at the
**active state file**, which is updated at every freeze anyway and is
what a reader actually needs.

This is the same lesson R0387 learned about test sentinels: *a pointer
that cannot go stale beats a pointer that is correct today.*

### D2 — `CLAUDE.md` contradicted itself in five places

All five corrected. The prompt's claims were verified rather than
taken: `CONCURRENT_RELEASE_PROTOCOL.md` **is** at `docs/guides/`, and
`.claude/settings.json` **does** contain only a `permissions` block.

The structural point matters more than the five patches. **Four of the
five went stale for one reason**: they named the active milestone
somewhere other than the single line that is supposed to be updated
when it changes. So the repairs do not name a file — they say *"the
active state file named in item 1"*. A document that names its own
active state in two places will eventually disagree with itself, and
this one did.

The "Machine Timing design-phase model override (CLOSED)" section is
**kept**, as instructed. It is correctly marked as retained for the
record.

### D3 — the live register was nine names in a sentence

`§5.4` listed nine items. The same file's `§5.3` says *"H-2, H-3, H-6,
H-7 remain event-accurate"* — naming in prose what the register omits.

**Derived independently, and the derivation disagrees with the
prompt's table.** The prompt said so itself and asked for exactly
this. What it missed:

- **Six Memory System hypotheses — H-M1, H-M2, H-M3, H-M5, H-M6,
  H-M7 — are live and were in neither the old §5.4 nor the prompt's
  table.** H-M7 is the one to watch: it is the only hypothesis in the
  project with an observable that can actively *fail* rather than
  merely stay unconfirmed (R0356's 3-CCK pin, C8).
- **H-4 and H-5 are discharged**, and nothing said so. H-4 at R0356;
  H-5 at R0395, by arithmetic.
- The exception list is **three classes with sixteen class-P entries**,
  not the four names the prompt listed. And class P is **one debt, not
  sixteen**: every entry is a consequence of DS-1, so the whole class
  discharges when prefetch is implemented.

§5.4 is now a register: what each item asserts, why it is a convention
rather than a reading, and its discharge trigger.

### D4 — `S-n` meant two things, and collided inside one file

§5.4 wrote **S-4** for the MOVE-from-SR simplification; §5.3, a few
paragraphs above, wrote **"R0390 specs/ S-4"** for two confirmed
asymmetries in Table 8-5.

**Convention adopted: `DS-1` … `DS-4` for the four global disclosed
simplifications; a release-local item is always cited with its release
(`R0390-S4`), never bare.** Renaming four globals costs less than
prefixing the dozens of release-local items that exist, and `DS` says
what they are. Frozen documents are not rewritten (§36.2) — the
convention governs new writing and citation.

### D5 — H-8 asserted something that had become false

The entry carried, from a R0352 Gate 3 correction: *"no memory-to-memory
MOVE is decoded."*

**Verified, not taken on the prompt's word.** Executed directly:
`0x23F9`, `0x2090`, `0x22D8`, `0x2119` — **all four decode.** R0361's
generic `<ea>` layer closed the full 280-cell matrix.

Corrected. The tested illustration stays `ADDI.L #imm,(xxx).L`, because
it is the one an acceptance test exercises.

**Why it went stale is the finding, and it earns a rule.** A
**coverage** fact was embedded inside a **timing** hypothesis, so a
release that changed coverage silently invalidated a sentence in a
register nobody re-reads. *A hypothesis entry states its own subject
and cites coverage facts by reference, never by embedding them.*

### D6 — R0398's new rule lived only in a frozen document

Carried into `docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`: **for a
release whose ADR introduces genuinely new architecture, the
independent Gate 2 pass precedes the freeze.**

Stated as a rule, not as R0398's narrative — with the reason (freezing
first *narrows what the pass can recommend*), the scope limit (only
Gate-0-flagged releases; proven-pattern releases still need no
independent pass), and what to do when a reviewer cannot be obtained.

## 3. Completion Ledger

| Item | Requested | Status | Evidence / Reason | Reopening trigger + owner |
|---|---|---|---|---|
| D1 | README current-release pointer | **DONE** | `README.md`: the block now points at `CORRECTNESS_CAMPAIGN_STATE.md` | — |
| D2 | CLAUDE.md, five contradictions | **DONE** | D2.a–D2.e all corrected; four now say "the active state file named in item 1" | — |
| D3 | Live hypothesis register reconstituted | **DONE** | `§5.4`: 6 H-, 8 H-M-, 4 DS-, 3 exception classes, each with a trigger. Derived from the two closed state files | — |
| D4 | `S-n` namespace convention | **DONE** | `§5.4` naming subsection: `DS-1…DS-4` global, `Rxxxx-Sn` local | — |
| D5 | H-8 false statement | **DONE** | verified by executing four opcodes; entry corrected, and the embedding rule added | — |
| D6 | R0398 Gate-ordering rule relocated | **DONE** | `CONCURRENT_RELEASE_PROTOCOL.md`, new closing section | — |

**Six of six DONE.** No PARTIAL, DEFERRED, REJECTED or SUPERSEDED.

### Found while working, not in scope

1. **`CLAUDE.md`'s pinned-memory block names the Memory System
   milestone as the last ratified configuration.** Accurate, but it
   sits above a bootstrap that now points elsewhere. Not a defect;
   noted because the next person to touch `CLAUDE.md` will wonder.
   *Proposed owner: whichever release opens the Custom Chipset
   milestone.*
2. **Confirmation for prompt 02, not fixed here as instructed:** stale
   figures do exist in source comments — R0398 found two in
   `src/hal/rpi4/` and static-asserted them. That is the shape prompt
   02 is looking for, and the assertion is the pattern that works.
3. **`H-M2` is absent from the Memory System state file's own
   enumeration** of open hypotheses, though it is covered by the
   "H-M1…H-M7" range and defined in R0354's research document. It is
   live and now enumerated in §5.4. *A range is not an enumeration —
   the same failure D3 exists to fix, one file over.*

## 4. Acceptance

| # | criterion | result |
|---|---|---|
| 1 | no change to `src/`, `include/`, `tests/`, `CMakeLists.txt` | **empty diff**, verified |
| 2 | `verify` zero FAIL | **25,524 PASS across 124 suites, 0 FAIL** — the prompt's expected figure exactly |
| 3 | every `CLAUDE.md` passage points at the right state file | yes |
| 4 | §5.4 enumerates every live item with a trigger | yes, derived |
| 5 | `S-n` convention recorded where a session will find it | yes, in §5.4 |
| 6 | Gate-ordering rule in the protocol | yes |
| 7 | Completion Ledger accounts for all six | yes, §3 |
