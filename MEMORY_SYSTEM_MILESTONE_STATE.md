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

**GATE 2 DI ADR-0016 COMPLETO (2026-08-24); UNIONE APPLICATA; FASE
IMPLEMENTATIVA APERTA sotto l'istruzione di continuazione («Continua
con tutte le release per la milestone "Memory System"»).**

R0354 (apertura): ricerca F-M1…F-M6 + H-4/H-M1…H-M7, architettura,
ADR-0016. Gate 2: due passaggi Opus indipendenti (il secondo CIECO,
con evidenza ESEGUITA: ricompilato con store a 512 KB → 1.123
asserzioni fallite in 41 suite su 117, il vero raggio d'urto; e provato
per esecuzione che la traccia normativa di reset di ADR-0015 D9
sopravvive alla classe UNCONDITIONED). Unione fusa: **16 condizioni +
4 raccomandazioni, tutte applicate** (commit successivo a questo
aggiornamento). Tre contraddizioni fattuali risolte verso il pass 2 —
inclusa la piu' importante di governance: **approvare ADR-0016 ratifica
per implicazione la parte di ADR-0015 che emenda** (firma di
`am_bus_cpu_cycle`, significato di `am_memory_reset` nell'ordine di
reset) — ora dichiarato nello Status dell'ADR (U16), perche' una firma
non faccia silenziosamente due lavori.

**ADR-0016: Accepted SUBJECT TO RATIFICATION** (pattern ADR-0015),
sotto l'istruzione di continuazione data DOPO l'esistenza di entrambi i
verdetti.

**Split implementativo adottato (U15, default dell'unione): TRE
release** — R0355 la mappa (+ migrazione del test tree via il lever
`-Wl,--wrap` esistente, C2/U3), R0356 la classe di accesso del bus
(UNCONDITIONED che CONTA i cicli, U5), R0357 l'overlay di reset (con il
rimedio a COPPIA per le suite composte: ROM sintetica + clear
post-reset, C3/U4; flag odd-SSP per il suo Gate 0, P1-R3). Ordine
forzato dalle dipendenze. Gate 3 di tutte e tre: **Opus via
`gate-new-mechanism-implementation`** (raccomandazione registrata da
entrambi i pass, §8 del pass 2). Interim dichiarato: fino a R0356 la
mappa di R0355 tempifica ogni finestra come ARBITRATED.

Scoperte di processo del Gate 2 degne di nota: il resolver DEVE essere
per-ciclo (out-of-bounds a ogni confine di finestra altrimenti, U1);
UNCONDITIONED deve incrementare `cpu_word_cycles` o ogni istruzione
ROM-resident costa il doppio (U5); i 421 test accoppiati al limite da
1 KB sono il SOLO meccanismo di fault-injection del codebase e vanno
preservati via `--wrap`, mai cancellati (U3, §24.2); lo stack target da
16 KiB in `link.ld` vieta l'allocazione su stack della macchina sul
bare-metal (U14 — nota di design, istanze target solo static/.bss).

## Next Atomic Action

**R0355 — la mappa storica degli indirizzi.** Gate 1 (specs) →
Gate 3 (Opus via `gate-new-mechanism-implementation`) → Gate 4 in
sessione orchestrante → freeze. Poi R0356, poi R0357, ciascuna con lo
stesso treno. Le specs di R0355 devono contrattualizzare: il resolver
per-ciclo con maschera a 24 bit e wrap a $FFFFFE→$000000 (U1/C6); la
tabella normativa delle finestre (ADR-0016 D1); il sestetto storage
come host API con errore su finestre non-storage (U6/C7); l'harness
`--wrap` di fault-injection test-locale e il catalogo di migrazione
delle 421 funzioni (C2 — ogni edit preserva cio' che il test provava);
lo stack budget host asserito (C10); l'interim ARBITRATED-ovunque
dichiarato. Al termine delle tre release: bookkeeping di accettazione
(P1-R5 — H-4 a convenzione, F-8 discharged, H-M1…H-M7 aperte, ADR-0005
ritirato con la spec congelata di R0003 NON editata per §11.2), poi le
ratifiche consolidate a Francesco.

*(Superato: R0354 Gate 0 — Research, completato sopra.)* Produce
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
