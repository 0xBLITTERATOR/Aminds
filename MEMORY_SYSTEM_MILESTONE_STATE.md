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

## R0357 — FROZEN (2026-08-24)

**L'overlay di reset: implementato, verificato, congelato.** Fatti
chiave:

- **Gate 3 in sessione principale per la terza finestra consecutiva**
  (rule-14): subagent Opus ritentato come prescritto — tre 529
  consecutivi, albero intatto. Pattern ambientale, non architetturale;
  la raccomandazione "ritenta prima il subagent" resta valida.
- **Meccanica:** `overlay` su `am_memory_t` (stato del DECODE);
  `resolve_timed_cycle` — l'overlay vive SOLO nel resolver timed (U10
  per costruzione, sestetto cieco all'overlay); redirect
  $000000–$03FFFF → `rom[]` stessa offset (H-M6), scritture ignorate
  (F-M2), classe UNCONDITIONED (coerenza D3, asserita a slot dispari:
  2 CCK con overlay ON, 3 con OFF sullo stesso indirizzo);
  `am_memory_reset` ASSERISCE (power-on è un reset, D4);
  `handle_reset` ri-asserisce in 4 righe status-checked prima di
  pc+=2 (U9; diff di am_cpu.c ispezionato = solo quello).
- **Migrazione composta (enumerazione empirica):** 4 suite
  (cpu_reset, timed_bus, boundary_poll, master_clock) col rimedio a
  COPPIA nei wrapper `machine_reset_dismissing_overlay` / seed helper;
  seed chip dei vettori RIMOSSI, non lasciati come peso morto; helper
  di state-equality (4 file) ora confrontano `overlay` (è stato
  posseduto — disclosure n.1 del Release Document).
- **SCOPERTA:** l'accoppiamento nascosto in boundary_poll — la fase
  bench riusava la macchina `a` e passava solo perché i seed dei
  vettori CANCELLAVANO per caso i suoi residui. Ora gira su `fresh`,
  con commento causale. (Stessa lezione della scoperta Address-Error
  di R0355: una migrazione che elimina un side effect trova i test
  che ci si appoggiavano.)
- **Gate 4:** verify PASS 118/118, zero warning; traccia normativa di
  reset INVARIATA byte-per-byte sotto l'overlay (hpos 0/2/4/6, cck 20
  — la prova eseguita del pass 2 del Gate 2, ora congelata in suite).

## Bookkeeping di chiusura milestone (P1-R5) — ESEGUITO (2026-08-24)

- **H-4 → convenzione:** ROM UNCONDITIONED, decisa da ADR-0016 D1/D3,
  implementata da R0356, asserita a slot dispari. Chiusa.
- **F-8 discharged:** il "region model (F-8)" promesso dai commenti di
  am_bus.h è arrivato come la colonna classe di R0356 + il decode di
  R0355; il commento dell'enum in am_bus.h lo dice esplicitamente.
- **H-M1…H-M7 aperte** con trigger: H-M1/H-M3 (convenzioni
  unmapped/device — scadono quando un owner reclama una finestra);
  H-M4 (CIA unconditioned — scade con l'E clock, milestone CIA);
  H-M5 (ROM write silenziosa — scade se una fonte primaria mostra
  altro); H-M6 (una immagine, no ripetizione — scade con evidenza di
  mirroring); H-M7 (custom-reg arbitrated per inferenza — HA UN
  OSSERVABILE che può fallire: il pin a 3 CCK di R0356, C8).
- **ADR-0005 ritirato:** Status → Superseded (ADR-0015 per la metà
  "niente bus", ADR-0016 per la metà interim store); la spec congelata
  di R0003 NON toccata (§11.2).
- Dashboard Machine Timing: NON aggiornata — il suo scope era la
  milestone Machine Timing, chiusa; le release Memory System non le
  appartengono.

## MILESTONE MEMORY SYSTEM — COMPLETA (2026-08-24)

R0354 (ricerca + ADR-0016 + Gate 2 a due passaggi) → R0355 (la mappa)
→ R0356 (la classe) → R0357 (l'overlay). 118/118 suite verdi, verify
completo, tre deviazioni rule-14 registrate (i Gate 3, tutti per 529
transitori sul subagent Opus, tutti col fallback registrato in
anticipo).

**RATIFICHE CONSOLIDATE — EVASE (ratifica scritta di Francesco,
2026-08-24: "Ratifica Francesco — Memory System + Configurazione
Macchina")**: ADR-0015 ratificata; ADR-0016 ratificata così come
scritta, U16 inclusa; le tre deviazioni rule-14 prese atto senza
obiezioni; ADR-0005 → Superseded confermato. Con la stessa ratifica
Francesco ha fissato la CONFIGURAZIONE MACCHINA (chip 512 KB
invariata; SLOW RAM 512 KB a $C00000–$C7FFFF da attivare come
release di configurazione R0358; fast RAM esplicitamente fuori
scope; Kickstart 1.3 v34.5 come target dichiarato della futura
milestone Historical Boot — motivazione registrata: massima
compatibilità, Fat Agnus 1MB scartato perché rompe software 1.3-era
che assume chip da 512 KB). Lista storica:

1. **ADR-0015** (Machine Timing, R0352/R0353) — "Accepted subject to
   ratification"; lista consolidata già in
   MACHINE_TIMING_MILESTONE_STATE.md.
2. **ADR-0016** (Memory System, R0354–R0357) — "Accepted subject to
   ratification". NOTA U16: approvarlo ratifica per implicazione la
   parte di ADR-0015 che emenda (firma di am_bus_cpu_cycle, semantica
   del sestetto §24.2, ordine di reset).
3. **Le tre deviazioni rule-14** (Gate 3 di R0355/R0356/R0357 in
   sessione principale su claude-fable-5 dopo 3×529 ciascuna) — da
   prendere atto.
4. **ADR-0005 → Superseded** (bookkeeping di chiusura, sopra).

## R0358 — FROZEN (2026-08-24): la configurazione Slow RAM

Su ratifica scritta di Francesco (2026-08-24, §2/§3): attivata la
finestra SLOW da 512 KB a $C00000–$C7FFFF (ARBITRATED — provision
"when configured" di ADR-0016 D1/D7, nessun nuovo ADR, Gate 0
registrato), resto della finestra UNMAPPED, chip di R0355 intatta,
fast RAM fuori scope, **Kickstart 1.3 (v34.5) registrato come target
della futura milestone Historical Boot** (nota di contesto, zero
anticipazioni di codice). Sestetto: scrivibile chip+slow
(storage_writable — ROM resta solo load_rom). Probe di riga di R0355
scaduta con trail; pin ARBITRATED a slot dispari; seam $C7FFFF;
sizeof ~1,25 MiB. Frame guard INVARIATA: tre funzioni convertite a
static (precedente timed_bus). verify 118/118, zero warning,
zero-diff sui protetti.

## MILESTONE MEMORY SYSTEM — DEFINITIVAMENTE CHIUSA E RATIFICATA
## (2026-08-24, configurazione inclusa)

R0354 → R0355 → R0356 → R0357 → R0358. Tutte le ratifiche evase (vedi
sopra). Clausola di chiusura della ratifica di Francesco onorata.

## R0359 + R0360 — FROZEN (2026-08-24): prima esecuzione 68000

Su richiesta scritta di Francesco (2026-08-24, "Prima Esecuzione 68000
su Aminds, host-side"):

- **R0359** — canale I/O deciso al Gate 0: **TRAP #15 hostcall**
  servito dal RUNNER host-side (zero modifiche a src/machine; il guest
  esegue una TRAP vera attraverso il meccanismo di eccezioni; la mappa
  ratificata resta intoccata). Toolchain m68k assente → installata in
  user-space (niente root): pacchetti Debian ufficiali via `apt-get
  download` + `dpkg -x` in `~/m68k-cross/root/usr`; CMake la trova via
  `M68K_TOOLCHAIN_ROOT`, target `execution68k` guardato, `verify`
  NON esteso (non deve dipendere da un toolchain esterno).
  **Risultati: smoke "AMINDS 68000 OK" (85 step, 757 CCK); suite
  11/11 PASS (224.517 step, 1.026.552 CCK ≈ 0,147 s di tempo A500),
  entrambi byte-identici ai golden.** Il file allegato
  `cpu_test_suite.c` NON è mai arrivato sul filesystem: RICOSTRUITO
  dalla specifica della richiesta e segnalato come sostituibile
  drop-in (disclosure §4 del Release Document).
- **R0360** — aperta DURANTE R0359 (protocollo concorrente): l'audit
  statico di decodifica sui primi binari reali ha trovato **46
  istruzioni non decodificate, 23 opcode distinti**, tutte nel
  quadrante {sorgenti → memoria} e {An → Dn} che i test scritti a mano
  non raggiungono mai e che il codice compilato usa ovunque. Undici
  forme implementate con le loro celle EXACT (1.165 → 1.176 righe);
  residuo della matrice REGISTRATO come voce di completamento aperta.
  8/8 righe MATCH sul cross-check access-count; 17 test scaduti
  riscritti in forma positiva (precedente R0345). Dopo R0360 gli
  stessi binari (non ricompilati) audiscono a ZERO.

**LEZIONE DA PORTARE AVANTI:** i binari reali sono uno strumento di
copertura che nessun test interno sostituisce — hanno trovato in dieci
minuti un buco che 300+ release di test disciplinati non avevano
toccato. Vanno eseguiti PRESTO in ogni milestone futura, non come giro
d'onore finale.

## R0361 — FROZEN (2026-08-24): lo strato generico di effective address

Su approvazione scritta di Francesco («Procedi con la scelta B», poi
«sei autorizzato a tirare dritto fino al freeze, col pattern
"Accepted subject to ratification"»).

- **ADR-0017** — Accepted subject to ratification. **Gate 2 a due
  passaggi indipendenti, il secondo CIECO** (lanciati in parallelo):
  entrambi PASS WITH CONDITIONS, unione di **15 condizioni** applicata.
  Review archiviate verbatim in `releases/R0361_.../docs/`.
- **Due correzioni fatte ALLE review**, non accettate a scatola chiusa:
  (a) l'invariante di timing proposto dal pass 1 addebita la
  destinazione in memoria come lettura → **168 false violazioni su
  216**; corretto (la destinazione contribuisce solo le proprie parole
  di estensione) riproduce **215/216**; (b) il pass 2 aveva ragione sul
  conteggio delle costanti: **62, non 60** — il mio 60 era un artefatto
  del pattern di estrazione (due definizioni allineate a colonna).
- **La contraddizione più grave, trovata solo dal passaggio cieco:**
  l'ADR diceva insieme che lo strato commette l'effetto collaterale e
  che lo restituisce «pendente» al chiamante. Sono due CPU diverse; la
  seconda rompe entrambe le asserzioni congelate di R0360.
- **Cella in quarantena onorata:** `MOVE.L (d16,PC),(xxx).L` — tutte le
  evidenze puntano a 32(6/2) ma ADR-0014 vieta di scriverlo senza
  immagine di pagina. La riga porta `publishes_timing = 0` e pubblica
  UNAVAILABLE: **primo uso del meccanismo di assenza dichiarata in
  1.394 righe**. Il controllo di trascrizione F-10 resta APERTO.
- **Risultato:** matrice MOVE da 62/280 a **279 EXACT + 1 UNAVAILABLE**;
  62 handler ritirati, **62 costanti pubbliche RITENUTE** (3.517 righe
  di derivazione, 87 riferimenti nei test); `am_cpu.c` netto −960
  righe; righe MOVE spostate in TESTA alla tabella (profondità media
  di scansione da 1.254 a ~140 invece che il contrario).
- **Gate 4 verificato in sessione indipendente**, non accettato dal
  report: 0 warning, verify 119/119 con 25.336 check, scansione completa dei
  65.536 opcode con **0 collisioni**, 0 encoding MOVEA catturati, i tre
  cross-check di timing, e i due binari R0359 **non ricompilati**
  identici al golden a parità di step e CCK.
- **Debito registrato (§24.3):** la famiglia ADDX/ABCD usa la
  convenzione OPPOSTA (commit tutto-o-niente). Non toccata da R0361;
  da risolvere contro fonte primaria dalla prossima release che tocca
  quella famiglia.

**RATIFICA EVASA:** ADR-0017 **ratificata da Francesco il 2026-08-24**
("ok ratifico"), dopo che gli è stata esposta la sostanza: lo strato
come metodo per le famiglie future, H-EA1 come IPOTESI sulle 218 celle
prive di testimone, l'emendamento all'aspettativa "una riga un handler"
di ADR-0007, la cella in quarantena lasciata dichiarata anziché
risolta, la divergenza ADDX/ABCD lasciata a debito §24.3, e il test di
disgiunzione che legge la tabella dai sorgenti invece di aggiungere un
accessore. Ratificata così com'è: nessuna delle direzioni alternative
offerte è stata scelta.

**Nessuna ratifica pendente.** Restano aperti, per decisione esplicita
e non per dimenticanza: il controllo di trascrizione F-10 sulla cella
`MOVE.L (d16,PC),(xxx).L` (serve l'immagine di pagina, o una
convenzione numerata che Francesco autorizzi) e il debito §24.3 della
famiglia ADDX/ABCD.

## R0362 — FROZEN (2026-08-24): il guest temporizzato

Su richiesta di Francesco: un binario 68000 con un loop scritto per 60
iterazioni che stampa "Amind Rulez!!" ogni due secondi e si ferma alla
ventesima.

- **Decisione di Gate 0:** «due secondi» = **tempo Amiga modellato**
  (2 × 3.546.895 = 7.093.790 CCK), non wall clock dell'host. È l'unica
  lettura deterministica, riproducibile su qualunque host e misurabile
  dall'interno.
- **Calibrazione MISURATA, non calcolata.** Il conto da manuale per
  `SUBQ.L`+`BNE` dà 9 CCK/iterazione; il costo vero nel modello è
  **~10,015** — perché il costo pubblicato include le attese di bus
  (ADR-0013 clausola iii) e perché la linea PAL è 227 CCK, DISPARI, e
  ri-fasa la griglia dei slot pari una volta per scanline. Calibrare
  dal manuale avrebbe prodotto un ritardo corto del 10%.
- **Risultato:** 708.276 iterazioni → errore peggiore **8 CCK su
  7.093.790** (2,3 ppm) su diciannove intervalli consecutivi;
  26.916.013 istruzioni, 134.782.605 CCK, **38,000 s di tempo Amiga**.
- **Dato nuovo sul progetto — POI CORRETTO DA R0363, vedi sotto:** la
  misura di R0362 (0,469×) era presa su build **Debug**, cioè senza
  ottimizzazione. Il dato vero è **2,477×**. Pacing in tempo reale
  valutato e NON implementato in R0362 sulla base del numero errato;
  con 2,477× il pacing avrebbe invece un senso, ed è registrato come
  possibile lavoro futuro se si vorrà guardare i programmi a velocità
  reale.
- Target `timed68k`, fuori da `verify` (81 s di wall clock). `verify`
  invariato a 119/119.
- **Primo test del progetto che asserisce QUANDO e non solo COSA**, e
  su una scala di decine di secondi di tempo modellato.

## R0363 — FROZEN (2026-08-24): onestà nelle misure di performance

Nata da una domanda di Francesco («perché 0,469×? devo preoccuparmi?»).
Risposta: **no, e il numero era fuorviante.**

- **Il build di default di questo repository è `Debug`**
  (`CMakeLists.txt` riga 12): `-g`, **nessuna ottimizzazione**. Stessa
  macchina, stesso guest, build `Release`: **2,477×** invece di 0,469×.
  **Fattore 5,3 dal solo compilatore**, confermato a 5,1× su un secondo
  carico indipendente (la suite di R0359: 0,456 s → 0,090 s).
- **Il difetto non era la lentezza ma la misura**: R0362 ha pubblicato
  un rapporto di performance senza la configurazione di build che lo
  produceva, facendo leggere un fatto sui flag del compilatore come un
  fatto sul modello. Ora l'harness rileva da solo `__OPTIMIZE__` e
  `NDEBUG` e non può più stampare il rapporto senza il contesto.
- **Fattore secondario misurato:** la tabella di dispatch è a scansione
  lineare e le due istruzioni del ciclo di ritardo stanno alle righe
  **767 e 1341 su 1394** — ~2.100 righe percorse per iterazione. È il
  costo che ADR-0017 Decisione 6 aveva dichiarato e accettato quando
  R0361 ha portato MOVE in testa. Ora è a verbale con un numero.
- **NON si afferma nulla sul Raspberry Pi 4:** non è misurabile da qui,
  ed è misura di Francesco. E 2,477× è il margine di OGGI: mancano DMA
  del chipset, video, audio e blitter, che se lo mangeranno.
- **Registrato e non fatto:** l'indice per primo nibble che
  eliminerebbe la scansione lineare. §7.3 mette Performance quinta,
  niente è troppo lento, e ottimizzare senza necessità misurata è
  macchineria senza caso.

**DECISIONE APERTA PER FRANCESCO** (§6.3, territorio ADR-0001): se
questo repository debba continuare a defaultare a `Debug`.
`RelWithDebInfo` renderebbe significative le misure occasionali
mantenendo i simboli; `Debug` mantiene il default più debuggabile.
R0363 non la decide da sola.

## R0364 + R0365 — FROZEN (2026-08-24): l'indice di dispatch diretto

Su richiesta di Francesco («definisci ed implementa un sistema di
dispatch il più efficiente e moderno possibile»).

**R0364 — riparazione della build Release.** `-DCMAKE_BUILD_TYPE=Release`
non compilava affatto su albero pulito (uno `strncpy` in un file di
test di R0361 che GCC 14 rifiuta a `-O3`). Sopravvissuto perché
`verify` compila in Debug. **Seconda volta in tre release che il
default Debug nasconde qualcosa** (R0363 ci aveva trovato dietro un
dato di performance 5,3× pessimistico). Isolato in release propria.

**R0365 — ADR-0018, l'indice diretto.** `static uint16_t
g_dispatch_index[65536]` (131.072 byte in `.bss`), costruito una volta
da `k_opcode_table` per enumerazione dei sottoinsiemi di bit liberi:
44.944 scritture, 26 µs, zero chiamate emesse. La scansione lineare di
1.394 righe sparisce.

- **Gate 2 a due passaggi, il secondo CIECO E PROTOTIPANTE**: ha
  ricostruito la modifica e l'ha misurata prima di crederci. Entrambi
  PASS WITH CONDITIONS, **30 condizioni** fuse e applicate.
- **Quattro errori miei corretti dal Gate 2**, con un pattern comune:
  (a) il «3,1 ns per il fetch» era misurato **senza bus attaccato** —
  nella postura reale sono **10,4 ns**, e il fetch diventa il ~90% del
  costo appena sparisce la scansione; (b) ho pubblicato «~70×» **senza
  il carico**, una release dopo aver costruito R0363 apposta per
  impedirlo — il carico di R0362 usa le due righe calde più profonde
  della tabella; (c) avevo emendato solo ADR-0007 invece di **ADR-0017
  Decisione 6**, che è la decisione in vigore e che **tu avevi
  ratificato**; (d) argomentavo §15.6 mentre il confine attraversato
  era **§16.3** — è il primo oggetto mutabile a scope di file in tutto
  `src/machine/` (verificato: prima erano zero).
- **Gate 3 (Opus, escalation decisa dal Gate 2):** test scritti PRIMA
  contro il dispatcher immutato, poi **tre mutanti per dimostrare che
  sanno fallire**. Il mutante che conta: una riga con bit di `match`
  fuori dalla `mask` è codice morto sotto scansione e **dispatch vivo**
  sotto indice — senza la guardia di Decisione 6 il primo caso avrebbe
  implementato in silenzio un opcode illegale.
- **Gate 4 verificato in sessione indipendente:** Debug verify
  25.356/0; Release ctest 120/120; zero warning in entrambe;
  `k_opcode_table` **byte-identica** a HEAD (137.308 byte, confrontata
  programmaticamente); identità su tutti i 65.536 opcode.
- **Misurato da me: 15,339 s → 0,773 s, da 2,477× a 49,139× la
  velocità reale dell'Amiga**, con 26.916.013 step e 134.782.605
  colour clock **identici al bit**.
- **Risposta definitiva a «il più moderno possibile»:** dopo l'indice
  il dispatch è ~0,6 ns su ~12, cioè **il 5%**, mentre il fetch
  caricato sul bus è il ~90%. Threaded dispatch e JIT attaccherebbero
  una frazione di quel 5%, e un JIT non può saltare il fetch perché
  ADR-0015 impone l'addebito. **Il dispatch ha smesso di essere dove
  sta il tempo: la prossima domanda è sul bus.**

**RATIFICA EVASA:** ADR-0018 **ratificata da Francesco il 2026-08-24**
("OK ratifico ADR-0018 ed emendo ADR-0007 e ADR-0017"), dopo che gli è
stata esposta la sostanza. Con la stessa istruzione ha **confermato gli
emendamenti ad ADR-0007 e ADR-0017**, ora registrati nei rispettivi
documenti: in ADR-0007 sono superate la scansione lineare e
l'aspettativa «una riga un handler» (il trigger di revisione che quella
ADR aveva pre-registrato è DISCHARGED con misura); in ADR-0017 è
superata la Decisione 6 nella parte che ri-affermava la tabella piatta,
e il suo requisito di disgiunzione è PROMOSSO a premessa di correttezza
del dispatcher.

**Nessuna ratifica pendente.**

**Registrato e non fatto (§24.3):** dopo R0365 il ~90% del costo per
istruzione è un `am_memory_read16` caricato sul bus — ogni ulteriore
velocità è una questione del percorso di accesso di ADR-0015, non del
dispatch.

### RISULTATO NEGATIVO MISURATO (2026-08-24) — non ripetere

Su richiesta di Francesco è stato **tentato e revocato** un indice a
pagine da 4 KB per il resolver della mappa di memoria, sul modello di
ADR-0018. Motivazione apparente: `resolve_cycle` fa una scansione
lineare di 10 righe, percorsa **tre volte per ogni read16** (una per la
classe di bus, due per la regola per-byte di R0355) — sembrava lo
stesso difetto strutturale del dispatcher.

**Non lo è, e la misura lo dimostra:**

| | wall clock (guest 26,9M istr.) | velocità |
|---|---|---|
| scansione lineare | 0,755 s | **50,3x** |
| indice a pagine | 0,879–0,926 s | **41–43x** |

**Regressione del 15%.** Il motivo: **la chip RAM è la RIGA 1** della
tabella finestre, e praticamente tutti gli accessi (codice e dati)
finiscono lì — quindi la scansione trovava il risultato al primo
confronto ed era già O(1) nel caso comune. L'indice aggiungeva un ramo
di guardia, uno shift, e un accesso a un array mutabile da 8 KB che
compete per la cache con la memoria del guest, sostituendo due
confronti contro una riga `const` permanentemente calda.

**La differenza col dispatcher:** lì le istruzioni calde stavano alle
righe 767 e 1341 su 1394. Qui la riga calda è la prima. *Una scansione
lineare non è un difetto: è un difetto solo se ciò che cerchi sta in
fondo.*

**Trappola di misura incontrata e da ricordare:** il primo benchmark
usava un indirizzo costante di compilazione e riportava il resolver a
2,56 ns con la scansione — la costante permetteva al compilatore di
ripiegare parte del confronto, cosa impossibile con un array mutabile.
Il numero che conta è sempre il carico reale.

Conseguenza per la pianificazione: **il 90% sul bus resta aggredibile
solo dentro `am_bus_cpu_cycle`** (7,7 ns su 10,7), che è il catch-up
per colour clock di ADR-0015 — cioè fedeltà storica, non spreco. E la
sua forma cambierà quando il chipset porterà partecipanti DMA veri.

## R0366 — FROZEN (2026-08-24): chiuso il buco savestate

Su istruzione di Francesco, scarica il debito §24.3 che ADR-0018
Decisione 5 aveva registrato, **lungo il percorso di risoluzione che
quella ADR ratificata già nominava** — quindi nessuna nuova ADR.

- **Il buco:** `initialized` è un campo di struct e sopravvive a una
  copia di byte. Un ripristino da savestate lo porterebbe in un
  processo dove `am_cpu_init` non è mai girata, l'indice resterebbe a
  zero e **ogni opcode risponderebbe `NOT_IMPLEMENTED` con la CPU
  intatta** — legale, silenzioso e completamente sbagliato.
- **Dimostrato, non argomentato:** test scritto prima ed eseguito
  contro R0365 → **3 asserzioni rosse**, esattamente il fallimento
  previsto.
- **Il fix:** il dispatcher garantisce la propria precondizione (se
  l'indice non c'è, lo costruisce). `am_cpu_init` continua a
  costruirlo, ma adesso è un'**ottimizzazione** che anticipa i 26 µs,
  non più la garanzia.
- **Costo: nulla di misurabile.** 26,9M istruzioni: 0,773 s prima →
  0,755/0,755/0,757 s dopo (49,1× → ~50,3×). Dentro la varianza tra
  giri, e dal lato favorevole. Il ramo è predetto perfettamente. **Il
  compromesso sicurezza-contro-velocità che tutti si aspettano qui non
  esisteva** — ed è l'assunzione che esista la ragione per cui le
  precondizioni restano non verificate.
- **Il test può funzionare solo da solo:** una guardia statica non si
  può azzerare, quindi il buco è invisibile a qualunque processo che
  abbia già chiamato `am_cpu_init`. Eseguibile dedicato, un test solo,
  `am_cpu_init` chiamata da nessuna parte — vincolo scritto sia
  nell'header del file sia nel commento CMake, perché chi aggiungesse
  un secondo test lo disarmerebbe vedendo solo verde.
- **Gate 4:** Debug verify 25.362/0; Release ctest **121/121**; zero
  warning in entrambe; `k_opcode_table` ancora byte-identica;
  zero-diff sui protetti.

**DECISIONE ANCORA APERTA per Francesco** (da R0363, ora con due
evidenze): se questo repository debba continuare a defaultare a
`Debug`.

## R0367 — FROZEN (2026-08-24): la traccia dei vettori di riferimento

Francesco: *"Imposta la traccia dei vettori di riferimento."* Fatto.
Release osservazionale: `src/` e `include/` invariati (`git diff`
vuoto), un solo target CMake guardato, fuori da `verify`.

**Il risultato, con la sua esclusione attaccata:**

> Su 7 famiglie e 17.500 casi di SingleStepTests/m68000 (generati dal
> core microcodato di MAME), **3.655 casi (20,9%) sono esclusi** perché
> il nostro modello vi solleva un Address Error, il che rende la cella
> dei cicli non comparabile. Sui **13.845 casi restanti l'accordo è
> 13.845 / 13.845 = 100%**, simultaneamente su registri, sr, pc,
> memoria **e conteggio cicli**.

È la prima volta che questo CPU viene misurato contro qualcosa che non
ha scritto. La colonna dei cicli al 100% è la parte che nessun test
scritto dallo stesso autore del modello avrebbe potuto stabilire.

**I due bloccanti di Gate 0, risolti per misura prima di ogni cifra:**
- **F-V3** — il `pc` dei vettori è `m_au` di MAME, **il nostro + 4**.
  Misurato, non assunto. Il runner carica `pc − 4` e confronta `pc + 4`.
- **F-V4** — la mappa storica A500 nasconde i vettori: NOP dava sr 12%,
  pc 6%, cicli 6%; filtrato ai 74 casi su 2.500 interamente in chip RAM,
  100% su tutti e quattro. **F-V5**: memoria piatta via la leva `--wrap`
  già stabilita da R0355, test-local, zero modifiche al modello.

**Debiti registrati, non dimenticati:**
1. **I 3.655 casi con eccezione** — split totale e pulito (in *nessuno*
   lo stato concorda), quindi causa strutturale, non 3.655 bug. Tre
   spiegazioni candidate, nessuna testata: MAME non fa fault dove lo
   facciamo noi; il frame group-0 differisce; oppure l'harness non
   semina la tabella dei vettori e i due modelli divergono *dopo* il
   fault, per colpa dell'harness. Le prime due sarebbero un ritrovamento
   reale, la terza un artefatto. **Soggetto della prossima release.**
2. **H-V1** (offset −4 costante) corroborata su tutte e 7 le famiglie ma
   **non testata sulle istruzioni che scrivono il pc** — branch, jump,
   return — che sono esattamente dove l'ipotesi è a rischio. Da
   rimisurare, mai assumere (S-2 lo rende normativo).
3. 120 dei 127 file del corpus mai eseguiti.

**La regola che governa questa traccia** (`specs/vector_track_method.md`,
S-6, normativa): il corpus è l'opinione di una seconda implementazione,
il cui README avverte che i bug di MAME sono riprodotti nei vettori. Non
è Authorized Technical Ground Truth (§4.3.1) e non scavalca il manuale
MC68000 (§11.1). **Nessuna divergenza può essere risolta cambiando il
CPU prima di essere investigata contro il manuale e l'investigazione
registrata.** Una divergenza è una domanda, non un verdetto (§6.4).

S-5, ugualmente normativa: ogni cifra pubblicata da questa traccia porta
accanto il proprio conteggio di esclusioni — la lezione di R0363 resa
regola.

**Perché fuori da `verify`, in modo permanente:** il corpus è ~138 MB di
dati di terze parti deliberatamente non committati (`tools/fetch_vectors.sh`
li scarica e li decodifica con il `decode.py` del repository upstream,
non con una reimplementazione che potrebbe divergere). `verify` deve
restare eseguibile da un checkout pulito, senza rete.

---

## R0368 — FROZEN (2026-08-25): BTST Dn,#<data> e Scc <ea> in memoria

Francesco, dopo aver visto la sonda su MCL68: *"chiudi le due forme e
poi rivalutiamo l'adozione di MCL68."* Chiuse le due, e solo quelle.

**Origine.** Sonda esplorativa (Roadmap §6, scartata) sulla suite MCL68
di MicroCoreLabs: **763 opcode distinti, 758 decodificati (99,3%)**. I
mancanti erano `FFFF` (il marcatore `SIMHALT` di Easy68K) e due forme
vere. Chiuse **architetturalmente** — tutte e 7 le modalità
data-alterable di Scc per tutte e 16 le condizioni, 112 righe, non solo
l'`(xxx).L` che la sonda eseguiva. Implementare sul test invece che
sull'architettura è l'hack di compatibilità nascosto che §7.2 vieta.

**Ground truth, consultata direttamente** (MC68000UM, Sezione 8):
Table 8-1 `#<data>` = 4(1/0); Table 8-8 BTST Byte Dynamic/Memory
4(1/0)+; **Table 8-6 `Scc Byte` memoria = 8(1/1)+ per ENTRAMBI gli
esiti** — la forma in memoria scrive il byte comunque, quindi non c'è
split vero/falso. I test di timing girano tutti con condizione **falsa**
perché un errore di quel tipo è invisibile nella forma a registro.

**Il pericolo di adiacenza DBcc (bloccante).** `Scc` è
`0101 cccc 11 mmmrrr`, `DBcc` è `0101 cccc 11 001 rrr`: dieci bit
iniziali identici, separati solo dal modo `001`. Una maschera `0xFFC0`
per condizione inghiottirebbe DBcc. Appoggiarsi all'ordinamento
first-writer-wins di ADR-0018 renderebbe la correttezza dipendente dalla
posizione in tabella — implicito e fragile. Maschere strette:
**nessuna riga nuova copre il modo 001**, DBcc sopravvive per
costruzione, e un test esegue `0x54C8` per verificarlo.

**H-1 — l'unica divergenza, e come è stata risolta.** Per
`BTST Dn,#<data>` il manuale compone 4+4 = **8(2/0)**; il corpus R0367
dice **10**, unanime su 58 casi. L'estrazione non è in dubbio: lo stesso
metodo riproduce **20 celle BTST su 20** già implementate. Ma **il
manuale non ammette nessuna composizione che dia 10**: l'unica
aritmetica che ci arriva è 6 (Dynamic/Register) + 4, e quella riga non
porta il `+`, quindi non può sommare tempi di EA. Il corpus è generato
da MAME, non è Authorized Ground Truth e non scavalca il manuale
(§11.1). **Implementato 8**, divergenza registrata con il suo trigger di
falsificazione (una traccia bus hardware, o una cella Motorola esplicita
per la destinazione immediata). È **S-6 di R0367 al suo primo caso
reale**: una divergenza trattata come domanda, investigata contro il
manuale, risolta a favore del manuale — non azzittita per alzare una
percentuale.

**Risultato contro i vettori di riferimento:** Scc **2500/2500 su tutte
e cinque le dimensioni**, cicli inclusi. BTST 100% su registri, sr, pc,
memoria; i 58 scarti sui cicli sono **esattamente e solo** i 58 casi di
H-1.

**Verifica:** `verify` 25.414 PASS, zero FAIL; build Release pulita
(lezione R0364). I conteggi esatti di ADR-0018 aggiornati — 1.394 →
**1.507** righe, 44.944 → **45.624** opcode coperti, 20.592 → **19.912**
scoperti — e **predetti dall'aritmetica prima di essere misurati**
(8 + 16×42 = 680), con la conta indipendente del test che conferma
45.624 esatti.

### Debito registrato, non inseguito: ABCD è sbagliata

Chiuse le due forme, la sonda MCL68 passa da 366 a **334.880 istruzioni**
(~915×) e si ferma su un assert **semantico**: il test esaustivo ABCD
(10.000 combinazioni). Il conteggio dei riporti è esatto
(`d4 = $5AFC`), la **somma dei risultati** no (`d5 = $1C4E44` contro
`$1C9A34`). Quantificato indipendentemente sui vettori: **ABCD registri
88,84%, sr 67,88%, memoria 90,72%.**

Due fonti indipendenti — una suite scritta a mano con oracolo Easy68K e
un corpus generato da MAME — concordano che la nostra aritmetica
decimale è sbagliata. È esattamente la classe di difetto che una suite
scritta dallo stesso autore del modello non può trovare. **Soggetto
della prossima release**, non piegato dentro questa.

---

## R0369 + R0370 — FROZEN (2026-08-25): MCL68 adottato, e il primo
## difetto reale che ha trovato

Francesco: *"ok includiamo MCL68 per le verifiche e prosegui ad eseguire
la sonda e ad implementare le fix eseguendo tutte le release che
serviranno senza chiedere più il mio consenso."* Mandato permanente,
registrato in memoria.

**R0369** installa la suite MCL68 (Ted Fried, MIT, 61.480 byte) dentro
`verify`. Terzo oracolo, e **indipendente da MAME**: il suo riferimento è
la lettura umana del manuale Motorola verificata su Easy68K. Aggiunge
ciò che i vettori isolati non possono dare — sequenze, stack, `BSR`/`JSR`,
tabella dei vettori di eccezione popolata — e non può dare i cicli, che
sono esattamente la colonna dei vettori. Committata (a differenza dei
138 MB del corpus) perché `verify` deve girare da checkout pulito.
Meccanismo a **cricchetto**: la suite deve raggiungere almeno N
istruzioni, N sale e non scende mai. I fallimenti si auto-diagnosticano
via 1.106 siti mappati dal listato dell'assemblatore.

**R0370** corregge i due difetti che MCL68 ha nominato in pochi secondi.

*Difetto 1 — la correzione decimale.* Dodici handler BCD portavano
ciascuno la propria copia di un algoritmo "decimale pulito" che sottrae
10 una volta sola. Il 68000 non funziona così: somma in **binario** e poi
corregge. Sostituiti da due primitive condivise. Stabilite empiricamente
ma **validate contro il manuale**: su tutti i 20.000 casi BCD validi
riproducono l'aritmetica decimale pura — la definizione del manuale — e
sul dominio indefinito combaciano col corpus al 100% (ABCD 1256/1256,
SBCD 1230/1230, NBCD 403/403). Un'asimmetria dichiarata: il `$60` segue
il riporto **decimale** in `bcd_add` e il prestito **binario** in
`bcd_sub`; nessuna regola simmetrica riproduce entrambi. V **non è
modellato** — il manuale lo dichiara indefinito e nessuna regola provata
lo riproduce (meglio 97,77%), quindi indovinarlo sarebbe conoscenza
fabbricata.

*Difetto 2 — il predecremento con registro uguale.* `-(Ay),-(Ax)` con
`Ay == Ax` decrementa **due volte**; noi rileggevamo il registro, che
viene riscritto solo dopo entrambi gli accessi, quindi i due operandi
venivano dallo stesso indirizzo. Trovato dai vettori: esattamente i 153
casi di ABCD e i 147 di SBCD. Presente anche in **ADDX e SUBX** — otto
handler corretti in totale, perché correggere il BCD lasciando ADDX rotto
sapendolo non era difendibile.

**Quarantena MCL68.** Correggere l'aritmetica non ha fatto passare il
test ABCD di MCL68, e l'indagine ha mostrato che *non può* passare: le
sue tre costanti attese non sono coerenti sotto nessun algoritmo (il
conteggio riporti corrisponde alla regola vecchia, le somme a nessuna
delle due). Sono il comportamento di Easy68K su cifre non decimali. Il
runner guadagna una tabella di quarantena, ciascuna voce con
giustificazione scritta e stampata a ogni esecuzione (S-6 di R0367
applicata). **Stretta per costruzione:** ABCD 6 voci, SBCD **2 sole** —
i nostri *risultati* SBCD combaciano esattamente con MCL68, diverge solo
il flag C su 270 casi su 23.716 — e NBCD **nessuna**. Due voci candidate
sono state **rimosse** dopo aver misurato che non scattavano mai.

**Risultato: la suite arriva ad `ALL_DONE`** — il suo terminatore di
successo (*"Loop here when all tests pass"*) — dopo **1.611.724
istruzioni**. 58 famiglie di opcode, ogni asserzione tranne le 8 in
quarantena. Contro i vettori, ABCD/SBCD/NBCD/ADDX.B/SUBX.B sono al
**100%** su registri e memoria. `verify`: 25.435 PASS, zero FAIL.

### Debito registrato: ADDX.W/L e SUBX.W/L restano sbagliati

Misurato **prima e dopo**, mettendo in stash le modifiche di questa
release, così che "preesistente, non introdotto qui" sia evidenza e non
affermazione: registri 63,80% → 67,32% (ADDX.W), 86,24% → 89,52%
(ADDX.L), 62,80% → 65,84% (SUBX.W), 86,00% → 88,96% (SUBX.L). Ogni cifra
è migliorata; resta un secondo difetto distinto nelle forme word e long.
**Soggetto di R0371.**

---

## R0371 — FROZEN (2026-08-25) come **release di indagine**;
## ADR-0019 **RITIRATA**

Partita per cambiare la CPU, finisce dimostrando che non si deve — non
ancora. `git diff` su `src/` e `include/` è **vuoto**.

**Il percorso.** I vettori mostravano che `ADDX.W/L` e `SUBX.W/L` in
memoria sbagliano, e la causa sembrava essere se il side effect di
`-(An)` sopravviva a un Address Error. Redatta ADR-0019 con una regola
unica ("committa prima dell'accesso"), lanciata la revisione
indipendente di Gate 2. **FAIL, nove ritrovamenti bloccanti**, fra cui
F-7: l'evidenza copriva una sola istruzione a una sola taglia mentre il
cambiamento avrebbe toccato lo strato che serve MOVE, Scc e BTST.

**Raccogliere quell'evidenza ha confutato l'ADR.** Il side effect non
committa sempre. Committa in alcune combinazioni istruzione/modo/taglia
e non in altre, in modo **unanime dentro ogni riga**, e lo split è
**specifico dell'istruzione**, non una proprietà del modo di
indirizzamento:

> `MOVE.L -(An),Dn` committa su una lettura long che fallisce (18 casi);
> `ADDX.L -(Ay),-(Ax)` **non** committa (829 casi). Stesso modo, stessa
> taglia, stessa direzione, esiti opposti, nessuna delle due rumorosa.

Una regola formulata a livello dello strato EA non può esprimerlo, e
scegliere fra le due letture disponibili — divergenza reale del
microcodice, oppure incoerenza di MAME — sarebbe conoscenza fabbricata
(§6.4). Distinguerle richiede una traccia bus hardware o documentazione
Motorola sul microcodice: nessuna delle due è disponibile.

**Consegnato:** `tools/vecquery_sideeffect.py` committato, così che le
cifre siano riproducibili (chiude F-18: prima nemmeno Francesco poteva
riderivare 817/761/269/213 da qualcosa di committato); la matrice
misurata per istruzione/modo/taglia; il verdetto di Gate 2 archiviato;
ADR-0019 marcata **Withdrawn**; il debito §24.3 di ADR-0017
**ri-registrato molto meglio caratterizzato** — non più "ADDX.W è al
67%" ma una matrice con righe unanimi e una contraddizione nominata.

**Non consegnato:** ADDX.W/L e SUBX.W/L restano misurabilmente sbagliati.
È l'esito corretto: l'unico cambiamento che li migliorerebbe è quello che
questa release ha appena mostrato di non poter giustificare.

**Cinque errori miei, registrati perché è il processo a generalizzare.**
Due hanno fabbricato falsi controesempi (un filtro sorgente incompleto
su MOVE che faceva sembrare misto uno split in realtà unanime; 26 casi
`Ay == A7` che sembravano non spingere il frame perché il delta di SSP
era 16 e non 14). Tre li ha trovati il Gate 2 nella mia relazione
(761 + 0 ≠ 817 con i 56 mancanti non dichiarati; i 269 contati come
campione aggiuntivo quando sono un sottoinsieme; il corpus chiamato
"hardware-derived" proprio nelle frasi portanti quando è derivato dal
microcodice di MAME). Lo strumento committato gestisce esplicitamente
entrambe le complicazioni di A7 e restringe MOVE alle forme a un solo
accesso, perché nessuna di quelle classi possa ripresentarsi in silenzio.

## R0372 — FROZEN (2026-08-25): un'asserzione congelata che non
## verificava nulla

Ritrovamento indipendente della stessa revisione, verificato da me per
esecuzione diretta prima di accettarlo.
`test_move_l_dn_pi_odd_destination_traps_without_incrementing_an` passava
da sempre per il motivo sbagliato: la sua macro metteva il registro
**sorgente** nel campo **destinazione**, assemblando `$22C0` =
`MOVE.L D0,(A1)+` invece di `MOVE.L D1,(A0)+`. Nessuna trap: pc
0x20→0x22, ssp invariato, e A0 intatto **perché A0 non era nemmeno un
operando**. Entrambe le asserzioni passavano — `== AM_OK` è anche il
ritorno di successo.

Corretta la macro e **rinforzato il test perché non possa tornare vacuo**:
ora asserisce `pc == $200` (vettorizzazione) e `ssp == $300 − 14` (frame
group-0), cose che nessuna istruzione meramente riuscita può produrre.

**Lezione permanente:** in questo progetto `== AM_OK` non è evidenza di
una trap. Un test di Address Error deve asserire l'indirizzo del vettore
e il frame.

Conta per R0371: delle tre asserzioni che fissano il comportamento che
R0371 vuole invertire, **una non conteneva nulla**. La copertura del
percorso di fault è più sottile di quanto la dimensione della suite
suggerisca.

---

## R0373 — FROZEN (2026-08-25): i bit riservati dell'SR non sono memoria

Trovato non da MCL68 e non leggendo il codice, ma dalla **ampiezza**
della sonda: 44 famiglie misurate insieme mettevano `ORItoCCR` a
324/2500 e `EORItoCCR` a 311/2500 accanto ad `ANDItoCCR` a 2500/2500.
Tre istruzioni sorelle, una perfetta — e l'asimmetria *è* l'indizio,
perché AND non può accendere un bit che OR ed EOR accendono.

**Il difetto.** Trattavamo il CCR come largo 8 bit e l'SR come 16. Il
manuale (Sezione 2, verbatim): *"Bits 5, 6, 7, 11, 12, and 14 are
undefined and reserved for future expansion"*, e il Reference Manual su
MOVE from SR: *"Unimplemented bits are read as zeros"*. Trenta punti di
scrittura interessati: RTE, RTR, STOP, MOVE to SR/CCR, ANDI/ORI/EORI to
SR/CCR.

**Il risultato.** **Nove famiglie che scrivono l'SR ora concordano col
corpus su tutti i 2500 casi ciascuna.** RTR 201 → 1615, RTE 1294 → 2025.
Il residuo di RTR è classificato, non lasciato come percentuale: **ogni
caso rimanente ha l'indirizzo di ritorno dispari**, cioè la questione di
confine delle eccezioni che R0371 ha indagato e lasciato aperta.

**Due oracoli in conflitto, risolti dal manuale.** La maschera ha rotto
MCL68 all'istruzione 2.002 — regressione da 1.611.724 che **il cricchetto
di R0369 ha intercettato immediatamente**, esattamente come previsto.
MCL68 fa `move #$275A,SR`, rilegge e pretende `$275A`; il bit 6 di
`$275A` è riservato e noi restituiamo `$271A`.

**MCL68 ha torto, e lo dice il suo stesso upstream.** L'issue
MicroCoreLabs/Projects #6, *"M68k - wrong MOVE from SR test"*, aperta da
Stovent nel 2021 e tuttora aperta, nomina esattamente quel test, dice
che dovrebbe aspettarsi **`$271A`**, e riporta la conferma su **hardware
68000 reale** (un Philips CD-i). Otto check messi in quarantena, ognuno
con la citazione.

È il meccanismo di quarantena che si guadagna il posto: senza, un test
difettoso noto dentro un binario vendorizzato avrebbe bloccato una
correzione su cui manuale, hardware e un secondo emulatore concordano.

Una ridefinizione §24.2, nominata: `test_move_ccr_ai_does_not_misdecode_dn_shape`
asseriva che un CCR scritto a `$FF` si rileggesse `$FF`; ora asserisce
`$1F`, e il suo scopo originale resta verificato.

---

## R0374 — FROZEN (2026-08-25): **VALIDATA SU HARDWARE**

**`aminds_machine` ha girato sulla piattaforma di riferimento.** Non era
mai successo: R0123 aveva validato un echo loop UART il 18/08/2026, e le
**250 release successive** portano tutte `NOT_APPLICABLE` mentre il
modello cresceva a 55.096 righe con bus temporizzato e mappa storica.
È la **seconda Bare-Metal Target Validation nella storia del progetto**.

Francesco ha eseguito `kernel8.img` il 25/08/2026: ogni casella `[PASS]`,
casella "anything unexpected" **vuota**. Tre cose che la cattura
stabilisce, non solo riporta:

- **Il firmware del Pi 4 entra a EL2** — un fatto che la release
  riportava invece di assumerlo, ora registrato; il salto a EL1 funziona.
- **Il marker 4 è stampato**, quindi MMU e cache si sono accese e
  l'output è sopravvissuto al cambio di regime di traduzione: la
  finestra PL011 è davvero Device-nGnRnE. Era indicato in anticipo come
  il modo più probabile di produrre silenzio.
- **`SSP=00071234 PC=00FC5678` con `cck=20`** potevano arrivare solo
  eseguendo il reset attraverso il bus temporizzato, l'overlay e la
  finestra ROM — ed è esattamente perché la release carica una ROM
  sintetica invece di lasciare che ogni registro legga zero.

**Manifest §4.3.1 emendato** con l'approvazione di Francesco: aggiunti
l'*Arm ARM (DDI 0487)* e *BCM2711 ARM Peripherals* come ground truth di
**piattaforma host soltanto**, con confine normativo — nessuna autorità
su Amiga o 68000, e viceversa. Per 373 release il buco era invisibile
perché ogni domanda era una domanda Amiga.

**Il cancello §2.2 si è ripagato subito.** Ricostruendo la catena di
build prima di toccare nulla: la build bare-metal non impostava `-std=`
e **GCC 15 default a C23**, mentre l'host è C17. 55.096 righe validate
come C17 sarebbero state compilate come un linguaggio diverso sotto
`-Werror`, e la "correzione" ovvia sarebbe stata editare `src/machine`.

**Tre previsioni del brief non hanno retto, registrate come tali:**
nessun warning nuovo a `-O2`; nessuna chiamata `memset` sintetizzata dal
compilatore (6 e 1, esattamente gli espliciti); e `.bss` a **1,39 MiB**
non 1,25, perché l'indice di dispatch di ADR-0018 aggiunge 128 KiB che
nessuno aveva contato.

Zero-diff §7 **letteralmente vuoto** su `src/machine/` e
`include/aminds/`.

## R0375 — FROZEN (2026-08-25): **VALIDATA SU HARDWARE, diff IDENTICAL**

Il guest congelato di R0362 sul Pi 4, con criterio di successo **byte-identico**.

**L'artefatto congelato non esisteva.** Il brief §5.1 lo dava per
esistente; R0362 aveva committato `rulez.c` e la regola di build, non il
binario. Sollevato prima di iniziare e risolto: il binario era ancora
nell'albero di build dal 24 agosto, **ricostruisce byte-identico**
(`b9137c74…`, 547 byte), ed è ora committato con il suo hash in
`tests/execution/frozen/`. Due controlli a build-time legano la catena.

**Portate entrambe le metà dell'harness**, non solo quella ovvia: il
servizio `TRAP #15` *e* la metà che **misura** — legge `timing.cck` a
ogni riga e produce gli intervalli che sono il vero criterio di successo.
Senza quella, il target avrebbe stampato venti righe di testo senza
provare quasi nulla.

**Il golden host riproduce esattamente le cifre di R0362**: tutti e venti
gli intervalli con le loro deviazioni individuali, 26.916.013 istruzioni,
134.782.605 colour clock. E la misura odierna sull'host in Release:
**49,381× la velocità reale dell'Amiga**.

Il confronto è un `diff` committato con il comando esatto, perché venti
righe più venti intervalli controllati a occhio non sono una validazione.

16 controlli immagine su 16, zero-diff §7 vuoto, floor host 25.446 PASS.

---

### R0375 — l'esito

**Il `diff` contro il golden committato ha restituito `IDENTICAL`.**
Tutti e venti i valori di `cck` e tutti e venti gli intervalli —
deviazioni individuali comprese, `-2`, `-1`, `-4`, `-8`, … `+0` alla
riga 18 — byte-identici fra un Apple M1 Pro e un Raspberry Pi 4.

Il clock del modello è indipendente dalla piattaforma **per
costruzione**; ora lo è **per misura**, sulla piattaforma di riferimento,
e l'uguaglianza è esatta, non approssimata.

| | wall clock per 38,000 s di tempo Amiga | rapporto |
|---|---|---|
| **Raspberry Pi 4, `-O2`, MMU + cache** | **5,095 s** | **7,45×** |
| host di sviluppo, M1 Pro, `-O3` | 0,770 s | 49,38× |

Generic timer a 54 MHz. L'host è 6,6× più veloce per core.

**Entrambe le previsioni scritte prima della prova hanno tenuto:** il
limite dichiarato era 60 s ("deliberatamente generoso") e la corsa è
durata 5,095 s; la banda prevista era 5–20× più lento dell'host e il
misurato è 6,6×.

**7,45× sulla piattaforma di riferimento è margine comodo**, non una
cifra scomoda — e conta, perché la milestone Custom Chipset ne spenderà
una parte.

## R0376 e R0377 — SODDISFATTE da R0374 e R0375, identificatori ritirati

Il brief §1 le elenca come release separate, ma il brief **stesso** ne
colloca il contenuto altrove: §4 dice che il boot trace è *"a
deliverable, not a convenience"* **di R0374**, e §5.3 mette la misura di
performance **dentro R0375**. §1 e §4/§5.3 assegnano lo stesso lavoro a
due release diverse; sono state implementate dove il brief lo descrive
in dettaglio.

Aprire release il cui intero contenuto sono marker già esistenti, già
funzionanti e già esercitati su hardware sarebbe macchinario senza un
caso (§7.2) e scope creep del tipo che il §8 del brief stesso vieta.
Identificatori ritirati e mai riusati (§10.1), disposizione registrata
in `releases/R0376_*/` e `releases/R0377_*/` con il ragionamento —
inclusa la misura, resa citabile lì per le release di performance
future.

**Se Francesco preferisce che siano aperte formalmente, lo dica: è un
giudizio registrato apertamente, non una decisione presa in silenzio.**

---

## CAMPAGNA GROUP-0 FRAME — aperta 2026-08-25, come R0378–R0383

**Conflitto di numerazione risolto per primo.** Il brief numerava
R0374–R0379, ma quegli identificatori sono già assegnati e congelati
(R0374 e R0375 validate su hardware, R0376/R0377 ritirate) e §10.1 li
rende permanenti. La campagna corre come **R0378–R0383**.

## R0378 — FROZEN (2026-08-25): lo strumento, non una correzione

`git diff` su `src/` e `include/` **vuoto**. Nessun comportamento CPU
cambiato, esattamente come R0371.

**Il §7 è verificato, e più forte di come era formulato.** Il brief
dichiarava la sua tesi portante *"non ancora verificata"* e diceva: se
cade, l'intera sezione è nulla. Il manuale non dice "non affidabilmente
correlato" — dice **unpredictable**:

> *"for bus error and address error, the value stacked for the program
> counter is **unpredictable** and may be incremented from the address
> of the instruction that caused the error"* (Sezione 6)
> *"(two words, which may be up to five words past the instruction being
> executed)"* (Sezione 5)

Il PC impilato **non è una specifica**. Inseguirlo significherebbe
riprodurre il microcodice di MAME invece di implementare l'architettura.
IR, PC e gli 11 bit indefiniti dell'SSW restano fuori scope per tutta la
campagna, ora su base documentale e non mnemonica.

**Consegnato:** `tests/vectors/am68k_frames.c` (emette il *nostro*
frame), `tools/vecquery_frame.py` (confronto parola per parola, bit
definiti e indefiniti dell'SSW **separati**), `tools/frame_sweep.sh`
(127 famiglie, 317.500 casi, 73 secondi).

**Due difetti dello strumento, trovati dalla sua stessa contabilità.**
`MAX_RAM` era 64 e `MOVEM.l` a 16 registri ne serve di più: cinque casi
**scartati in silenzio**, disallineando l'intera famiglia. Scoperto non
leggendo il codice ma contando: 315.000 spazzati contro 317.500. Ora ogni
caso non parsabile emette un marcatore `UNPARSED` visibile e contato.
Uno strumento che accorcia il proprio output in silenzio è peggio di
nessuno strumento.

**Tabella §3 riprodotta**, con le discrepanze registrate e non
riconciliate: refused **5.530 esatti**, SSP diversi **135 esatti**, i tre
campi che divergono al **100% esatti**, e tutte e tre le percentuali dei
campi definiti identiche al decimale (95,8% / 96,4% / 97,8%). I conteggi
assoluti differiscono sotto il 2%.

**Confermato:** la decisione di fault concorda su **47.524 casi su
47.524**. La spiegazione candidata 1 di R0367 — *"i vettori non fanno
fault dove lo facciamo noi"* — è **refutata**.

### Due correzioni al brief

**Una categoria che l'audit non riportava:** **8.067 casi in cui il
corpus solleva un address error e noi no**. 8.026 sono otto famiglie di
trasferimento di controllo con target dispari — BSR 1271, RTS 1237,
JMP 1228, RTR 1215, JSR 1159, Bcc 670, DBcc 632, RTE 614.

**La premessa del §4.5 è refutata.** Il brief sostiene un'incoerenza
interna: *"su RTR fa qualcos'altro… la stessa situazione architetturale
è gestita in due modi diversi dentro questa CPU"*. Misurato: RTR
contribuisce 1.215 a *"solo il corpus solleva"* — la cifra esatta del
§4.5 — e **zero** a *"entrambi sollevano"*. Sulla decisione di fault RTR
si comporta **identicamente** a RTS, JMP, JSR e agli altri.

Ciò che RTR fa di diverso è pubblicare una cella CONVENTION in tutti i
2.500 casi — ma è una convenzione di **timing**, la X-C5, perché la cella
stampata `20(2/0)` della Table 8-12 è semanticamente impossibile. È **la
stessa classe di artefatto che il brief stesso identifica per STOP e
MOVEM**, solo più grande. Il §3 conclude *"il residuo genuino è RTR"*;
lo strumento dice che RTR non è affatto un residuo.

Da qui la regola normativa S-6 della release: **pubblicare una cella
CONVENTION non è prendere un'eccezione.** Un modello ha preso
un'eccezione group-0 quando ha pubblicato quella cella **e** lo stack
supervisore si è mosso di esattamente 14 byte.

**Conseguenza: R0383 va ri-scopato.** Non c'è un'incoerenza specifica di
RTR da chiudere. C'è **una** domanda architetturale uniforme su otto
famiglie e 8.026 casi: un 68000 rileva un indirizzo di istruzione
dispari dentro l'istruzione che trasferisce, o al prefetch successivo?
Il §4.5 stesso anticipa che se serve un modello di prefetch la release
si ferma e passa la domanda a Francesco.

---

## R0379–R0383 — la campagna group-0, completata (2026-08-25)

**R0379 — MOVE from SR esegue la sua lettura di destinazione. FROZEN.**
Pubblicavamo un ciclo di bus che non eseguivamo: celle `{12,2,1}`, due
letture, contro una fetch e una scrittura. **Il repository lo sapeva
già**: R0349 lo aveva trovato il 23/08, registrato come deviazione
numerata **X-P14/S-4**, e scritto *"registrata, non riparata"*. Base
documentale: Table 8-12 dà `8(1/1)+` e Table 8-1 dice che il tempo di EA
*"includes… fetching the memory operand"*. Scope **misurato**: MOVE from
SR 1118/1118 e Scc 2096/2096 leggono, CLR 3197/3197 lo faceva già, MOVE
**no**. Scc era un difetto **nostro**, di R0368. **978 divergenze SSW
chiuse.** Una ridefinizione §24.2 nominata.

**R0380 — codici funzione PC-relative. Registrato, non cambiato.**
Il manuale definisce la codifica **due volte** (Table 3-3 e 6-1) ma **non
dice** quale spazio asserisca una lettura PC-relative: in tutto il
documento solo due frasi legano program e data space, entrambe sui
vettori. Il §4.2 istruiva che in quel caso la modifica aspetta. Misura
pulitissima: **1.022 su 1.022**, due soli valori, e decodificando ogni
opcode **522 `(d8,PC,Xn)` e 500 `(d16,PC)`, nient'altro**. Corretta anche
la nota di R0379 su un residuo di 36: non c'è residuo — 978 + 1.022
esauriscono le 2.000 originali. **Il caso per decidere diversamente è
scritto nella release**: il manuale non dichiara inaffidabile il codice
funzione, e R0370 è precedente per il comportamento su cui il manuale
tace. Una parola di Francesco e diventa una riga.

**R0381 — l'ordine di commit dell'SR è la domanda di R0371. FROZEN,
nessun cambiamento.** Il brief la descriveva **al contrario**: il nostro
SR impilato è sempre l'iniziale (non aggiorniamo affatto), il corpus
aggiorna prima del fault. Una regola sembrava pulita — i flag si
calcolano dopo la lettura sorgente e prima della scrittura — ed è
unanime sulla metà "fault in lettura" (839/839, 869/869) e perfetta su
MOVE.w (44 eccezioni apparenti, **tutte coincidenze, zero non
spiegate**). **MOVE.l la rompe: 111 casi genuini.** Stesso split per
taglia di R0371. Non sono due debiti: è **un fenomeno** — cosa ha già
committato il 68000 quando prende un fault group-0 — visto attraverso
due pezzi di stato.

**R0382 — quale ciclo word riporta un long che fallisce. FROZEN.**
Un long è **due cicli word** e il frame riporta **il primo tentato**.
Misurato sull'**ordine** degli accessi nei casi *senza* fault, non
dedotto da dove cadevano i fault: lettura ordinaria a `-(An)` parte da
`An−4` (160/160, 234/234), scrittura ordinaria da `An−2` (234/234),
**ADDX/SUBX da `An−2` per entrambe le letture e la scrittura** (344/344
ciascuna) perché sono multiprecisione e trasferiscono la parola bassa per
prima. Quella regola spiega **tutto**, incluso perché CLR/NEG/NOT/NEGX
concordavano da sempre: la loro lettura viene prima. **1.694 divergenze
→ zero. 47.389 su 47.389.**

**R0383 — il fault su target dispari è S-1. FROZEN, consegnato a
Francesco.** Scope corretto da R0378: non l'incoerenza RTR (refutata) ma
**8.026 casi su otto famiglie**. §6.3.10 verbatim: *"An address error
exception occurs when the processor attempts to access… an instruction
at an odd address."* **Noi lo implementiamo già**: traccia diretta di
`JMP $1001` → il passo successivo solleva l'eccezione con SSW `$001E`,
indirizzo `$00001001`, vettore 3, frame da 14 byte. **Stessa eccezione,
stesso status word, stesso indirizzo, stesso vettore — un passo dopo**,
perché il 68000 fa la prefetch e noi no. Chiuderlo *è* la pipeline.
Proposta §6.3 aperta, con costi e raccomandazione di **non farlo ora**.

### Stato del frame group-0 a fine campagna

| campo | divergenze |
|---|---|
| indirizzo di accesso | **0** (era 1.694) |
| bit definiti dell'SSW | 1.022 (era 2.000) — tutti PC-relative, R0380 |
| registro di stato | 1.047 — R0381, non enunciabile |
| IR, PC, 11 bit indefiniti dell'SSW | 100%, **fuori scope su base documentale** |

`verify` 25.446 PASS zero FAIL, MCL68 ad `ALL_DONE`, cricchetto tenuto in
ogni release.

## Appendice del brief — registrata, non piegata nella campagna

**5.530 casi `NOT_IMPLEMENTED`**, buchi di decodifica senza rapporto col
frame group-0, che appartengono a release proprie:

- **`ADD`/`SUB`/`CMP` con `An` diretto come sorgente**, word e long
  (`D24B` = `ADD.W A3,D1`, `B04D` = `CMP.W A5,D0`, `9848` = `SUB.W A0,D4`).
  Contati: ADD.w 121, CMP.w 262, SUB.w 93. **Emessi da output di
  compilatore ordinario.**
- **`AND` byte e word con displacement PC-relative** (`C03A`, `C07A`).
  Contati: AND.b 28, AND.w 26.
- **Trap emulatore Line A e Line F** — `ILLEGAL_LINEA` e `ILLEGAL_LINEF`,
  **2.500 su 2.500 rifiutati ciascuno**. **Line F è usato da Kickstart.**

Nessuno dei due gruppi può essere portato nella milestone Historical Boot.

---

## Next Atomic Action

**Nessuna release aperta.** Prossimi passi naturali, in ordine di
dipendenza, quando Francesco li confermerà: (1) la ripetizione
bare-metal su Raspberry Pi 4 degli stessi binari (Release separata già
prevista dalla richiesta; la Bare-Metal Target Validation resta sua);
(2) l'eventuale campagna di completamento della matrice MOVE (voce
registrata in R0360 §5). La prossima milestone si apre solo per
Roadmap §12 e su conferma di Francesco — aggiornare il passo 1 di
CLAUDE.md quando il nuovo state file esisterà. Il target Kickstart
1.3 (v34.5) per Historical Boot è registrato qui e in R0358.

*(Storico — il piano originario di R0357, eseguito come sopra:* Gate 1 (specs) →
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
emendata di ADR-0015). — eseguito; vedi le sezioni di chiusura sopra.)*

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
