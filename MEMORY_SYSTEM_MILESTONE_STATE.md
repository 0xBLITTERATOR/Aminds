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

## R0355 — FROZEN (2026-08-24)

**La mappa storica degli indirizzi: implementata, verificata,
congelata.** Fatti chiave per la ripresa:

- **Gate 3 in sessione principale** (deviazione rule-14 registrata):
  tre 529 consecutivi sull'invocazione del subagent
  `gate-new-mechanism-implementation` (Opus) ne hanno confermato
  l'indisponibilità per la finestra; è scattato il fallback che il
  piano della release aveva registrato in anticipo — implementazione
  in sessione principale su claude-fable-5 (effort max da settings
  utente). Record completo in `releases/R0355_.../docs/README.md`.
  **Per R0356/R0357: RITENTARE prima il subagent Opus** — i 529 erano
  transitori, il fallback non è un precedente.
- **Core:** `am_memory_t` = mappa (chip 512 KiB + ROM 256 KiB +
  finestre DEVICE/UNMAPPED da tabella normativa commentata riga per
  riga su ADR-0016 D1); resolver per-ciclo mascherato a 24 bit; wrap
  $FFFFFE→$000000; trasferimenti word risolti PER BYTE (chiusura del
  seam a $FFFFFF — disclosure n.1 del Release Document);
  `am_memory_load_rom` (oversize rifiutato, zero-fill); sestetto
  storage = host API con errore su non-storage (U6, disclosure §24.2
  in `am_memory.h`); range check RITIRATO.
- **Harness:** `tests/machine/memfault.{h,c}`, `--wrap` sui sei
  accessor timed; `fail_address` PERSISTENTE, `fail_nth` one-shot;
  fallimento whole-call PRIMA di ogni trasferimento;
  `MEMFAULT_SUITES` = 63 suite in CMakeLists (mai
  `test_cpu_timing_access_count`).
- **Migrazione, misurata:** enumerazione empirica 59 suite / 700
  funzioni / 1.410 asserzioni (vs. le 421 grep-accoppiate dell'ADR —
  riconciliazione nel catalogo); 703 funzioni armate in 62 file;
  catalogo completo per-funzione in
  `releases/R0355_.../docs/migration_catalog.md`.
- **SCOPERTA (da leggere prima di migrare qualunque altro test):** 69
  test word/long a indirizzo DISPARI passavano da R0272 in poi
  attraverso un meccanismo mai dichiarato — Address Error → push del
  frame su SSP wrappato → range check sul push. Ri-espressi a EA PARI
  con fault iniettato lì. Lezione in `docs/README.md`.
- **Gate 4:** `verify` PASS completo, 118/118, zero warning
  (incl. nuovo `-Wframe-larger-than=4500000`), zero-diff su tutti i
  file protetti (spec §8), audit del testo stantio pulito (8 note
  storiche al passato, deliberate). Stack host ≥ 8 MiB richiesto
  (default Linux) — nota di esecuzione test.
- **Interim dichiarato e asserito:** ogni finestra ARBITRATED; le due
  asserzioni di parità odd-slot in `test_memory_map.c` sono le righe
  che R0356 aggiornerà (expiry programmato, stile R0326).

## R0356 — FROZEN (2026-08-24)

**La classe di accesso del bus: implementata, verificata, congelata.**
Fatti chiave:

- **Gate 3 di nuovo in sessione principale** (rule-14): il subagent
  Opus È STATO ritentato come prescritto — tre invocazioni, tre 529
  consecutivi (il terzo morto dopo 46 tool call di sola lettura;
  albero verificato intatto ogni volta). Stessa causa transitoria di
  R0355, finestra diversa. **R0357: ritentare ancora il subagent
  prima del fallback.**
- **Meccanica:** `am_bus_access_class_t {ARBITRATED, UNCONDITIONED}`;
  `am_bus_cpu_cycle(..., cls)` validato come width (C7);
  UNCONDITIONED = settle_debt → NIENTE loop di eleggibilità → grant
  identico (debito 2 CCK, `cpu_word_cycles++` — U5). Tabella finestre
  con colonna classe (chip+custom-reg ARBITRATED, tutto il resto
  UNCONDITIONED); un ciclo = una classe (il seam per-byte di R0355 non
  la divide — disclosed).
- **Test:** matrice a 4 vie odd-slot (ROM 2 / CIA 2 / chip 3 /
  custom-reg 3 CCK — gli expiry di R0355 onorati con trail; H-M7 ora
  ha un osservabile che può scadere, C8); U5 diretto
  (cpu_word_cycles++ su grant UNCONDITIONED) e U5 a livello macchina
  (step di NOP fetchato DA ROM = 2 CCK, non 4); probe di rifiuto
  `(am_bus_access_class_t)7`.
- **Gate 4:** verify PASS 118/118, zero warning; changed set ==
  lista expected-non-empty della spec, byte per byte; protetti tutti
  zero-diff. Entrambe le suite toccate verdi alla prima build.

## Next Atomic Action

**R0357 — l'overlay di reset.** Gate 1 (specs) →
Gate 3 (RITENTARE Opus via `gate-new-mechanism-implementation`;
fallback main-session solo su indisponibilità confermata, registrata) →
Gate 4 in sessione orchestrante → freeze. Le specs di R0357 devono
contrattualizzare (ADR-0016 D4/D5, U4/U9/U10/C3/C9):

- `int overlay;` su `am_memory_t` + `am_memory_set_overlay(mem, active)`
  (stato del DECODE: onorato dai sei accessor TIMED con o senza bus,
  IGNORATO SEMPRE dal sestetto storage — U10, scope preciso);
- init lo lascia OFF; `am_memory_reset` lo ASSERISCE (power-on è un
  reset, D4) — quindi `am_machine_reset` esegue la sequenza storica
  senza passi extra; attenzione all'ordine dentro am_machine_reset;
- mentre asserito: letture in $000000–$03FFFF risolvono su `rom[]`
  (UNA immagine, niente ripetizione — H-M6), scritture lì ignorate
  (F-M2); il resto della mappa invariato; classe bus del ciclo
  overlay-redirected: quella della finestra ROM? — NO: da decidere in
  spec citando l'ADR (il ciclo è fisicamente un accesso ROM → 
  UNCONDITIONED, coerente con D3; dichiararlo);
- `handle_reset` ri-asserisce l'overlay (F-M2 terza citazione): edit di
  QUATTRO righe con status controllato, PRIMA di `pc += 2u` (U9);
  Alternative E registrata per §7.5 (U9); esenzione bench dichiarata
  (C9: una suite bench che esegue RESET accende l'overlay per il resto
  della vita di quell'am_memory_t — oggi nessuna suite osserva memoria
  dopo RESET, `test_cpu_reset_stop.c` guarda solo lo stato CPU);
- rimedio a COPPIA per le suite composte (C3/U4): ROM sintetica con
  ID/JMP + entry ai vettori $0/$4 via load_rom + clear
  dell'overlay DOPO am_machine_reset (`am_memory_set_overlay(&m.memory,
  0)`) nelle suite che seedano chip bassa; i test di reset composto
  riscritti per asserire pc/ssp DALL'IMMAGINE ROM;
- flag Gate 0 P1-R3: SSP dispari nell'immagine ROM di test — evitare
  (il fetch dei vettori non deve inciampare nel gap odd-address);
- test: overlay ON dopo machine reset (vettori dalla ROM), OFF dopo
  set_overlay(0) (chip torna visibile), RESET instruction lo riaccende
  (esenzione bench asserita), sestetto ignora l'overlay SEMPRE,
  interazione col memfault harness invariata.

Al termine delle tre release: bookkeeping di accettazione (P1-R5 —
H-4 a convenzione, F-8 discharged, H-M1…H-M7 aperte, ADR-0005 ritirato
con la spec congelata di R0003 NON editata per §11.2), poi le ratifiche
consolidate a Francesco (ADR-0016 e, per implicazione U16, la parte
emendata di ADR-0015).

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
