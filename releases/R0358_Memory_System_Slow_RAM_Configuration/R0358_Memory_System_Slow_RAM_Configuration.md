# Release R0358
## Memory System — The Slow RAM Configuration

**Release ID:** R0358 · **Status:** FROZEN (Gate 5, 2026-08-24)
**Milestone:** Memory System (final, configuration-included form) ·
**Manifest** 1.3 · **Roadmap** 1.3
**Authority:** Francesco's written ratification and configuration
decision of 2026-08-24 ("Ratifica Francesco — Memory System +
Configurazione Macchina", §2/§3), exercising the provision ADR-0016
Decision 1/7 already norms: "$C00000–$D7FFFF … SLOW storage,
ARBITRATED, when configured".
**Gate 0 verdict — no new ADR, no escalation:** activating a window an
accepted-and-ratified ADR already norms is configuration, not new
architecture; the SLOW window mirrors the CHIP pattern (a storage kind,
a backing array, an ARBITRATED class) mechanism-for-mechanism. One
architectural concept (Roadmap §10). Gates on the main session per the
Gate Model Policy's common case; session model claude-fable-5 (effort
max per user settings), stated per the No Magic discipline.

# 1. One concept

The reference machine gains its ratified second storage window: 512 KB
of A501 trapdoor slow RAM at $C00000–$C7FFFF, ARBITRATED (it sits
behind Agnus's arbitration even though the custom chips cannot use
it — ADR-0016 D1's own class column). $C80000–$D7FFFF stays UNMAPPED.
The chip RAM window frozen by R0355 is untouched.

# 2. The configuration, verbatim from the ratification

Chip 512 KB (unchanged) · Slow 512 KB at $C00000 (this Release) ·
Fast RAM ABSENT, explicitly out of scope ($200000–$9FFFFF stays a
future expansion milestone's placeholder) · **Kickstart 1.3 (v34.5)
declared as the Historical Boot milestone's target** — a context note
for that future milestone, no code anticipation here. Recorded
motivation: KS 1.3 has the widest compatible A500 OCS software
library, and 1 MB Fat Agnus was deliberately rejected because a known
portion of 1.3-era software assumes 512 KB chip RAM and breaks with
1 MB contiguous; trapdoor slow RAM expands memory without that risk
because it is invisible to the custom chips.

# 3. Gate trail — executed

Gate 0/1: this document + specs/. Gate 2: not applicable beyond
Gate 0's recorded no-new-ADR reasoning (the mechanism is ADR-0016's,
ratified; the configuration is Francesco's, written). Gate 3: main
session per the Gate Model Policy's common case. Gate 4: full `verify`
PASS — 118/118 suites, zero warnings; changed set exactly the spec's
expected list; protected files zero-diff; the frame-guard fallout was
resolved by remedy (a) alone (three functions static-converted on the
timed_bus precedent — roxl/roxr's four-instance equivalence tests and
boundary_poll's four-machine determinism test; the 4,500,000-byte
guard itself is UNCHANGED). Gate 5: frozen 2026-08-24 — the Memory
System milestone is with this definitively closed and ratified in
every part, per the ratification's own closing clause. Target: N/A.

# 4. What the tests pin

- $C00000/$C7FFFE round-trips on both paths; the $C80000/$D7FFFE
  remainder keeps the UNMAPPED conventions and rejects sextet seeds.
- The R0355 row probe that asserted "$C00000 UNMAPPED (slow absent)"
  expired with the configuration and says so - the quarantine-trail
  discipline, third use.
- ARBITRATED pinned at an odd slot (3 CCK, like chip) - Agnus
  arbitration without custom-chip visibility, the exact property the
  ratification's motivation leans on.
- Masking, the $C7FFFF seam word, overlay non-interaction, 0-CCK
  seeding, and the ~1.25 MiB sizeof bounds.
