# ADR-0068 revision 3 — blind Gate 2, attempt 3

Reviewer: the `gate-architecture-review` subagent (Opus 5.5, its frontmatter
default), run blind on 2026-10-03 against the ADR at `bd113472`; findings
formed before reading attempts 1–2. Recorded verbatim below, followed by the
dispositions.

---

(.*)

---

## Dispositions (applied in revision 4)

| # | disposition |
|---|---|
| B1 | **Accepted, option (a)**: the exporter attaches its line between `am_memory_load_rom` and `am_machine_reset`; the reset writes nothing to the tapped stream (`am_memory_reset` writes no storage; no medium before the reset); ADR-0066 D1 and D6 added to §Amends (reset-only records retained only while a line is attached); T10; the Gate 4 byte-identity against R0519 stands |
| B2 | Accepted: Manifest §14.2 cited and quoted; the ADR-0063 amendment retargeted to D1's opening paragraph in the Status line and §Amends |
| C1 | Accepted: the claim corrected in D4 and Consequences; the type-ahead limit stated as the keyboard's own documented overflow (not a regression); R-0068-TA registered; T5 extended past 10 events |
| C2 | Accepted: an accepted MAKE clears its `refused_make` bit; STATUS ATTACHED clears the set; refusals during the recovery re-arm it; the observer sees synthesized events; a refused DEV_STATUS is remembered per device; "every queued event" is the queue at entry |
| C3 | Accepted: 0.53 s stated as an assumed upper bound for the write-through (R0482 writes a subset of the sectors); events counted separately from packets (3,217 with one gap's burst) |
| C4 | Accepted: `ks_field` halts by itself with its own line, without `gov_prime` |
| C5 | Accepted: R0518 spec §4 added; the frozen specs superseded by declaration, never edited |
| C6 | Accepted: the trailing barriers call guarded (no ERROR break, `fields > 0`); the error-order difference stated |
| C7 | Accepted: A-0068-AUDIT registered; the stale R-DN9 instruction removed |
| C8 | Accepted: Decisions name (a) the recovered drop, (b) the halt on a failed reset, (c) the RPO departure, each with its reason |
| N1–N9 | Accepted: `on_boundary`/`ks_boundary`; ADR-0066 D4 quoted verbatim; `:53-57`; the counters' home, zeroing and reset survival; detach checks the machine, the memset caveat; the "without refusals" claim restated; D5 scoped to `guest_run_kickstart`; check (6) for the forbidden calls; N9 noted |
