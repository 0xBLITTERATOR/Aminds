# Memory System Milestone — Persistent State

This file is the resumption point for the **Memory System** milestone
(Aminds Strategic Roadmap v1.3 — "Implement the historical memory
architecture, including address mapping, Chip RAM, ownership rules and
memory visibility"), opened **2026-08-24 at Francesco's instruction**
(«continua con Memory System»), immediately after Machine Timing
completed in all four components (R0325–R0353; ADR-0013/0014/0015 —
see `MACHINE_TIMING_MILESTONE_STATE.md`, closed history).

On any restart: read this file, `CLAUDE.md`, the Manifest, the Roadmap,
every ADR (0001–0015), and the active Release's folder; then resume
from "Next Atomic Action" below.

**Standing rules that do not change with the milestone:** Francesco's
COMPREHENSIVE AUTONOMY grant applies once oriented; the one exception
with no exceptions of its own — **actual Bare-Metal Target Validation
on physical Raspberry Pi 4 hardware is performed by Francesco alone;
never attempt it, never simulate having done it, stop and hand off
cleanly when a release reaches that step.** Architecture before
implementation (§4.1); No Fabricated Knowledge (§6.4); Smallest Correct
Change (§6.5); priority order §7.3; authority order §11.1; frozen
documents are never edited (§11.2).

**Model policy for this milestone:** the Gate Model Policy's ordinary
rules (`CONCURRENT_RELEASE_PROTOCOL.md`) — Sonnet default, rule-13
escalation for genuinely new architecture through the named subagents
at their frontmatter defaults (`gate-architecture-review` = Opus
outside Machine Timing's closed override). **No milestone-specific pin
exists unless Francesco sets one.** Session model is whatever Francesco
selects at the CLI; state the configured model per artifact when a
Gate's prescribed model differs (rule 14).

**Francesco's standing Gate 2 practice (established ADR-0012/0013,
honoured at ADR-0015): every new-architecture ADR gets TWO independent
review passes, the second run blind with a reconciliation appendix,
both saved verbatim in the release's docs/, the merged union presented
to him.**

## Inputs inherited from Machine Timing (registered, not re-derived)

- **F-8** (R0325 research): contention applies to chip and slow RAM,
  never ROM/fast — "the access-timing class is a property of the
  memory region"; the region model belongs to THIS milestone.
- **H-4** (open): are ROM/fast accesses still phase-aligned to even
  slots, or genuinely unconditioned? "No convention needed yet — no
  such region exists before the Memory System milestone." **This
  milestone owes the convention or the source finding.**
- The bus attachment (ADR-0015): regions plug in at the address decode
  the bus already receives (`am_bus_cpu_cycle(bus, address, is_write,
  width)` — address and width carried for exactly this).
- The interim 1 KB store at $000000 (ADR-0005) is the placeholder this
  milestone replaces with the historical map.
- The storage sextet (untimed path) and the six timed accessors: the
  map must preserve both contracts.
- Machine Configuration Baseline (§10.2): Amiga 500, OCS, MC68000, PAL
  (provisional) — the map's population (chip RAM size, Kickstart
  version, slow RAM presence) is **Francesco's configuration decision**,
  to be posed explicitly at the architecture step with a provisional
  default he can overturn in one line (the PAL precedent).

## Milestone status

**OPENED 2026-08-24.** No release frozen yet. R0354 (research +
architecture design + ADR-0016) is the opening release, mirroring
R0325's shape: Research (Roadmap §6) → architecture design → ADR →
two-pass Gate 2 → Francesco.

## Next Atomic Action

**R0354 Gate 0 — Research.** Produce
`releases/R0354_Memory_System_Address_Map/docs/research_memory_system_ground_truth.md`
from the primary sources (AHRM nodes — node00D3 is the memory map,
already fetched to the session scratchpad at R0325 alongside nodes not
yet consulted; the M68000 UM for anything bus-visible; the same
UM-for-PRM substitution disclosure applies), in the established
F-finding/hypothesis style: the A500 OCS address map, region classes
(chip / slow / ROM / custom-register / CIA), the reset ROM overlay
mechanism and its owner, mirrors, and what the sources do NOT settle
(each an H-item with a convention and a trigger). Then the
architecture design document and ADR-0016 (Proposed), then Gate 2
(two passes, second blind, subagent at its Opus default), then the
union to Francesco.
