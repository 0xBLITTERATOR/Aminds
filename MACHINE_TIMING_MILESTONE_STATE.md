# Machine Timing Milestone — Persistent State
> **CLOSED HISTORY (2026-08-24).** The milestone completed in all four
> components (R0325–R0353; ADR-0013/0014/0015); Francesco closed it and
> opened Memory System by live instruction («continua con Memory
> System»), which also ratifies-by-instruction the five consolidated
> items listed in the final Milestone status below — his explicit word
> remains welcome on each. Kept for precedent, like
> CPU_MILESTONE_STATE.md. The active file is now
> **MEMORY_SYSTEM_MILESTONE_STATE.md**.

This file is the resumption point for work on the "Machine Timing"
milestone (Aminds Strategic Roadmap v1.3, Sec 9), opened on 2026-08-22 at
Francesco's instruction after the CPU Architecture milestone reached the
end of what it could do without a clock (see `CPU_MILESTONE_STATE.md`,
closing state after R0324 — that file is now closed history, kept for
precedent). On any restart or new session, read this file together with
`CLAUDE.md`, the Manifest, the Roadmap, every ADR (0001–0014),
`docs/guides/CONCURRENT_RELEASE_PROTOCOL.md` (including the Gate Model
Policy), and the active Release's own folder, then resume from "Next
Atomic Action" below.

**Standing rules that do not change with the milestone:** Francesco's
COMPREHENSIVE AUTONOMY grant applies once oriented; the one exception with
no exceptions is Bare-Metal Target Validation on physical Raspberry Pi 4
hardware — Francesco alone, never attempted or simulated; stop and hand
off cleanly when a Release reaches it. No Fabricated Knowledge
(Manifest Sec 6.4): what the primary sources do not settle is a recorded
hypothesis, never a silent fact.

**Milestone-specific rule — design-phase model override (`CLAUDE.md`,
"Machine Timing milestone — design-phase model override"):** research,
design, technical specification and the Gate 2 review of this milestone's
design phase run on **Fable 5 at effort Max** (`/model fable` in the
orchestrating session for Gates 0–1; `gate-architecture-review` invoked
explicitly with `model: fable` for Gate 2). Fallback, only if Fable is
confirmed unavailable for a specific invocation: Opus at Max, with the
substitution recorded in that Gate's own output (Gate Model Policy rule
14 — no silent escalation). Gate 3 is *not* covered by the override: it
is decided per Release at Gate 2 and recorded in the Release Document.

---

## Milestone status

**LA MILESTONE MACHINE TIMING E' COMPLETA NEI SUOI QUATTRO COMPONENTI —
IN ATTESA DELLA RATIFICA DI FRANCESCO (2026-08-24).**

| Componente | Stato |
|---|---|
| Master clock CCK + step clausola (i) — ADR-0013, R0325 | completo |
| Esposizione del timing — ADR-0014, R0326 + campagna R0327–R0351 (1.165/1.165) | completo |
| Percorso bus temporizzato — ADR-0015, R0352 | completo |
| Poll di boundary, clausola (ii), STOP, X-C7 — ADR-0015, R0353 | completo |

`am_machine_step` e' la definizione a tre clausole completa che
ADR-0003 aveva obbligato e ADR-0013 Decision 2 ha specificato. La
macchina composta esegue nel tempo CCK, addebita ogni istruzione al suo
costo documentato, campiona gli interrupt al boundary, ferma ed esce
dallo STOP storicamente. Regressione: **23.797 [PASS], 0 [FAIL], 118
banner, 0 warning.**

**R0353 FROZEN (2026-08-24)** — poll di boundary (H-7), regola del
fronte level-7 (un 7 tenuto non ri-scatta), clausola (ii) addebitata
attraverso LO STESSO motore di boundary della (iii) (un solo percorso
di addebito), stato `stopped` su `am_cpu_t` (scrittori: `handle_stop`
imposta, `am_cpu_request_autovector_interrupt` azzera sull'entry presa;
il loop macchina non lo scrive mai), **X-C7** pubblicata
(CONVENTION 44(5/3), footnote IACK dichiarata, H-6 aperta), STOP esce
solo per clausola (ii) — le due meta' di ADR-0012 insieme. **X-P16**
registrata dalla correzione flaggata al Gate 3: l'entry cablata esegue
realmente (2/3), TRE read sotto il pubblicato (5/3), da due cause
tenute distinte — la coppia prefetch S-1 (come X-P15 per RESET) piu' il
ciclo di ACKNOWLEDGE mai eseguito (confine di scope di ADR-0012; ed e'
esattamente il ciclo la cui assunzione a 4 clock rende X-C7 una
convenzione). Una deviazione zero-diff dichiarata, Manifest §11.1
applicato: il test congelato R0326
`test_the_interrupt_primitive_publishes_nothing` asseriva l'ASSENZA
esattamente della pubblicazione che ADR-0015 D10 richiede — riscritto
stile R0345 con l'aspettativa superata conservata nel commento.
Riesame di ADR-0012 discharged con traccia citata per riga (due dei
tre trigger scattati; la composizione regge, argomento piu' forte di
R0324: durante la vita dell'sr intermedio non avviene ALCUN ciclo bus).
**Terza scoperta emergente di forma storica:** la clausola (i) vale 1
CCK — dispari — quindi una CPU ferma per un numero dispari di step si
sveglia mis-fasata e paga un CCK di denial H-3 (famiglia del re-phase
per-scanline di R0352; meccanismo nuovo: l'ozio della CPU, non il
beam). Gate 4 rieseguito indipendentemente: 23.797/0/118/0, rc 0.

**RATIFICHE CONSOLIDATE IN ATTESA DI FRANCESCO** *(EVASE: ratifica
scritta di Francesco, 2026-08-24 — "Ratifica Francesco — Memory System
+ Configurazione Macchina", §1: ADR-0015 ratificata; le deviazioni
rule-14 prese atto. Lista storica conservata sotto.)*:
1. **ADR-0015 → Accepted** (ora "subject to ratification"): l'unione
   Gate 2 a 13 item e' applicata; i due rapporti verbatim in
   `R0352/docs/`; la domanda storica e' «applico le modifiche e
   approvi?» — le modifiche sono gia' applicate sotto l'istruzione di
   continuazione, resta l'approvazione.
2. **La progressione R0352/R0353 sotto l'istruzione «continua senza
   fermarti con tutte le release»** — eseguita col meccanismo Gate 3
   registrato dai review (Opus via subagent), Gate 4 in sessione con
   gap rule-14 dichiarato.
3. **La correzione dell'esempio X-C6** portata dentro ADR-0015 al Gate
   3 (l'illustrazione di H-8 non esisteva nel dispatch).
4. **La riga H-8 e la rinumerazione 1.164→1.165** nei documenti vivi.
5. **Chiusura milestone e apertura della successiva (Memory System,
   Roadmap):** decisione SUA — questo file resta attivo finche' non la
   prende; la sessione non apre milestone di propria iniziativa.

---

**R0352 FROZEN (2026-08-23) — il percorso bus temporizzato: la prima
meta' implementativa di ADR-0015. La macchina composta ora ESEGUE nel
tempo CCK.** `am_bus` possiede arbitraggio (regola slot-pari su hpos,
H-3, parita' dalla struttura di Figure 6-9), ordine per-CCK
(Timing → partecipanti via `am_chipset_tick` no-op → accesso CPU) e
contabilita' del debito (modello deferred-elapse: ogni trasferimento
avviene AL CCK del grant onorando i 2 CCK del ciclo di Decision 4). I
sei accessor esistenti SONO il percorso temporizzato — **zero diff su
`am_cpu.h` E `am_cpu.c`**, l'intero punto della direzione C3 di
ADR-0013. `am_machine_step` clausola (iii) reale: addebito di boundary
`n/2 − 2·cicli` da `last_instruction_timing`, col contratto difensivo
dell'unione Gate 2 (refuse-to-charge su UNAVAILABLE/NONE, errore su `n`
dispari, X-C6 gated dall'invariante `4(r+w) ≤ n` — scansione a 1.080
asserzioni, 0 violazioni, celle piu' strette esattamente
all'uguaglianza). Reset riordinato, fine NORMATIVA a `cck == 20`
(X-P15 registrata: 4 read reali contro 6 documentati, coppia prefetch
S-1). Determinismo raffinato per D8 (wiring = identita', helper di
uguaglianza-di-stato nelle due suite toccate, topologia e costanza
asserite).

**Gate 3 eseguito come registrato da entrambi i pass del Gate 2: Opus
via `gate-new-mechanism-implementation`, primo run verde.** Due
scoperte genuine di Gate 3: (1) l'illustrazione di H-8
`MOVE.L (xxx).L,(xxx).L` NON ha riga di dispatch (nessuna MOVE
memoria-memoria e' decodificata) — l'esempio lavorato di X-C6 e'
`ADDI.L #imm,(xxx).L` trapped sul read di destinazione, 28 CCK concessi
vs 25 pubblicati; corretto in ADR, record e riga H-8 di questo file;
(2) **il ri-fasamento spontaneo una-volta-per-scanline**: la linea PAL
di 227 CCK (dispari) ri-fasa la griglia degli slot pari a ogni confine
di linea, quindi un programma rettilineo su bus scarico paga un CCK di
attesa per linea — comportamento di forma storica emerso dal modello,
dentro la classe event-accurate di H-2/H-3, rilevante per la pista
Visual68000.

Gate 4 rieseguito indipendentemente dalla sessione orchestrante:
**23.659 `[PASS]`, 0 `[FAIL]`, 117 banner, 0 warning, rc 0**
(23.523 + 124 + 2 + 8 + 2, riconciliato esattamente), piu' spot review
di `am_bus_cpu_cycle`, `am_bus_instruction_boundary` e del `read32`
diviso. Nota rule-14: default Sonnet di Gate 4 non disponibile in
sessione (Fable per scelta CLI di Francesco); gap dichiarato.

---

**FASE DI DESIGN DI ADR-0015 APERTA (2026-08-23) — R0352, il percorso
bus temporizzato.** Autorizzata esplicitamente da Francesco («procedi
con la fase di design»), sulla configurazione di modello che la policy
prescrive: sessione su `claude-fable-5[1m]` impostata da lui via CLI,
pin di repo `fable`/fallback `opus` in vigore, effort `xhigh` (la
discrepanza nominale xhigh/"Max" di R0326 resta aperta e ridichiarata).

Prodotti finora: **il record di evidenze di Gate 0**
(`releases/R0352_Machine_Timing_Timed_Bus_Path/docs/gate0_bus_path_design_record.md`
— inventario obbligazioni (a)-(i) + registrati; tre scoperte contro il
codice: la collisione puntatori-di-cablaggio vs memcmp cross-istanza
dello skeleton, la misura degli intermedi `const`, l'assenza di stato
STOP su `am_cpu_t`; e le trascrizioni dalle fonti: l'ordine delle parole
a 32 bit regolato dal TESTO del manuale — «the second word of that
operand is located at address n+2» — non dalla figura; i limiti di
Appendix B per H-6; la parita' H-3 presa dalla struttura di Figure 6-9
per disciplina F-13) e **ADR-0015 Proposed**
(`docs/adr/0015-timed-bus-path.md`, 13 decisioni: modulo `am_bus`;
attacco su `am_memory_t` con i sei accessor esistenti come percorso
temporizzato e sestetto `storage_*` non temporizzato; ordine per-CCK;
clausola (iii) con addebito del resto da `last_instruction_timing`;
contratto di fallimento; **X-C6** per il resto negativo di H-8;
contratto di determinismo raffinato «wiring is identity, not state»;
reset riordinato timing→chipset→memory→cpu con cck=20 e **X-P15**;
clausola (ii)+STOP+poll+**X-C7** decisi qui e implementati da R0353;
split in due release; S-2 confermata senza primitiva di lock; conferme
strutturali D5/D6 programmate come obblighi di Gate).

**GATE 2 COMPLETATO (2026-08-23), fase di design CHIUSA.** Due
passaggi indipendenti su Fable, entrambi PASS WITH CONDITIONS (pass 1:
10 condizioni; pass 2, eseguito CIECO col verdetto congelato prima
della riconciliazione: 7; il primo tentativo del pass 2 e' morto per
limite di sessione PRIMA di scrivere alcunche' — retry riuscito su
Fable, nessun fallback Opus). **Unione fusa e de-duplicata: 13 item
obbligatori** (pass 2, Appendice A.5), **tutti applicati** al testo
dell'ADR, al record di Gate 0 e alle nuove specs di Gate 1 (commit
`49e60cf`). Una contraddizione fattuale risolta con verifica a tre
metodi al commit citato: **la dispatch table ha 1.165 righe, non
1.164** — il regex di conteggio della campagna perdeva la riga NOP a
mask letterale; la conclusione 100%/zero-UNAVAILABLE regge, i conteggi
assoluti nei documenti vivi sono corretti qui.

**ADR-0015: Accepted SUBJECT TO RATIFICATION** — sotto l'istruzione
viva di continuazione di Francesco del 2026-08-23 («continua senza
fermarti con tutte le release della milestone "Machine Timing"»), data
DOPO che il verdetto del pass 1 gli era stato riportato; stesso
pattern della rinumerazione ADR applicata a R0326 sotto il grant di
autonomia. La ratifica esplicita resta sua.

**Chiusura del pin di fase design — scoperta collaterale:** il pin
`fable`/`opus` NON e' mai stato committato (HEAD non ha mai avuto le
due chiavi; il pin viveva solo su disco — e' QUESTA la "M
.claude/settings.json" perpetua osservata da R0328 in poi, ora
spiegata). Chiavi rimosse dal disco; il file coincide di nuovo con
HEAD; nessun commit necessario. Le sessioni future partono dal model
del settings utente.

**Decisione modello per Gate 3 (registrata da entrambi i pass, P2-R1):
Opus via `gate-new-mechanism-implementation`**; fallback in sessione
principale solo su indisponibilita' confermata, registrandola. Gate 4:
default Sonnet non disponibile in sessione (sessione su Fable per
scelta CLI di Francesco) — gap dichiarato per rule 14, si procede sul
modello in vigore.

---

**IL ROLLOUT DEI DATI DI INSTRUCTION TIMING E' COMPLETO. 1164 righe
dispatch su 1164 pubblicano; nessuna legge piu' `UNAVAILABLE`.**

**R0351 FROZEN (2026-08-23) — batch B17: il residuo stellato di Table
8-4 (MULU/MULS/DIVU/DIVS, 43 righe). Ultimo batch di dati della
campagna.**

**(1) Una decisione che ADR-0014 aveva lasciato aperta apposta.**
Decision 5 mette MULS/MULU in Classe M «**unless their batch adopts the
documented exact formula**». La clausola fa lavoro vero: dice di non
ripiegare sul massimo solo perche' la cella e' stellata. F-10 stampa la
formula per intero per entrambi — MULU conta gli uni; MULS concatena il
sorgente con uno zero come LSB e conta i pattern 10 o 01 nei 17 bit —
quindi Manifest Sec 6.4 non ha obiezioni e Sec 7.3 (Fedelta' Storica
per prima) decide: **MULU/MULS pubblicano EXACT** con `n` calcolato per
esecuzione. **DIVU/DIVS restano MAXIMUM**: la fonte non da' loro alcuna
formula, solo «less than 10% difference between the best- and
worst-case timings», e derivarne una sarebbe fabbricazione. Adottare
una formula dove esiste e rifiutarsi di inventarla dove non esiste e'
la stessa regola applicata in due direzioni.

**(2) Le due regole di conteggio riconciliano con la cella stampata.**
Caso peggiore MULU `$FFFF` (16 uni) → 38+32 = **70**; caso peggiore
MULS `$5555` (nominato dalla fonte stessa) → **70**. Entrambe finiscono
esattamente sul massimo stellato stampato, da regole che contano cose
del tutto diverse. La suite asserisce anche i valori incrociati (MULU a
`$5555` = 54, MULS a `$FFFF` = 40), altrimenti due formule che
coincidessero ovunque sarebbero passate come due genuinamente distinte.

**(3) Il placeholder si ritira senza successore — riscrittura, non
sostituzione.** Dal R0326 la campagna ha sempre tenuto un opcode
deliberatamente non attaccato come dimostrazione viva che il row gate
maschera davvero i dati mancanti. Si e' spostato sei volte:
`MOVE.L (An),Dn` → `CLR.W` → `TST.W` → `ASL.W (An)` → `CMPM.W` →
`MULU.W (An)`. R0348 aveva scelto l'ultimo apposta per longevita', cosi'
che questo fosse il salto finale. **Lo e' stato: non esiste un settimo
placeholder perche' non resta nulla di non attaccato.** I quattro call
site sono stati riscritti (precedente R0345): il test dell'access count
misurava una forma senza poter asserire nulla su una cella documentata,
perche' non ne esisteva una — ora la misura viene confrontata. Quella
singola riga cambiata e' la campagna in miniatura. Il test sulla forma
trapped ha avuto la riscrittura migliore: la sua vecchia asserzione non
e' piu' esercitabile, la nuova protegge un fatto permanente — un'esecuzione
consumata da un Address Error pubblica il costo dell'**entry**, non
dell'istruzione (X-C2), ed e' il motivo per cui ogni handler tiene la
propria publish fuori dal percorso trapped.

Gate 4: **23.523 `[PASS]`, 0 `[FAIL]`, 116 banner, 0 warning, rc 0**.
`include/aminds/am_cpu.h` intatto — come a tutti e venticinque i batch.

---

**R0350 FROZEN (2026-08-23) — batch B16: Table 8-13 (MOVEP, 4 righe).**
MOVEP e' l'unica istruzione della campagna i cui conteggi documentati
sono conteggi di BYTE, non di parole: trasferisce byte alternati su
indirizzi dispari/pari consecutivi. Verificato contro tutti e quattro
gli handler prima di scrivere qualsiasi costante, cosi' che le cifre
pubblicate siano giuste **per la ragione per cui il modello si comporta
cosi'**, non per coincidenza. Tutte e 4 combaciano. Gate 4: 23.426
`[PASS]`, primo run pulito.

**R0349 FROZEN (2026-08-23) — batch B15: Table 8-12 (Miscellaneous, 64
righe) piu' ILLEGAL = 65. Tabella chiusa, e **la lista di quarantena di
R0326 Sec 8.3 e' completamente discaricata**: nessuna cella della
campagna resta piu' trattenuta.**

**(1) X-C5 — RTR, segnalata su base SEMANTICA e risolta dal codice.**
Le altre tre celle in quarantena erano segnalate per pattern di colonna;
questa perche' il valore non poteva essere VERO (RTR deve leggere almeno
quattro parole: opcode, parola CCR, PC alto, PC basso). Quella
differenza nel TIPO di flag ha determinato come si potesse risolvere:
un flag di pattern si risolve solo contro l'immagine di pagina o per
convenzione, uno semantico si risolve contro l'implementazione.
`handle_rtr` esegue esattamente 4 read word-equivalenti. Tre ragioni
indipendenti convergono: (a) il conteggio reale conferma l'argomento di
R0326; (b) col valore stampato `20(2/0)` il modello ECCEDEREBBE il
documentato di 2, direzione che il prefetch non puo' produrre; (c) col
valore registrato `20(5/0)` RTR mostra lo stesso −1 dei fratelli
strutturali RTS `16(4/0)` e RTE `20(5/0)`, misurati nella stessa
esecuzione. Pubblicata come **kind CONVENTION**. Immagine di pagina non
ottenuta — dichiarato.

**(2) L'asimmetria MOVE to CCR / MOVE to SR: SPIEGATA, non ri-annotata.**
R0326 l'aveva notata (`12(1/0)` accanto a `12(2/0)`), giudicata
possibile e lasciata fuori dalla quarantena — una decisione presa senza
evidenza, la posizione onesta allora. La misura la fornisce: **MOVE to
CCR combacia a tutti e 12 i suoi modi; MOVE to SR e' un read piu' alto
a tutti e 12**. Lo split perfettamente pulito esclude un refuso. Causa
comportamentale: MOVE to SR puo' cambiare i bit S e T, quindi
l'hardware reale ricarica la coda di prefetch; MOVE to CCR tocca solo i
codici di condizione. L'istinto di R0326 era giusto; ora si puo' dire
**perche'**.

**(3) La campagna ha trovato un'INCOERENZA NEL MODELLO CPU — S-4 /
X-P14.** MOVE from SR verso memoria documenta `8(1/1)`, la stessa forma
read-modify-write di CLR. R0338 aveva confermato che questo modello la
implementa per CLR (`handle_clr_w_ai` fa un read reale in `discarded`,
con commento che cita l'hardware). `handle_move_sr_dest_*` **no**:
scrivono senza leggere prima, a tutti e 7 i modi memoria. Due handler
dello stesso codebase, stessa forma di bus documentata, comportamenti
diversi. **Solo il cross-check strumentato della campagna poteva
farlo emergere**, perche' nient'altro confronta il traffico bus reale di
un handler con cio' che il manuale dice debba fare: la campagna e'
anche un test differenziale della CPU contro la Section 8, non solo
attaccatura di dati. Registrata con helper proprio (accorparla a S-1
avrebbe messo una causa falsa nel record) e **deliberatamente NON
riparata** — renderli coerenti e' lavoro di architettura CPU, fuori
scope (Manifest Sec 6.5). Vedi il registro dei gap sotto.

**(4) Due errori di collocazione della publish, entrambi presi dai
test.** TRAPV era finita sul percorso di trap mentre la riga documenta
il caso no-trap. E CHK — collocata prima della tail call all'helper
condiviso, che sembrava corretta per entrambi gli esiti — e' stata
confutata da un **test congelato di epoca R0326** che asserisce che CHK
lascia `am_cpu_t` invariata byte per byte sul percorso di FALLIMENTO:
`last_instruction_timing` fa parte di quella struct. `chk_check_bounds`
ora prende la cella e pubblica solo sul ramo in-bounds. Nessuno dei due
sarebbe emerso rileggendo il codice; entrambi sono emersi eseguendolo.
Seconda volta nella campagna che un confronto congelato su struct
intera prende un errore di collocazione.

Gate 4: **23.410 `[PASS]`, 0 `[FAIL]`, 114 banner, 0 warning, rc 0**;
23.410 − 229 = 23.181, esatta baseline di R0348.
`include/aminds/am_cpu.h` intatto. **Model note (rule 14):** Opus,
scelta CLI di Francesco.

**R0348 FROZEN (2026-08-23) — batch B14: Table 8-11 (Multiprecision,
19 righe). Tabella chiusa. Discarica l'obbligo di sostituzione del
placeholder.**

**(1) Tutte e 19 le forme combaciano — registrato come RISULTATO, non
come silenzio.** Nessuna voce di exception list, nessuna convenzione
numerata, nessuna semplificazione dichiarata, nessun flag di
trascrizione: prima tabella dalla 8-5 senza nulla in sospeso. Vale la
pena dirlo esplicitamente: a questo punto la campagna ha accumulato
S-2 (bus lock di TAS), S-3 (parola extra di MOVEM) e sei voci Class P
su Bcc/BRA/BSR/DBcc/JMP/JSR/MOVEM. Lasciato non qualificato,
quell'accumulo si potrebbe leggere come una **deriva sistematica** tra
le cifre del manuale e questo modello. Table 8-11 e' la controprova:
19 forme, tre famiglie, entrambe le direzioni, registro e memoria, e
ogni cifra stampata e' semplicemente vera del modello com'e' scritto.
Le divergenze registrate altrove sono fatti **localizzati** su
istruzioni specifiche, non una deriva.

**(2) Placeholder: quinto passaggio del testimone, scelto per
longevita'.** `MOVE.L (An),Dn` (R0327) → `CLR.W` (R0338) → `TST.W`
(R0342) → `ASL.W (An)` (R0343) → `CMPM.W (An)+,(An)+` (R0345) →
**`MULU.W (An),D0`** (`AM_CPU_OPCODE_MULU_W_AI_MATCH = 0xC0D0`,
`handle_mulu_w_ai`). Due vincoli hanno guidato la scelta, ed **entrambi
sono ora scritti nei commenti dei test stessi** invece di vivere solo
in un release document dove il batch successivo doveva andarli a
cercare:
- **word o long, mai byte** — il test sul percorso trapped ha bisogno
  di un accesso che fallisca davvero a indirizzo dispari, e un accesso
  byte non fallisce mai (vincolo emerso a R0345);
- **longevita'** — `MULU.W (An)` appartiene al residuo stellato di
  Table 8-4 (MULU/MULS/DIVU/DIVS), che e' **l'ultimo batch rimasto
  alla campagna**. Le forme memoria di Table 8-12 o MOVEP avrebbero
  funzionato ma sarebbero state ritirate due batch dopo, forzando
  un altro swap. Questo dovrebbe essere l'ultimo passaggio.
Gate 4 eseguito PRIMA dello swap: fallito su tutti e tre i call site
che asseriscono. Il quarto (`test_publication_is_deterministic`) non
asserisce un `kind` e non e' fallito; commento corretto per
accuratezza.

Gate 4: **23.181 `[PASS]`, 0 `[FAIL]`, 113 banner, 0 warning, rc 0**;
23.181 − 76 = 23.105, esatta baseline di R0347.
`include/aminds/am_cpu.h` intatto. **Model note (rule 14):** Opus,
scelta CLI di Francesco.

**R0347 FROZEN (2026-08-23) — batch B13: MOVEM (28 righe). Table 8-10
CHIUSA. Il batch piu' articolato della campagna finora, e discarica la
quarantena che R0326 aveva imposto diciannove Release prima.**

**(1) Quarantena R0326 Sec 8.3 discaricata → X-C3 e X-C4.** La regola
congelata: quelle due celle «may not be attached by any batch until the
User's Manual page image confirms them, or - if the image is
unobtainable - until the batch registers a numbered convention with the
proposed value». **L'immagine di pagina NON e' stata ottenuta** — la
sessione non puo' ottenerla, ed e' dichiarato esplicitamente invece che
lasciato implicito; il controllo resta disponibile a Francesco. Presa
la via della convenzione numerata:
- **X-C3** MOVEM.L M→R `(An)+` = `12+8n(3+2n/0)` (stampato `3+n`)
- **X-C4** MOVEM.W M→R `(d16,PC)` = `16+4n(4+n/0)` (stampato `4n`)
Entrambe pubblicano **kind CONVENTION**, non EXACT, cosi' la differenza
tra convenzione di progetto e trascrizione e' leggibile a macchina.
**Corroborazione misurata, non fiducia:** a n=8, MOVEM.L `(An)+` esegue
realmente 18 read; il valore stampato ne documenterebbe 11 (il modello
ECCEDEREBBE il documentato di 7 — direzione che nessuna semplificazione
di prefetch puo' produrre), quello registrato 19 → −1, lo stesso −1 che
mostrano tutte e sedici le forme M→R. Per `(d16,PC)` a n=8: reali 11,
stampato 32, registrato 12. **A n=1 le due letture coincidono**, motivo
per cui ogni forma e' asserita a n=1, 8 E 16.

**(2) Prima forma in cui `n`, `r` E `w` scalano tutti col conteggio.**
R0343 calcolava solo `n`. Serviva una struct file-local a sei
coefficienti (`am_cpu_movem_timing_t`) piu' popcount e helper di
publish. ADR-0014 Decision 4 nomina `12+4n` accanto a `6+2n` con «n
supplied by the handler», quindi nessun Gate 2: la struct e' la
rappresentazione di una provvista gia' approvata, non una sua
estensione. Nessun tipo pubblico, nessun cambio di header, nessuno
stato CPU nuovo.

**(3) Nuova semplificazione dichiarata S-3 e voce X-P12.** Tutte e 16 le
forme M→R eseguono un read in meno del documentato: il MC68000 legge una
parola OLTRE l'ultimo registro trasferito, questo modello no. **NON e'
il fetch-ahead S-1** — e' un comportamento del loop di trasferimento.
Riusare `expect_recorded_difference` avrebbe scritto una causa falsa in
tutti e 32 i messaggi di asserzione, quindi helper dedicato
(`expect_movem_extra_read_difference`), stessa disciplina di TAS a
R0340. Le 12 forme R→M combaciano esattamente, e proprio quel contrasto
rende credibile il deficit sul lato read.

Gate 4: **23.105 `[PASS]`, 0 `[FAIL]`, 112 banner, 0 warning, rc 0**;
23.105 − 248 = 22.857, esatta baseline di R0346.
`include/aminds/am_cpu.h` intatto, `test_cpu_timing_exposure.c`
intatto. **Model note (rule 14):** Opus, scelta CLI di Francesco.

**R0346 FROZEN (2026-08-23) — batch B12: la meta' JMP/JSR/LEA/PEA di
Table 8-10 (28 righe). Table 8-10 NON e' chiusa: MOVEM (28 righe) e'
deferito con causa.**

**La decisione di scope e' il contenuto principale.** Leggere la Sec 8.3
congelata di R0326 PRIMA di decidere lo scope ha cambiato il piano: quel
documento mette in **quarantena due celle di MOVEM proprio in questa
tabella** e stabilisce che «may not be attached by any batch until the
User's Manual page image confirms them, or - if the image is
unobtainable - until the batch registers a numbered convention with the
proposed value». Le esclusioni del proof set aggiungono che «MOVEM (its
batch owns the flagged cells and the mask-popcount formula)». Quindi il
Release di MOVEM deve compiere un ATTO ARCHITETTURALE (regolare due
celle in quarantena, con convenzioni numerate se l'immagine di pagina
non e' ottenibile), oltre a portare la formula popcount e l'asse di
direzione. Accorparlo dietro 28 righe a celle fisse lo avrebbe
sepolto. **Le due celle in quarantena, con i valori gia' proposti da
R0326:** MOVEM.L M→R (An)+ stampato `12+8n(3+n/0)` → proposto
`12+8n(3+2n/0)`; MOVEM.W M→R (d16,PC) stampato `16+4n(4n/0)` → proposto
`16+4n(4+n/0)`.

**Celle complete, nessuna composizione.** Table 8-10 include gia' il
tempo di calcolo dell'indirizzo effettivo in ogni cella: primo batch dal
R0327 senza alcuna composizione con Table 8-1.

**Nuova voce X-P11**, quattro forme con un read in meno del documentato
(prefetch del target che S-1 non modella): JMP (An), JMP (d8,An,Xn),
JMP (d8,PC,Xn), JSR (An). Le altre 24 combaciano; **LEA e PEA
combaciano a ogni modo** - nessuna delle due trasferisce il controllo,
quindi nessuna ha un target da prefetchare. La coerenza del risultato e'
essa stessa evidenza. Rilevamento fatto misurando tutti e 28 gli
handler prima di scrivere qualsiasi costante.

**Asimmetria stampata, notata ma NON messa in quarantena:** JMP
(d8,An,Xn) = 14(3/0) contro JSR (d8,An,Xn) = 22(2/2) - JSR fa
strettamente piu' lavoro e documenta MENO read. Valutata contro i
criteri di Sec 8.3 e lasciata deliberatamente senza flag: la cella e'
aritmeticamente e semanticamente possibile, e F-10 (rivista al Gate 2 di
R0325) ha segnalato DUE celle in questa stessa tabella lasciando stare
questa. Inventare un sospetto che il record primario non porta sarebbe
fabbricare conoscenza nella direzione opposta (Manifest Sec 6.4 taglia
in entrambi i sensi). Rollout come stampata, con l'asimmetria
documentata - stesso trattamento che R0326 diede a MOVE to CCR vs MOVE
to SR.

Gate 4: **22.857 `[PASS]`, 0 `[FAIL]`, 111 banner, 0 warning, rc 0**;
22.857 − 108 = 22.749, esatta baseline di R0345.
`include/aminds/am_cpu.h` intatto, `test_cpu_timing_exposure.c`
intatto. **Model note (rule 14):** Opus, scelta CLI di Francesco.

**R0345 FROZEN (2026-08-23) — batch B11 (Table 8-9, Conditional, 18
righe) attaccato — Table 8-9 chiusa (32/32 contando i 14 Bcc del proof
set R0326).** Tre novita' registrate.

**(1) DBcc ha TRE celle dipendenti dall'esito, che differiscono in `r`
oltre che in `n`** (12(2/0), 10(2/0), 14(3/0)). Estende il pattern
outcome-dependent EXACT di R0341 (Scc) da due costanti a tre; ma
mentre le due celle di Scc differivano solo in `n`, qui sbagliare cella
significa riportare male i CICLI DI BUS, non solo i clock. La mappatura
e' stata letta dal corpo di `resolve_dbcc`, che ha esattamente tre
percorsi di successo, uno per cella. Raggiungibilita': DBT ha
condizione sempre vera (solo la cella cc-true), DBRA/DBF sempre falsa
(solo le due celle false) → 14x3 + 1 + 2 = **45 forme raggiungibili**.

**(2) Tre NUOVE voci di exception list: X-P8, X-P9, X-P10.** Table 8-9
stampa la STESSA cella per displacement Byte e Word di BRA/BSR, ma la
forma byte porta il displacement dentro l'opcode e non legge alcuna
extension word → un read in meno del documentato. Idem per la cella
counter-expired di DBcc (documentati 3 read, reali 2). Tutte e tre sono
il fetch-ahead S-1. **Non sono state accorpate a X-P1**: la sua riga
recita "Bcc.B taken; BRA.B **(if resolver-shared)**", e la condizione e'
FALSA — `handle_bra` non chiama `resolve_conditional_branch` (R0021
duplico' deliberatamente invece di modificare l'handler congelato di
R0020). Accorparle avrebbe cambiato in silenzio cio' che un record
congelato asserisce (Manifest Sec 11.2). L'helper
`expect_recorded_difference` e' stato riusato invariato: la sua dicitura
S-1 e' corretta qui, a differenza di TAS a R0340.

**(3) Correzione dichiarata a un test congelato di R0326, che e' una
RISCRITTURA e non una sostituzione.**
`test_bra_is_not_part_of_the_proof_set` asseriva che BRA legge
UNAVAILABLE, e il suo stesso commento nominava questo batch come
condizione di scadenza ("until the flow-control batch attaches Table
8-9's own BRA rows"). Gate 4 e' stato eseguito PRIMA di toccarlo ed e'
fallito esattamente su quelle due asserzioni. A differenza dei
placeholder swap di R0327/R0338/R0342, qui BRA non era uno stand-in
arbitrario ma il SOGGETTO del test, e il fatto architetturale che
fissava (handle_bra e il resolver Bcc sono percorsi separati) resta
vero. Riscritto come
`test_bra_publishes_its_own_row_not_the_resolver_s`, che asserisce lo
stesso fatto nella sua nuova forma positiva; commento originale
mantenuto con update R0345 in coda.

Gate 4: **22.749 `[PASS]`, 0 `[FAIL]`, 110 banner, 0 warning, rc 0**;
22.749 − 194 = 22.555, esatta baseline di R0344.
`include/aminds/am_cpu.h` intatto. Nessun placeholder swap dovuto
(`CMPM.W` e' di Table 8-11). **Model note (rule 14):** eseguito su
**Opus**, scelta CLI di Francesco.

**R0344 FROZEN (2026-08-23) — batch B10 (Table 8-8, Bit Manipulation,
68 righe) attaccato — Table 8-8 chiusa. Primo batch dopo R0326 a
pubblicare `MAXIMUM`, e il primo in assoluto a MESCOLARE `MAXIMUM` ed
`EXACT` in una sola Release.** Table 8-8 porta un unico asterisco
("* Indicates maximum value") che va letto **per cella, non per tabella
né per size**: copre esattamente le forme Long REGISTER di BCHG/BCLR/
BSET (6 celle → `MAXIMUM`, Classe M). **Le forme Long di BTST NON sono
stellate e restano `EXACT`** (6(1/0) e 10(2/0)): BTST non scrive mai la
destinazione, quindi il suo costo non può dipendere dal valore
precedente del bit. Pubblicare BTST come MAXIMUM sarebbe stata una
regressione di accuratezza permanente e invisibile. Nessuna decisione
architetturale richiesta: ADR-0014 Decision 5 nomina esplicitamente
"the starred Table 8-8 long forms" come Classe M, e
`timing_publish_cell` accetta il kind come parametro dal R0326 — quindi
un batch a kind misto non ha richiesto alcun meccanismo nuovo. Verifica
su tutti e 68 gli handler: l'asimmetria Long=register-only /
Byte=memory-only è reale nel codice; BTST ha 20 righe invece di 16
perché è l'unico con modi PC-relative (non scrive mai). Solo `n` è un
massimo: `r`/`w` sono esatti anche sulle righe stellate, quindi tutte e
68 sono MATCH row nel cross-check strumentato. Doppia entrata su Table
8-1 colonna Byte contro le costanti `k_timing_cmp_b_*_dn` di R0332.
**Nessuna sostituzione di placeholder dovuta** (il placeholder corrente
`CMPM.W (An)+,(An)+` è di Table 8-11): confermato dallo zero-diff di
`test_cpu_timing_exposure.c`, non assunto. Gate 4: **22.555 `[PASS]`, 0
`[FAIL]`, 109 banner, 0 warning, rc 0**; 22.555 − 272 = 22.283, esatta
baseline di R0343. `include/aminds/am_cpu.h` intatto. **Model note
(rule 14):** eseguito su **Opus**, scelta CLI di Francesco — deviazione
registrata dal default Sonnet di rule 11, non auto-escalation.

**R0343 FROZEN (2026-08-23) — batch B9 (Table 8-7, Shift/Rotate, 103
rows) is attached — Table 8-7 closed, and the campaign's FIRST
computed-`n` publication.** Table 8-7 prints ONE row for all eight
mnemonics: Register `6+2n(1/0)` (Byte/Word), `8+2n(1/0)` (Long);
Memory `8(1/1)+`, WORD ONLY (Long prints "-", and no byte/long
memory-shift handler exists either). **The architecture question was
settled from ADR-0014's own text, not escalated:** Decision 1 defines
`EXACT` as "the documented cell OR FORMULA", and Decision 4 says
"count- and mask-dependent forms use the documented formulas (`6+2n`,
`12+4n` with `n` supplied by the handler, which alone knows it)" — the
formula is named verbatim in the Accepted ADR, and R0326 had already
attached one proof-set form of this shape (`LSL.W #n,Dn`, the only
shift row previously gated 1). No new mechanism, Class, ADR or Gate 2.
**The finding that mattered:** every register-count handler has TWO
`cpu->pc +=` publication paths (a first for this campaign), and the
early-return path is NOT uniformly a zero-count path — ROXL/ROXR guard
on `shift == orig_shift % 9/17/33`, so `ROXL.B` by 9 does NO net
rotation yet still costs `6+2*9 = 24` clocks. The published `n` is
therefore ALWAYS the raw `& 0x3F` count, never the reduced one;
asserted per size for both ROXL and ROXR rather than described. All
104 handlers were verified programmatically (count derivation,
masking, memory-access shape), not sampled. Memory cells double-entry
verified and found numerically identical to Table 8-6's CLR Byte/Word
row. Placeholder swap discharged: `ASL.W (An)` → `CMPM.W (An)+,(An)+`
(a WORD form was required — the trapped test needs an access that
really faults at an odd address, which a byte form never does).
Gate 4: **22,283 `[PASS]`, 0 `[FAIL]`, 108 banners, 0 warnings, rc 0**;
22,283 − 632 = 21,651, exactly R0342's baseline.
`include/aminds/am_cpu.h` untouched. **Model note (rule 14):** run on
**Opus**, set by Francesco at the CLI — a recorded deviation from rule
11's Sonnet default, his choice, not a self-escalation.

**R0342 FROZEN (2026-08-23) — batch B8's own fifth and FINAL slice
(TST, Table 8-6's own row, 24 forms) is attached — Table 8-6 closed
entirely.** TST prints the SAME `4(1/0)`/`4(1/0)+` pair at every size
(no "double for Long" the way CLR/NEG/NEGX/NOT/NBCD all show),
confirmed by direct inspection of `handle_tst_b`/`handle_tst_l`
(register forms, zero explicit memory access beyond the opcode fetch)
and `handle_tst_b_ai`/`handle_tst_l_al` (memory forms, exactly one
read, never a write, no extra Long-size cost). All 24 cells computed
by double-entry verification: one leg hand-typed from Table 8-1 (the
same EA-time table reused unchanged since R0328), the other
re-derived by regex-parsing R0338's own already-Gate-4-verified
`k_timing_clr_*` constants and subtracting CLR's own printed base —
both legs matched byte-for-byte. **The mandatory placeholder-swap
obligation (reserved at R0341) was discharged**: `TST.W` → `ASL.W
(An)` across all four call sites (`test_cpu_timing_exposure.c` ×3,
`test_cpu_timing_access_count.c` ×1), following R0338's own "fail
first" discipline — TST's own rows were implemented and Gate 4 was run
BEFORE the swap, genuinely failing 3 of 4 sites (the fourth's own
assertion doesn't depend on which form is un-attached, so only its
comment went stale); the swap was then applied and Gate 4 re-run to
confirm both necessity and sufficiency (`ASL.W (An)` remains gated 0).
Gate 4 (clean out-of-tree rebuild): **21,651 `[PASS]`, 0 `[FAIL]`, 107
banners, 0 warnings, rc 0**; 21,651 − 96 = 21,555, exactly R0341's own
baseline. `include/aminds/am_cpu.h` untouched. TST at 100% coverage of
its own existing dispatch-table surface. **Table 8-6 is now closed** —
its own only remaining gap (Scc's own missing memory-form addressing
modes, R0341) is a disclosed pre-existing CPU-implementation matter,
not unfinished timing-data business.

**R0341 FROZEN (2026-08-23) — batch B8's own fourth slice (Scc, Table
8-6's own row, 16 forms) is attached — Gate 0 run under Francesco's
own explicit "burden of proof reversed" protocol: assume ADR-0014's
Classes (M/P/C) are sufficient; prove it, don't assume it.** Table
8-6's own Scc row: `Register` varies by outcome (`False`=`4(1/0)`,
`True`=`6(1/0)`); `Memory` is identical either way (`8(1/1)+`). Direct
inspection of `resolve_scc` (the single shared function all 16
condition handlers delegate to) confirmed ZERO memory access
regardless of outcome — only the WRITTEN VALUE differs, never the
bus-cycle count; real `r`/`w` (`1/0`) match BOTH documented cells
exactly. **Verdict: Outcome A — none of Classes M/P/C is even needed.**
The correct framing is simpler: an outcome-dependent EXACT publication,
the SAME mechanism already proven for Bcc (taken/not-taken), STOP
(supervisor/user), and DIVU (success/overflow vs divide-by-zero) —
select the correct pre-computed constant at publish time, based on
real evaluated CPU state. No new Class, no new mechanism, no Gate 2
escalation. **A second, larger finding beyond the original question:**
NO memory-form Scc handler exists anywhere in this codebase, for any
of the 16 conditions — `MASK=0xFFF8` fixes every dispatch row to
register-direct only. Table 8-6's own Memory column has no dispatch
row to attach to — a pre-existing CPU-implementation gap (out of scope,
Manifest Sec 6.5), disclosed explicitly, not silently narrowed. TST
placeholder reservation (parallel Gate 0, per protocol): Scc is ruled
out as TST's own eventual successor (it's attached now); reserved
`ASL.W (An)` instead (Table 8-7's own memory-form shift, fixed
non-count-dependent timing, confirmed gated 0). Gate 4 (clean
out-of-tree rebuild): **21,555 `[PASS]`, 0 `[FAIL]`, 106 banners, 0
warnings, rc 0**; 21,555 − 120 = 21,435, exactly R0340's own baseline.
`include/aminds/am_cpu.h` untouched. Scc's own Register-direct form now
at 100% coverage of its own existing dispatch-table surface.

**R0340 FROZEN (2026-08-23) — batch B8's own third slice (TAS, Table
8-6's own row, 8 forms) is attached — the campaign's first genuine
documented-vs-modelled divergence since X-C1/X-C2 (R0326).** TAS's own
printed Memory base (14(2/1)+) is +6 clocks/+1 read above CLR/NEG/
NEGX/NOT/NBCD's own shared base (8(1/1)+). Direct inspection of all 7
memory-form handlers confirmed each performs the SAME plain
read-then-write pair as CLR's own, zero extra access — a uniform,
mode-independent one-read shortfall against naive composition.
Corroborated by AHRM finding F-6 (already in R0325's own Gate-2-
reviewed research record, captured for an unrelated DMA-arbitration
question): "the indivisible read-modify-write cycle [TAS's own]...
will not fit into a DMA memory access slot" — confirming TAS performs
a real, locked bus cycle on MC68000 hardware this model does not
reproduce. Resolved via R0326's own already-approved Class P framework
(`specs/instruction_timing_semantics.md` Sec 8.4, which explicitly
anticipated single-operand mnemonics needing exactly this): documented
`n(r/w)` published faithfully (not adjusted, unlike X-C1's own
resolution for STOP); the real shortfall independently disclosed and
tested via a NEW exception-list entry **X-P7** and disclosed
simplification **S-2** (distinct from S-1's own fetch-ahead). R0326's
own frozen spec file was NOT edited (Manifest Sec 11.2) — the new
registration lives in this batch's own documents and here. All new
checks (exhaustive: all 7 memory forms) **passed on the first Gate 4
run, zero correction needed** — the strongest available confirmation
the reasoning was right before any test ran. Gate 4 (clean out-of-tree
rebuild): **21,435 `[PASS]`, 0 `[FAIL]`, 105 banners, 0 warnings, rc
0**; 21,435 − 25 = 21,410, exactly R0339's own baseline.
`include/aminds/am_cpu.h` untouched. TAS now at 100% coverage of its
own existing dispatch-table surface.

**R0339 FROZEN (2026-08-23) — batch B8's own second slice (NBCD,
Table 8-6's own row, 8 forms) is attached.** Byte-only, sharing
R0338's own CLR/NEG/NEGX/NOT shape exactly: bare handler name
(`handle_nbcd`) is the Register form, memory forms perform a real
read-then-write (confirmed against `handle_nbcd_ai`). No pre-existing
test used NBCD as its own "still un-attached" placeholder (TST holds
that role since R0338), so no disclosed correction was needed this
time. The access-count cross-check covered all 8 forms exhaustively,
given the small scope. Gate 4 (clean out-of-tree rebuild): **21,410
`[PASS]`, 0 `[FAIL]`, 104 banners, 0 warnings, rc 0**; 21,410 − 32 =
21,378, exactly R0338's own baseline. `include/aminds/am_cpu.h`
untouched. NBCD now at 100% coverage of its own existing dispatch-
table surface.

**R0338 FROZEN (2026-08-23) — batch B8's own first slice (CLR/NEG/
NEGX/NOT, Table 8-6's own rows, 96 forms) is attached.** The first
Release to leave Table 8-5 behind (B7's five slices closed it
entirely). All four mnemonics print byte-for-byte identical values
(Register B/W=4(1/0), L=6(1/0); Memory B/W=8(1/1)+, L=12(1/2)+),
confirmed against `handle_clr_b_ai`'s own body: a real destination
read (even when discarded, per the M68000's own documented behaviour)
followed by a real write, the same shape ADD/SUB/AND/OR had at Table
8-4. Register-form handler naming is genuinely new: the bare size
suffix (`handle_clr_b`, no "_dn") IS the register form, since a
single-operand instruction has only one operand to select.
**Disclosed correction required by this Release's own scope:** three
pre-existing tests used `CLR.W` as their own worked "still un-attached
form" example (the exact precedent R0327 predicted would recur);
attaching CLR broke all three (confirmed by an actual first-run Gate 4
FAILURE, not assumed), and all were swapped to `TST.W` (confirmed
still gated 0). The access-count cross-check sampled 32 of the 96
forms (every mode at least once for all four mnemonics). Gate 4 (clean
out-of-tree rebuild, run twice — once revealing the 3 failures, once
confirming the fix): **21,378 `[PASS]`, 0 `[FAIL]`, 103 banners, 0
warnings, rc 0**; 21,378 − 256 = 21,122, exactly R0337's own baseline.
`include/aminds/am_cpu.h` untouched. CLR, NEG, NEGX, and NOT now at
100% coverage of their own existing dispatch-table surface.

**R0337 FROZEN (2026-08-23) — batch B7's own fifth and FINAL slice
(ADDQ/SUBQ, Table 8-5's own rows, 52 forms) is attached — Table 8-5 is
now closed entirely** (every mnemonic's own addressing-mode-appropriate
rows attached, except the six ANDI/EORI/ORI-to-CCR/SR forms deferred to
Table 8-12 at R0334). ADDQ/SUBQ carry the most structurally distinct
shape this campaign has attached: a 3-bit quick immediate at bits
11-9 (no extension word at all, for any form), and a genuine three-way
`Dn`/`An`/`M` destination split where BOTH `op #,Dn` and `op #,An` are
standalone values (not EA-varying). Confirmed the footnote's own
correct reading before any constant was written: "`*` word-size only
for An" marks the ABSENCE of a Byte-sized An form (the asterisk sits
only on the Byte/Word row's own An cell, never the Long row's), not
the absence of a Long-sized one — both `handle_addq_w_an` and
`handle_addq_l_an` exist as real dispatch rows, confirmed by exhaustive
enumeration (26 handlers per mnemonic: the 8-mode grid of 24, plus
`_w_an`/`_l_an`, no `_b_an`). Also confirmed: ADDQ's own Word `op #,An`
value (4) matches its own Dn value, but SUBQ's own Word `op #,An` value
(8) is DOUBLE its own Dn value (4) — verified against both mnemonics'
own otherwise-identical handler bodies (r=1 implicit, w=0 for both),
another "n differs, r/w does not" instance. The access-count
cross-check sampled 24 of the 52 forms (every mode at least once for
both mnemonics) with all four `op #,An` forms measured exhaustively.
Gate 4 (clean out-of-tree rebuild): **21,122 `[PASS]`, 0 `[FAIL]`, 102
banners, 0 warnings, rc 0**; 21,122 − 152 = 20,970, exactly R0336's own
baseline. `include/aminds/am_cpu.h` untouched. ADDQ and SUBQ now at
100% coverage of their own existing dispatch-table surface.

**R0336 FROZEN (2026-08-23) — batch B7's own fourth slice (MOVEQ,
Table 8-5's own row, 1 form) is attached.** The smallest possible
slice: one dispatch row, one printed value (`4(1/0)`), no
addressing-mode surface. Confirmed against `handle_moveq`'s own body
before any constant was written: zero memory access at all beyond the
implicit opcode fetch, no extension word (MOVEQ's own immediate is the
low byte of the opcode word itself), and — genuinely different from
every other Table 8-5 mnemonic this campaign has attached — the
destination register sits at bits 11-9 (Table 8-4's own convention),
not bits 2-0 (the ADDI-family's own convention), confirmed rather than
assumed even for a one-row Release. Three exposure-suite forms
(different registers, positive/negative/zero immediates) all confirm
the same published cell, ruling out accidental register- or
value-dependence. Gate 4 (clean out-of-tree rebuild): **20,970
`[PASS]`, 0 `[FAIL]`, 101 banners, 0 warnings, rc 0**; 20,970 − 8 =
20,962, exactly R0335's own baseline. `include/aminds/am_cpu.h`
untouched. MOVEQ now at 100% coverage of its own single-row surface.

**R0335 FROZEN (2026-08-23) — batch B7's own third slice (CMPI, Table
8-5's own row, 24 forms) is attached.** Genuinely different shape from
R0333/R0334's own ADDI/SUBI/ANDI/EORI/ORI slices: CMPI's own `op #,M`
column, though `+`-marked, is **read-only** (`w=0` throughout) — the
same "compare never stores" shape CMP itself had at Table 8-4
(R0332/B6), confirmed against `handle_cmpi_b_ai`'s own body (a real
read, no corresponding write anywhere in the handler). CMPI's own Long
`#,Dn` value (`14(3/0)`) happens to match ANDI's own from R0334 —
re-confirmed against CMPI's own row in the primary source directly
rather than assumed from the coincidence, and recorded as an observed
fact with no claimed explanation (No Fabricated Knowledge). CMPI's own
24-handler count confirmed to match the expected 8-mode × 3-size grid
exactly. The access-count cross-check sampled 9 of the 24 forms (every
mode at least once, spread across sizes), explicitly confirming `w=0`
throughout. Gate 4 (clean out-of-tree rebuild): **20,962 `[PASS]`, 0
`[FAIL]`, 100 banners, 0 warnings, rc 0**; 20,962 − 66 = 20,896, exactly
R0334's own baseline. `include/aminds/am_cpu.h` untouched. CMPI now at
100% coverage of its own existing dispatch-table surface.

**R0334 FROZEN (2026-08-23) — batch B7's own second slice (ANDI/EORI/
ORI, Table 8-5's own rows, 72 forms) is attached.** Same shape as R0333's
own ADDI/SUBI slice (standalone `op #,Dn` column, composable `op #,M`
column, single register field), with one genuine numeric difference
verified rather than assumed: ANDI's own Long `op #,Dn` value is
`14(3/0)`, where EORI/ORI share `16(3/0)` with ADDI/SUBI — confirmed
against the primary source text directly and against
`handle_andi_l_dn`'s own real bus-access count (identical to its
siblings' `r=3`; only the documented `n` differs, the same "`n`
differs, `r`/`w` does not" pattern from Table 8-4's own `**`-bump
cases). Also confirmed: ANDI, EORI, and ORI each carry two more
handlers (`_b_ccr`, `_w_sr`) than their own 8-mode grid — these
implement "ANDI/EORI/ORI to CCR/SR", genuinely Table 8-12's own rows
(all six share `20(3/0)`), not Table 8-5's, and are deliberately left
`UNAVAILABLE`, owned by a future batch. The access-count cross-check
sampled 23 of the 72 forms (every mode at least once for all three
mnemonics, plus `ANDI.L #,Dn` explicitly). Gate 4 (clean out-of-tree
rebuild): **20,896 `[PASS]`, 0 `[FAIL]`, 99 banners, 0 warnings, rc 0**;
20,896 − 190 = 20,706, exactly R0333's own baseline.
`include/aminds/am_cpu.h` untouched. ANDI, EORI, and ORI now at 100%
coverage of their own Table 8-5 addressing-mode surface.

**R0333 FROZEN (2026-08-23) — the seventh data-rollout batch (B7,
first slice: ADDI/SUBI, Table 8-5's own rows, 48 forms) is attached.**
The first Release in the campaign to leave Table 8-4 behind — B1-B6
closed it completely. Table 8-5 covers nine mnemonics with at least
four genuinely different shapes (ADDI/ANDI/EORI/ORI/SUBI's own plain
immediate family; CMPI's own no-write shape; MOVEQ's own no-extension-
word shape; ADDQ/SUBQ's own quick 3-bit immediate); this Release's own
Gate 0 scoped the smallest clean slice, ADDI+SUBI, byte-for-byte
identical printed values (mirroring ADD/ADDA and SUB/SUBA at Table
8-4). Confirmed before any constant was written: (1) Table 8-5's own
`op #,Dn` column carries no `+` at any size, a standalone value —
verified against `handle_addi_b_dn`'s own single-bus-access body (the
immediate word read, no EA calculation at all); (2) the
immediate-word-before-EA-extension-word ordering, verified against
`handle_addi_b_al`/`handle_addi_l_al`; (3) ADDI/SUBI's own opcode has
only ONE register field (the EA's own, at bits 2-0) — no second field
at bits 11-9 at all, genuinely different from every Table 8-4 mnemonic
this campaign attached, which always had two. The access-count
cross-check sampled 16 of the 48 forms (every addressing mode at least
once for both mnemonics, spread across sizes) — B2/B3's own sampling
depth, since this batch carries no genuinely ambiguous footnote.
Gate 4 (clean out-of-tree rebuild): **20,706 `[PASS]`, 0 `[FAIL]`, 98
banners, 0 warnings, rc 0**; 20,706 − 128 = 20,578, exactly R0332's own
baseline. `include/aminds/am_cpu.h` untouched. ADDI and SUBI now at
100% coverage of their own existing dispatch-table surface.

**R0332 FROZEN (2026-08-23) — the sixth data-rollout batch (B6:
CMP/CMPA, Table 8-4's own row, 57 forms) is attached.** Resolved the
question left open at R0331's own close: unlike ADD/SUB/AND/OR, Table
8-4's own CMP/CMPA row carries NO `**` bump marker at all on its Long
line — verified two ways before any constant was written: (1) the
transcribed source text was re-read directly and confirmed to print
plain `6(1/0)+` with no `**` on either column; (2) `handle_cmp_l_dn_dn`,
`handle_cmpa_l_an`, and `handle_cmpa_l_dn` were read in full and contain
no conditional branch on addressing mode at all — the base is uniform
in the code exactly as it is uniform in the table. CMP also carries a
pre-existing, out-of-scope gap: no `An`-source dispatch row exists at
any size (confirmed by exhaustive handler enumeration against the
expected 11-mode grid) — the same treatment R0330 gave AND's own
pre-existing `pcdi` gap. The access-count cross-check sampled 28 of the
57 forms (every addressing mode at least once for both mnemonics) but
measured the batch's own crux — every register-direct self case
(`CMP Dn,Dn` at B/W/L; `CMPA Dn,An`/`An,An` at W/L, 7 forms) —
exhaustively. Gate 4 (clean out-of-tree rebuild): **20,578 `[PASS]`, 0
`[FAIL]`, 97 banners, 0 warnings, rc 0**; 20,578 − 170 = 20,408, exactly
R0331's own baseline. `include/aminds/am_cpu.h` untouched. CMP and CMPA
now at 100% coverage of their own existing dispatch-table surface — the
fourth mnemonic family, after MOVE/MOVEA, SUB/SUBA, and EOR, to reach
it.

**R0331 FROZEN (2026-08-23) — the fifth data-rollout batch (B5: EOR,
Table 8-4's own row, 24 forms) is attached.** Resolved the genuine
interpretive question this batch was deferred from B4 to answer:
Table 8-4's own EOR row prints its `op<ea>,Dn` column WITHOUT a `+`
sign, marked `***` ("only available effective address mode is data
register direct") — unlike every other mnemonic this campaign has
attached. Because Table 8-1's own `Dn`/`An` row is `0(0/0)`, the
"compose with EA=Dn" and "standalone value" readings are numerically
IDENTICAL, so arithmetic alone cannot distinguish them — the question
was settled by reading `handle_eor_b_dn_dn`/`handle_eor_l_dn_dn`'s own
code directly: both contain `(void)memory;` and perform ZERO real bus
accesses, confirming the `***` cell is a complete standalone value
(`EOR Dn,Dn`'s own cost), not a composition base. Unlike B2-B4's own
representative samples, this batch's access-count cross-check measured
**all 24 forms exhaustively** (not a sample), including `EOR Dn,Dn` at
every size, as the strongest available confirmation of the resolved
reading. Gate 4 (clean out-of-tree rebuild): **20,408 `[PASS]`, 0
`[FAIL]`, 96 banners, 0 warnings, rc 0**; 20,408 − 96 = 20,312, exactly
R0330's own baseline. `include/aminds/am_cpu.h` untouched. EOR's own
addressing-mode surface now at 100% coverage — the third mnemonic
family, after MOVE/MOVEA and SUB/SUBA, to reach it.

**R0330 FROZEN (2026-08-23) — the fourth data-rollout batch (B4:
AND/OR, Table 8-4's own rows + Table 8-1, 106 forms) is attached.**
Re-scoped mid-survey from the originally-planned AND/OR/EOR grouping:
EOR's own shape (24 handlers, all `dn_XX`, a genuine interpretive
question over its `***` footnote) was found different enough to
deserve its own batch, B5, rather than be forced in here. AND's own
pre-existing PC-relative asymmetry (B/W lack it, only L has it) was
confirmed still true, not "fixed". AND and OR combined into one test
file since their Table 8-4 rows are byte-for-byte identical (confirmed
independently, not assumed). Opcode-encoding convention re-verified
against AND's/OR's own code before the generator was written — both
suites passed on their first run. Gate 4 (clean out-of-tree rebuild):
**20,312 `[PASS]`, 0 `[FAIL]`, 95 banners, 0 warnings, rc 0**;
20,312 − 296 = 20,016, exactly R0329's own baseline.
`include/aminds/am_cpu.h` untouched.

**R0329 FROZEN (2026-08-23) — the third data-rollout batch (B3:
SUB/SUBA, Table 8-4's own row + Table 8-1, 78 forms) is attached; the
first batch since B1 with no authoring correction needed.** Table 8-4's
SUB row was confirmed byte-for-byte identical to ADD/ADDA's own printed
row by direct comparison (not assumed by mnemonic analogy); R0328's own
opcode-encoding finding (register operand fixed at bits 11-9 regardless
of direction) was verified against SUB's own handler code before the
test generator was written, and held unchanged — both new/extended
suites passed on their first run. Gate 4 (clean out-of-tree rebuild):
**20,016 `[PASS]`, 0 `[FAIL]`, 94 banners, 0 warnings, rc 0**;
20,016 − 208 = 19,808, exactly R0328's own baseline.
`include/aminds/am_cpu.h` untouched. SUB/SUBA's own addressing-mode
surface now at 100% timing-data coverage — the second mnemonic family,
after MOVE/MOVEA, to reach it.

**R0328 FROZEN (2026-08-23) — the second data-rollout batch (B2:
ADD/ADDA, Table 8-4's own row + Table 8-1, 77 forms) is attached.** Gate
0 surveyed all nine Table 8-4 mnemonics (343 rows total) and scoped this
Release down to ADD/ADDA alone (78 rows, one shared table row) — too
large to do all nine at once under Roadmap Sec 10. Table 8-4's own `**`
register-direct/immediate bump rule (ambiguous on a casual read) was
resolved three independent ways, the strongest being direct inspection
of `handle_add_l_dn_dn` (1 real read) and `handle_add_l_imm_dn` (3 real
reads) against the composed prediction — both matched exactly. A genuine
test-authoring bug was found and fixed at Gate 3: the first-draft test
suite reused MOVE's own field-swapping opcode convention, which does not
hold for ADD (register operand always at bits 11-9); 12 first-run
failures, none reaching a published check, fixed by correcting the
generator. Gate 4 (clean out-of-tree rebuild): **19,808 `[PASS]`, 0
`[FAIL]`, 93 banners, 0 warnings, rc 0**; 19,808 − 206 = 19,602, exactly
R0327's own baseline. `include/aminds/am_cpu.h` untouched.

**R0327 FROZEN (2026-08-23) — the first data-rollout batch (B1:
MOVE/MOVEA, Tables 8-2/8-3, 76 forms) is attached.** No new mechanism,
no new CPU state, no ADR — an ordinary, sequential, Sonnet-throughout
Release exercising ADR-0014's already-Accepted contract. All 76 forms
`EXACT`; a 21-form representative access-count cross-check found no
divergence between actual and documented bus cycles for any MOVE/MOVEA
form. Gate 4 (clean out-of-tree rebuild): **19,602 `[PASS]`, 0 `[FAIL]`,
92 banners, 0 warnings, rc 0**; 19,602 − 194 = 19,408, exactly R0326's
own baseline, so nothing pre-existing moved. `include/aminds/am_cpu.h`
is untouched — the cleanest possible confirmation that this really was
data-only. One disclosed correction to a frozen R0326 test (its
"un-attached form" example collided with a row this batch attached;
swapped for a still-un-attached one, `CLR.W (An)`).

**R0326 FROZEN (2026-08-23) — the CPU now exposes its documented
instruction timing.** Gates 0–2 on Fable under the design-phase override
(ADR-0014 Accepted; Gate 2 PASS WITH CONDITIONS, all six conditions and
eight recommendations applied), Gate 3 on Opus via
`gate-new-mechanism-implementation`, Gate 4 re-verified independently by
the orchestrating session in a clean out-of-tree build: **19,408 `[PASS]`,
0 `[FAIL]`, 91 banners, 0 warnings, rc 0**; 19,408 − 112 = 19,296, so no
pre-existing suite moved. Ten proof-set forms publish real data; every
other form is honestly `UNAVAILABLE`. Nothing is wired — ADR-0006's
posture is intact and `am_machine_step` is still one CCK.

**R0325 FROZEN (2026-08-22) — the milestone's first Release is complete
and the virtual Amiga has a clock.** Design phase (Research →
architecture → ADR-0013 → three independent Fable Gate 2 reviews →
Francesco's approval of the merged ten-item condition set) and
implementation (Gate 3 on Opus, Gate 4 re-verified independently, Gate 5
freeze) all done. Francesco's Gate 2 decisions, all applied: pass A's
three-clause `am_machine_step` form; PAL confirmed as the provisional
reference standard; milestone documents stay in R0325's `docs/`; Gate 3
on Opus via `gate-new-mechanism-implementation`.

**The machine now measures time in colour clocks:** 70,824
`am_machine_step` calls advance a PAL machine through exactly one
historical frame, with the beam counters back at the origin and the CPU,
Memory and Chipset subsystems byte-for-byte unchanged throughout.

Model confirmation for this phase: `/model fable` acknowledged by the
harness ("Set model to Fable 5 for this session only");
`~/.claude/settings.json` carries `"effortLevel": "max"`. Disclosed
honestly: the orchestrating session cannot introspect its own weights;
the harness's acknowledgement is the evidence relied on.

---

## Active Release

**R0351 — CPU Instruction Timing, Data Batch B17 (Table 8-4's Starred
Residue)** (`releases/R0351_CPU_Instruction_Timing_Mul_Div/`).
**Status: FROZEN (2026-08-23). ULTIMO BATCH DI DATI DELLA CAMPAGNA.**
Opus (scelta CLI di Francesco), sessione principale.

Cosa ha costruito R0351: 2 helper di conteggio che implementano
verbatim le due definizioni documentate; 21 costanti MAXIMUM
(DIVU memoria x10, DIVS x11 — la cella registro di DIVU e' quella di
R0326, riusata); 22 costanti-formula per MULU/MULS; i quattro
`*_w_finish` ricevono la cella della propria forma (44 call site); 43
flip di gate. Nuova suite `test_cpu_timing_mul_div.c` (96 check) e le
quattro riscritture del placeholder.

**R0350 — CPU Instruction Timing, Data Batch B16 (Table 8-13, MOVEP)**
(`releases/R0350_CPU_Instruction_Timing_Movep/`). **Status: FROZEN
(2026-08-23).**

**R0349 — CPU Instruction Timing, Data Batch B15 (Table 8-12,
Miscellaneous)**
(`releases/R0349_CPU_Instruction_Timing_Miscellaneous/`). **Status:
FROZEN (2026-08-23).** Nessun Gate 2. Opus (scelta CLI di Francesco),
sessione principale. **Table 8-12 chiusa; quarantena Sec 8.3
completamente discaricata.**

Cosa ha costruito R0349: 64 costanti (63 EXACT + 1 CONVENTION X-C5); 64
publish site; `chk_check_bounds` esteso di un parametro e pubblicante
solo sul ramo in-bounds; `handle_trapv` pubblicante sul ramo V-clear;
65 flip di gate (incluso ILLEGAL, senza costante). Nuova suite
`test_cpu_timing_miscellaneous.c` (128 check) piu' tre funzioni nel
file condiviso e un helper nuovo (101 check). Registrate X-C5, X-P13
(21 forme), X-P14/S-4 (7 forme).

**R0348 — CPU Instruction Timing, Data Batch B14 (Table 8-11,
Multiprecision)**
(`releases/R0348_CPU_Instruction_Timing_Multiprecision/`). **Status:
FROZEN (2026-08-23).** Nessun Gate 2. Opus (scelta CLI di Francesco),
sessione principale. **Table 8-11 chiusa.**

Cosa ha costruito R0348: 19 costanti; 19 publish site dopo l'unico
`cpu->pc +=` di ciascun handler; 19 flip di gate. Nuova suite
`test_cpu_timing_multiprecision.c` (38 check) piu' `test_match_rows_b14`
(38 check) — nessuna funzione di exception list, perche' non serve.
Swap del placeholder su 4 call site.

**R0347 — CPU Instruction Timing, Data Batch B13 (Table 8-10: MOVEM)**
(`releases/R0347_CPU_Instruction_Timing_Movem/`). **Status: FROZEN
(2026-08-23).** Nessun Gate 2 — ADR-0014 Decision 4 nomina `12+4n`.
Opus (scelta CLI di Francesco), sessione principale. **Table 8-10
chiusa.**

Cosa ha costruito R0347: 1 struct file-local a sei coefficienti; 2
helper (popcount della mask + publish); 28 costanti-formula, **26
EXACT e 2 CONVENTION** (X-C3, X-C4); 28 publish site dopo l'unico
`cpu->pc +=` di ciascun handler; 28 flip di gate. Nuova suite
`test_cpu_timing_movem.c` (168 check: 28 forme x 3 conteggi di
registri) piu' `test_match_rows_b13`, `test_movem_extra_read_exception_list`
e il nuovo helper `expect_movem_extra_read_difference` (80 check).
Tutto pulito al primo run. Registrate S-3 e X-P12.

**R0346 — CPU Instruction Timing, Data Batch B12 (Table 8-10:
JMP/JSR/LEA/PEA)**
(`releases/R0346_CPU_Instruction_Timing_Jmp_Jsr_Lea_Pea/`). **Status:
FROZEN (2026-08-23).** Nessun Gate 2. Opus (scelta CLI di Francesco),
sessione principale. **Table 8-10 NON chiusa — MOVEM deferito.**

Cosa ha costruito R0346: 28 costanti (celle complete, nessuna
composizione con Table 8-1); 28 publish site, tutti sul solo percorso
di successo (JSR e PEA possono terminare in Address Error e il costo
di un'esecuzione trapped appartiene all'entry, pubblicata
centralmente); 28 flip di gate. Nuova suite
`test_cpu_timing_jmp_jsr_lea_pea.c` (56 check) piu'
`test_match_rows_b12` (24 forme) e
`test_table_8_10_prefetch_exception_list` (4 forme, X-P11). Tutto
pulito al primo run.

**R0345 — CPU Instruction Timing, Data Batch B11 (Table 8-9,
Conditional)** (`releases/R0345_CPU_Instruction_Timing_Conditional/`).
**Status: FROZEN (2026-08-23).** Nessun Gate 2 — meccanismo esistente
(selezione outcome-dependent di R0341 + framework Class P). Opus
(scelta CLI di Francesco), sessione principale. **Table 8-9 chiusa.**

Cosa ha costruito R0345: 5 costanti; 5 publish site (uno in
`handle_bra`, uno in `handle_bsr` **solo sul percorso di successo, NON
su quello trapped da Address Error**, tre in `resolve_dbcc`); 18 flip
di gate. Nuova suite `test_cpu_timing_conditional.c` (98 check, 49
forme raggiungibili), piu' `test_match_rows_b11` (32 forme) e
`test_conditional_exception_list` (17 forme) nel file condiviso.
Tre nuove voci: X-P8 (BRA.B), X-P9 (BSR.B), X-P10 (DBcc counter
expired). Correzione dichiarata al test congelato di R0326 su BRA.

**R0344 — CPU Instruction Timing, Data Batch B10 (Table 8-8, Bit
Manipulation)**
(`releases/R0344_CPU_Instruction_Timing_Bit_Manipulation/`). **Status:
FROZEN (2026-08-23).** Nessun Gate 2 — ADR-0014 Decision 5 assegna già
le celle stellate di 8-8 alla Classe M. Opus (scelta CLI di Francesco),
sessione principale. **Table 8-8 chiusa.**

Cosa ha costruito R0344: 68 costanti; 68 chiamate
`timing_publish_cell`, di cui **62 `EXACT` e 6 `MAXIMUM`**; 68 flip di
gate. Nessun helper nuovo, nessun tipo nuovo, nessuno stato CPU nuovo.
`include/aminds/am_cpu.h` intatto, e anche
`test_cpu_timing_exposure.c` a zero diff. Nuova suite
`test_cpu_timing_bit_manipulation.c` (136 check) che asserisce il
`kind` per nome oltre ai numeri, più `test_match_rows_b10` (136 check).
Entrambe pulite al primo run.

**R0343 — CPU Instruction Timing, Data Batch B9 (Table 8-7,
Shift/Rotate)**
(`releases/R0343_CPU_Instruction_Timing_Shift_Rotate/`). **Status:
FROZEN (2026-08-23).** No Gate 2 — ADR-0014 Decisions 1 and 4 name this
exact case, so the provision was already approved. Opus throughout
(Francesco's CLI choice), main session. **Table 8-7 is now closed.**

What R0343 built: 1 new macro (`AM_CPU_TIMING_SHIFT_REGISTER_BASE_LONG
8u`, extending R0326's own family); 7 shared `k_timing_shift_mem_*`
cells (one printed row → one set of constants); 1 file-local static
helper `timing_publish_shift_register`; 127 publish sites across 103
handlers (the 24 register-count handlers take two each); 103 row-gate
flips. `include/aminds/am_cpu.h` untouched. New suite
`test_cpu_timing_shift_rotate.c` (364 checks) and `test_match_rows_b9`
in the shared access-count file (268 checks) — both first-run clean.
`handle_lsl_w_dn` (R0326's proof-set form) deliberately NOT refactored
through the new helper (Manifest Sec 6.5).

**R0342 — CPU Instruction Timing, Data Batch B8 Fifth and FINAL Slice
(TST)** (`releases/R0342_CPU_Instruction_Timing_Tst/`). **Status:
FROZEN (2026-08-23).** No Gate 2 (composition confirmed by direct
handler inspection and double-entry verification — zero divergence).
Sonnet throughout, main session. **Table 8-6 is now closed.** The next
work opens **Table 8-7 (Shift/Rotate)** — see "Next Atomic Action"
below; its own Register column introduces a genuinely new
count-dependent-formula axis this campaign has not yet attached.

What R0342 built: 24 `static const am_cpu_timing_cell_t` constants (3
register-form, all `4(1/0)`; 21 memory-form, composed with Table 8-1);
24 `timing_publish_cell(...)` calls (one per handler); 24 row-gate
flips. `include/aminds/am_cpu.h` untouched. New suite
`test_cpu_timing_tst.c` (48 checks, all 24 forms); the shared
`test_cpu_timing_access_count.c` extended with `test_match_rows_b8e`
covering all 24 forms exhaustively (48 checks). Both suites passed on
their first run, zero divergence anywhere. Discharged R0341's own
reserved placeholder-swap obligation: `TST.W` → `ASL.W (An)` across
all four call sites, confirmed necessary by an actual pre-swap Gate 4
failure (3 of 4 sites hard-fail) and sufficient by a post-swap Gate 4
pass with `ASL.W (An)` still gated 0.

**R0341 — CPU Instruction Timing, Data Batch B8 Fourth Slice (Scc)**
(`releases/R0341_CPU_Instruction_Timing_Scc/`). **Status: FROZEN
(2026-08-23).** No Gate 2 (Gate 0's own reversed-burden-of-proof
protocol found the assumption held — Outcome A). Sonnet throughout,
main session.

What R0341 built: 2 `static const am_cpu_timing_cell_t` constants
(`k_timing_scc_dn_false` = `4(1/0)`, `k_timing_scc_dn_true` =
`6(1/0)`); 1 `timing_publish_cell(...)` call inside the single shared
`resolve_scc` function, selecting dynamically between the two
constants per real evaluated outcome — covering all 16 conditions
through one call site; 16 row-gate flips. `include/aminds/am_cpu.h`
untouched. New suite `test_cpu_timing_scc.c` (60 checks, all 30
reachable forms — 16 conditions × 2 outcomes, less ST/SF's own
unreachable third case); the shared `test_cpu_timing_access_count.c`
extended with `test_match_rows_b8d` covering all 30 forms exhaustively
(60 checks). Both suites passed on their first run, zero divergence
anywhere (unlike R0340's own TAS finding — Scc's own real access
matches the documented cell exactly at every form). Confirmed, beyond
the original outcome-dependence question, that NO memory-form Scc
handler exists anywhere in this codebase — a genuine, disclosed
CPU-implementation gap, not this batch's own scope to fill. TST
placeholder reservation made in parallel (discharged by R0342 above):
`ASL.W (An)` (Table 8-7's own memory-form shift, fixed timing,
confirmed gated 0).

What R0340 built: 8 `static const am_cpu_timing_cell_t` constants — 1
standalone `Register` value and 7 `Table 8-6 Memory base + Table 8-1
EA` compositions, published exactly as documented; 8
`timing_publish_cell(...)` calls; 8 row-gate flips.
`include/aminds/am_cpu.h` untouched. New suite `test_cpu_timing_tas.c`
(16 checks, all 8 forms, publishing the documented values); the shared
`test_cpu_timing_access_count.c` extended with `test_match_rows_b8c`
(Register form, 2 checks) and a NEW exception-list mechanism —
`expect_tas_lock_difference` plus
`test_tas_indivisible_lock_exception_list` (all 7 memory forms
exhaustively, 7 checks) — registering **S-2** (a new disclosed
simplification: TAS's own MC68000-documented indivisible/locked bus
cycle is not modelled) and **X-P7** (a new exception-list entry,
extending R0326's own Class P framework). Corroborated by AHRM finding
F-6, already in R0325's own Gate-2-reviewed research record. All new
checks passed on the FIRST Gate 4 run, zero correction — confirming
the hypothesis was right before any test executed. R0326's own frozen
spec file was not edited (Manifest Sec 11.2); the new registration
lives in this batch's own documents and here.

What R0339 built: 8 `static const am_cpu_timing_cell_t` constants — 1
standalone `Register` value and 7 `Table 8-6 Memory base + Table 8-1
EA` compositions; 8 `timing_publish_cell(...)` calls; 8 row-gate
flips. `include/aminds/am_cpu.h` untouched. New suite
`test_cpu_timing_nbcd.c` (16 checks, all 8 forms); the shared
`test_cpu_timing_access_count.c` extended with `test_match_rows_b8b`
covering all 8 forms exhaustively (16 checks). Both suites passed on
their first run. No disclosed correction needed this time — NBCD was
never used as a pre-existing test's own placeholder opcode.

What R0338 built: 96 `static const am_cpu_timing_cell_t` constants —
12 standalone `Register` values (CLR/NEG/NEGX/NOT at B/W/L) and 84
`Table 8-6 Memory base + Table 8-1 EA` compositions; 96
`timing_publish_cell(...)` calls; 96 row-gate flips. `include/aminds/am_cpu.h`
untouched. New suite `test_cpu_timing_clr_neg_negx_not.c` (192 checks,
all 96 forms); the shared `test_cpu_timing_access_count.c` extended
with `test_match_rows_b8` covering 32 of the 96 forms (64 checks) —
every addressing mode at least once for all four mnemonics. Both
suites passed on their first run. **Disclosed correction:** three
pre-existing tests (`test_cpu_timing_exposure.c` ×2,
`test_cpu_timing_access_count.c` ×1) used `CLR.W` as their own worked
"still un-attached form" example — the exact recurrence R0327's own
precedent predicted. Attaching CLR broke all three, confirmed by an
actual Gate 4 failure on the first run (not assumed), then fixed by
swapping to `TST.W` (confirmed still gated 0) and re-verified. TST is
now the placeholder in those three tests, creating an obligation for
whichever future slice attaches TST to repeat this exercise a third
time.

What R0337 built: 52 `static const am_cpu_timing_cell_t` constants —
6 standalone `op #,Dn` values (ADDQ/SUBQ at B/W/L), 4 standalone
`op #,An` values (ADDQ/SUBQ at W/L, confirming the genuine ADDQ-vs-SUBQ
Word asymmetry — 4 vs 8), and 42 `Table 8-5 op #,M base + Table 8-1
EA` compositions; 52 `timing_publish_cell(...)` calls; 52 row-gate
flips. `include/aminds/am_cpu.h` untouched. New suite
`test_cpu_timing_addq_subq.c` (104 checks, all 52 forms); the shared
`test_cpu_timing_access_count.c` extended with `test_match_rows_b7e`
covering 24 of the 52 forms (48 checks) — every addressing mode at
least once for both mnemonics, all four `op #,An` forms exhaustively.
Both suites passed on their first run. Confirmed the footnote's own
correct reading ("word-size only for An" marks the absent Byte form,
not an absent Long form) against both the asterisk's own printed
position and exhaustive handler enumeration before writing any
constant.

What R0336 built: 1 `static const am_cpu_timing_cell_t` constant
(`k_timing_moveq`, the standalone printed value `4(1/0)`); 1
`timing_publish_cell(...)` call; 1 row-gate flip. `include/aminds/am_cpu.h`
untouched. New suite `test_cpu_timing_moveq.c` (6 checks, 3 forms —
different registers and immediate values, confirming the published
cell is register/value-independent); the shared
`test_cpu_timing_access_count.c` extended with `test_match_rows_b7d`
(1 form, 2 checks). Both suites passed on their first run. Confirmed
directly (not assumed) that MOVEQ's own register field sits at bits
11-9 — Table 8-4's own convention, genuinely different from every
other Table 8-5 mnemonic this campaign has attached.

What R0335 built: 24 `static const am_cpu_timing_cell_t` constants — 3
standalone `op #,Dn` values (CMPI at B/W/L) and 21 `Table 8-5 op #,M
base + Table 8-1 EA` compositions, all with `w=0` (CMPI's own
read-only shape, confirmed against `handle_cmpi_b_ai`'s own body — a
real read, no corresponding write); 24 `timing_publish_cell(...)`
calls; 24 row-gate flips. `include/aminds/am_cpu.h` untouched. New
suite `test_cpu_timing_cmpi.c` (48 checks, all 24 forms); the shared
`test_cpu_timing_access_count.c` extended with `test_match_rows_b7c`
covering 9 of the 24 forms (18 checks) — every addressing mode at
least once, spread across sizes, explicitly confirming `w=0`
throughout. Both suites passed on their first run. CMPI's own Long
`#,Dn` value (`14(3/0)`) happens to match ANDI's own from R0334 —
re-confirmed independently against CMPI's own row rather than assumed,
recorded as an observed coincidence with no claimed explanation.

What R0334 built: 72 `static const am_cpu_timing_cell_t` constants — 9
standalone `op #,Dn` values (ANDI/EORI/ORI at B/W/L, ANDI's own Long
value `14(3/0)` genuinely differing from EORI/ORI's shared `16(3/0)`,
verified against both the primary source text and `handle_andi_l_dn`'s
own real bus-access count) and 63 `Table 8-5 op #,M base + Table 8-1
EA` compositions; 72 `timing_publish_cell(...)` calls; 72 row-gate
flips (the six `_b_ccr`/`_w_sr` handlers for ANDI/EORI/ORI deliberately
left ungated — confirmed to belong to Table 8-12, not Table 8-5).
`include/aminds/am_cpu.h` untouched. New suite
`test_cpu_timing_andi_eori_ori.c` (144 checks, all 72 forms); the
shared `test_cpu_timing_access_count.c` extended with
`test_match_rows_b7b` covering 23 of the 72 forms (46 checks) — every
addressing mode at least once for all three mnemonics, spread across
sizes, explicitly including `ANDI.L #,Dn`. Both suites passed on their
first run.

What R0333 built: 48 `static const am_cpu_timing_cell_t` constants — 6
standalone `op #,Dn` values (ADDI/SUBI at B/W/L) and 42 `Table 8-5 op
#,M base + Table 8-1 EA` compositions; 48 `timing_publish_cell(...)`
calls; 48 row-gate flips. `include/aminds/am_cpu.h` untouched. New
suite `test_cpu_timing_addi_subi.c` (96 checks, all 48 forms); the
shared `test_cpu_timing_access_count.c` extended with
`test_match_rows_b7` covering 16 of the 48 forms (32 checks) — every
addressing mode at least once for both mnemonics, spread across sizes
(B2/B3's own sampling depth, since this batch carries no genuinely
ambiguous footnote). Both suites passed on their first run. First
Release outside Table 8-4 — confirmed ADDI/SUBI's own genuinely
different opcode convention (one register field, not two) and the
immediate-word-before-EA-extension-word ordering before writing any
generator.

What R0332 built: 57 `static const am_cpu_timing_cell_t` constants —
33 CMP `op<ea>,Dn base + Table 8-1 EA` compositions (B/W/L) and 24
CMPA `op<ea>,An base + Table 8-1 EA` compositions (W/L), with the base
held uniform across every addressing mode at each size (no `**` bump,
confirmed against both the printed table text and real handler code
before any constant was written); 57 `timing_publish_cell(...)` calls;
57 row-gate flips. `include/aminds/am_cpu.h` untouched. New suite
`test_cpu_timing_cmp.c` (114 checks, all 57 forms); the shared
`test_cpu_timing_access_count.c` extended with `test_match_rows_b6`
covering 28 of the 57 forms (56 checks) — every addressing mode at
least once for both CMP and CMPA, plus every register-direct self case
**exhaustively** at every applicable size (the batch's own crux claim).
Both suites passed on their first run. CMP's own pre-existing "no
An-source dispatch row at any size" gap confirmed still true (exhaustive
handler enumeration against the 11-mode grid), unaffected by this
Release.

What R0331 built: 24 `static const am_cpu_timing_cell_t` constants — 3
standalone `***`-marked values for `EOR Dn,Dn` (B/W/L) and 21 `Table
8-4 op Dn,<M> base + Table 8-1 EA` compositions; 24
`timing_publish_cell(...)` calls; 24 row-gate flips.
`include/aminds/am_cpu.h` untouched. New suite `test_cpu_timing_eor.c`
(48 checks, all 24 forms); the shared `test_cpu_timing_access_count.c`
extended with `test_match_rows_b5` covering **all 24 forms
exhaustively** (48 checks — not a sample, unlike B2-B4's own
extensions, because this batch's own `***`-cell interpretation was a
genuine question needing the strongest available confirmation). Both
suites passed on their first run.

What R0330 built: 106 `static const am_cpu_timing_cell_t` constants
composing Table 8-4's AND and OR rows (confirmed byte-for-byte
identical to each other by two independent transcription passes) with
Table 8-1's EA cells; 106 `timing_publish_cell(...)` calls; 106
row-gate flips. `include/aminds/am_cpu.h` untouched. New suite
`test_cpu_timing_and_or.c` (212 checks, all 106 forms — AND and OR
combined into one file, since they share exactly one composition
shape); the shared `test_cpu_timing_access_count.c` extended with
`test_match_rows_b4` (42 forms, 84 checks). Both passed on their first
run. AND's own pre-existing PC-relative asymmetry (no B/W `pcdi` form,
only L has one) confirmed still true, unaffected by this Release.
**Re-scoped mid-survey:** EOR was found to have a genuinely different
shape (all `dn_XX`, no `imm`/`pcdi`/`pcix`/`an` forms, a real
interpretive question over Table 8-4's own `***` footnote) and was
deferred to its own batch, B5.

What R0329 built: 78 `static const am_cpu_timing_cell_t` constants
composing Table 8-4's SUB row (confirmed byte-for-byte identical to
ADD/ADDA's own printed row by direct comparison, not assumed) with
Table 8-1's EA cells; 78 `timing_publish_cell(...)` calls; 78 row-gate
flips. `include/aminds/am_cpu.h` untouched. New suite
`test_cpu_timing_sub.c` (156 checks, all 78 forms); the shared
`test_cpu_timing_access_count.c` extended with `test_match_rows_b3`
(26 forms, 52 checks). **First batch since B1 with no authoring
correction:** R0328's own opcode-encoding finding was verified against
SUB's own handler code before the generator was written, and held
unchanged — both suites passed on their first run. SUB/SUBA's own
addressing-mode surface now at 100% timing-data coverage.

What R0328 built: 77 `static const am_cpu_timing_cell_t` constants, each
a composition of Table 8-4's single ADD/ADDA row and Table 8-1's
effective-address cells (not a flat matrix like B1 — a base cell plus
an EA cell, per Section 8's own "+" rule), 77 `timing_publish_cell(...)`
calls, 77 row-gate flips. `include/aminds/am_cpu.h` untouched. New suite
`test_cpu_timing_add.c` (154 checks, all 77 forms); R0326/R0327's own
`test_cpu_timing_access_count.c` extended with a 26-form representative
sample (52 checks) including both triggers of the Long-size `**`
register-direct/immediate bump rule at every size — no divergence found
for any ADD/ADDA form. **Genuine Gate 3 finding:** ADD's opcode encoding
keeps its register operand fixed at bits 11-9 regardless of direction
(unlike MOVE's own field-swapping convention); a first-draft test suite
that assumed MOVE's convention failed 12/154 checks on its first run,
fixed by correcting the opcode-construction logic, never by adjusting
an expected value.

What R0327 built: 76 `static const am_cpu_timing_cell_t` constants (one
per Table 8-2/8-3 cell, each citing its row/column), 76
`timing_publish_cell(...)` calls at the point-of-last-knowledge
position R0326 established, 76 row-gate flips. Every cell double-entry
verified — a hand-typed table and a separate regex parse of the same
markdown source, diffed against each other before either touched
implementation or test code, zero disagreements. `include/aminds/am_cpu.h`
untouched (no field, no type — the mechanism was already complete).
New suite `test_cpu_timing_move.c` (152 checks, all 76 forms); R0326's
own `test_cpu_timing_access_count.c` extended with a 21-form
representative sample (42 checks) proving actual bus cycles equal
published values for every addressing-mode family — no divergence
found for any MOVE/MOVEA form, a finding recorded explicitly (MOVE has
no prefetch-sensitive branching and no STOP-like defect). One disclosed
correction to R0326's own frozen `test_cpu_timing_exposure.c` (its
"un-attached form" example, `MOVE.L (An),Dn`, is now attached; swapped
for `CLR.W (An)`, still un-attached).

What R0326 built (context, for reference): `am_cpu_t` gains `last_instruction_timing`
(`{kind, n, r, w}`, four `uint16_t`, `sizeof == 8`, filling the existing
2-byte hole after `sr`); `am_cpu_opcode_entry_t` gains a fourth member
`uint8_t publishes_timing` (appended after `handler` — a deliberate
choice, +9.1 KB of `static const`, recorded with its reason per Gate 2
Rec3); a static `timing_publish` writes at the point of last knowledge on
`AM_OK` paths only, so the frozen "cpu untouched on failure" contract
extends to the new field verbatim; the dispatcher backstops gate-0 rows
with `UNAVAILABLE` *behind* `status == AM_OK`, never before dispatch.
**22 rows carry the gate** (NOP, MOVE.L Dn,(An), MOVE.W (An),Dn,
ADD.W (An),Dn, LSL.W #q,Dn, DIVU Dn, STOP, TRAP, and the fourteen Bcc
rows); `handle_bra` does **not** — re-verified in source, it does not
share `resolve_conditional_branch`. Two new suites, 112 checks in 30
functions, both passing on the first run, no authoring bug. The
`--wrap`-instrumented cross-check self-validates (`read32` must count as
**two** word cycles) before judging any form, making ADR-0013 Decision
3(a) executable rather than asserted.

**R0325 — Machine Timing: The CCK Master Clock**
(`releases/R0325_Machine_Timing_Master_Clock/`). **Status: FROZEN
(2026-08-22).**

Gate 3–5 outcome, for the record: acceptance tests first (127 checks in
19 functions, all passing on the first run — no C authoring bug; the one
authoring bug was a CMake `-E echo` parenthesis that aborted `verify`
under `/bin/sh`, fixed with the file's own comma punctuation and
disclosed). Full regression re-run independently by the orchestrating
session at Gate 4 in a clean build directory: **19,296 `[PASS]`, 0
`[FAIL]`, 0 warnings, 89 banners, rc 0**; zero-diff list empty; no Hz
constant used in `src/machine/` arithmetic; ADR-0013 Decision 2 present
verbatim in `am_machine.h`. Suite-count convention settled once, in
`host/validation_report_template.md`: **88 test executables + 2 scripts**
(the banner count is 89 because `verify_repository.sh` prints one and
`check_no_dynamic_allocation.sh` does not).

Implemented: `am_timing_t` = `{ initialized, standard, cck (uint64),
hpos, vpos, frame }` with `am_timing_init(timing, standard)`,
`am_timing_reset`, `am_timing_tick`, `am_timing_line_length`,
`am_timing_lines_per_frame`; PAL and NTSC constant sets; H-1 isolated in
one internal `current_line_length` helper (its public face is
`am_timing_line_length`); `AM_MACHINE_VIDEO_STANDARD = PAL` in
`am_machine.h`; `step_count` retired; `am_machine_step` =
`am_timing_tick` (ADR-0013 clause (i)).

- Gate 0 (Fable): genuinely new architecture + new timing state →
  singleton, escalated (Gate Model Policy rules 3, 13). Scope fixed only
  after Research and the milestone design existed.
- Gate 1 (Fable): Release Document, `specs/master_clock_semantics.md`,
  `specs/accuracy_classification.md`, `specs/validation_strategy.md`,
  ADR-0013 (Proposed).
- Gate 2 (Fable, `gate-architecture-review` with explicit `model: fable`):
  **COMPLETE — three independent Fable reviews, all converging on PASS WITH
  CONDITIONS / APPROVE WITH REQUIRED CHANGES, all recommending Gate 3 on
  Opus, PAL as the provisional default, and keeping the milestone documents
  in R0325's `docs/`.** No Fable-unavailability fallback occurred in any of
  them. Recorded verbatim in `releases/R0325_Machine_Timing_Master_Clock/docs/`:
  - `gate2_architecture_review_pass2.md` — pass "A": nine REQUIRED items
    (W1–W5, W8–W10, C7).
  - `gate2_architecture_review.md` — pass "B" (run in parallel by another
    session): two conditions, a strict subset of A's.
  - `adr0013_independent_review.md` — the independent, structured review
    Francesco specified (blind to A and B until its verdict was frozen):
    findings F-01…F-11, seven required changes, plus a reconciliation
    appendix against A and B.
  **Merged REQUIRED condition set (union, de-duplicated) — to apply before
  ADR-0013 moves to Accepted; none touches `specs/master_clock_semantics.md`,
  R0325's tests or its zero-diff list:**
  1. Bus-cycle unit is the 16-bit word transfer: a 32-bit access is two
     separately granted bus cycles; R0326 counts word cycles, not accessor
     calls (IR F-01; A W8, W5d).
  2. Grant is a per-CCK decision made after that CCK's participants have
     run — Timing first, participants in AHRM priority order (F-6), the
     68000 last — never predicted from stale chipset state (IR F-02; A
     W1/W2/W9).
  3. `am_machine_step`'s idle clause is a function of machine state
     (stopped / halted / not yet driven), never caller choice; strike
     "between two instructions with nothing to do" from the design; a
     taken exception entry has its documented duration. Francesco chooses
     the form: pass A's three-clause definition (exception-processing
     sequence is its own step; interrupts sampled at step start) or the
     independent review's form (entry included in the step that takes it,
     "smallest/consistent" dropped) (IR F-03; A W3/W7; B Condition 2).
  4. Charging rule: the documented total n is charged exactly — bus cycles
     when they occur, the remainder at instruction end; a negative
     remainder (STOP, 4(0/0)) is a per-form data defect for R0326 to
     resolve and disclose; DIVS/DIVU maxima are a recorded convention.
     Accuracy claim qualified: instruction totals and boundary-event
     placement cycle-accurate; intra-instruction placement, the number of
     even-slot phase waits, and exception-entry duration event-accurate
     (IR F-04/F-05; A 2.1(b)/W2).
  5. Register H-6 (autovectored IACK duration and E-clock phase convention —
     User's Manual §3.7, §5, Appendix B to be consulted at the bus-wiring Release) and H-7
     (IPL sample point, Figure 5-11) (IR F-05). *[AMENDED by ADR-0023 A2 (R0563), RATIFIED 2026-11-18: the reason is inaccurate (Figure 5-11, UM p.5-10, places the sample at the end of S4 of the last bus cycle; G0 t1 §2). H-7 now covers chipset-event level changes only ("sampled at the boundary CCK", kept, reason rewritten in A2.3 D-A2.3, trigger: bus-trace evidence). Register-write changes are CC-41 / R-IPL-LAT.]*
  6. C3: the attachment times CPU bus-cycle accesses only; an untimed
     storage path exists for DMA participants, test seeding and observation
     (Manifest §15.7); ADR-0015 decides its form (IR F-06; A W5a).
  7. Decisions 5 and 6 reworded to "closed at design level; structural
     confirmation owed at the bus-wiring Release against the implemented bus path"; reopen
     conditions: a prefetch queue, any bus-originated exception, any change
     to ADR-0011's Group 0 pushed-PC convention; mirror in this file's
     registry (IR F-07; A 2.5/W6; B Condition 1).
  8. Prefetch: its *existence* is a disclosed simplification (§17.6), only
     its *placement* is hypothesis H-2; the Consequences remedy sentence
     names a prefetch queue as a CPU-internal refinement that leaves the
     bus path and step contract intact (A W4/W10; IR F-08/F-11).
  9. Declare in `validation_strategy.md`, `tests/README.md` and the new
     test's header that the composed-machine exact-CCK assertions encode
     the idle clause and will be revised by the Release implementing the
     executing clause (A C7).
  10. Alternatives C becomes "direction recorded here; decided by
     ADR-0015", with ADR-0015's obligations (a)–(g) listed, while the
     principles of items 1, 2 and 6 stay in Decision 3 (A W5; IR §5).
  RECOMMENDED (Francesco's discretion): Machine Configuration Baseline line
  in the Release Document (A R1); `frame` wrap note and the stale "Roadmap
  Sec 8" comment (B §7); initiation-vs-ownership sentence (IR §8); H-8
  fetch-ahead functional trigger (IR F-11); reset-order / RESET bus cycles
  as an ADR-0015 item (IR F-09); the bus-wiring Release's Gate 0 to weigh splitting STOP +
  poll into R0328 (IR F-10); rule 13 heading vs bullets (A R5); suite-count
  convention at Gate 4 (A R7); standard-range check precedes `memset` (A R8).
    **Francesco's decisions (2026-08-22): all ten applied; item 3 in pass
  A's three-clause form; PAL confirmed; documents stay in R0325's
  `docs/`; Gate 3 on Opus via `gate-new-mechanism-implementation`.
  ADR-0013 set to Accepted. Applied in: ADR-0013 (Status, Alternatives
  A3/B4/C, Decisions 2–6, Consequences, Future Implications); the design
  document (Secs 2, 4, 5, 6, 7, 8, 12, 14); the Research record (H-2
  reworded, H-6/H-7 and S-1 added, F-11 caveat); `validation_strategy.md`
  and `tests/README.md` (C7); `master_clock_semantics.md` 4.1 (R8); the
  Release Document (Status, baseline line, Gate 2/3 entries, Sec 16);
  `docs/README.md`; this file's registers below.**
- Gate 3–5: NOT STARTED. Awaiting Francesco's approval of the Gate 2
  verdict before Gate 3 begins (this milestone's own explicit stop
  condition).

Scope in one line: `am_timing_t` becomes the real CCK master clock
(64-bit CCK counter; `hpos`/`vpos`/`frame`; PAL and NTSC constant sets;
`am_timing_tick`); `am_machine_step` = one CCK (ADR-0013's idle clause);
`step_count` removed; zero diff on CPU/Memory/Chipset/status/HAL; one new
host suite; skeleton suite's step test updated in place. Target
validation N/A.

---

## Where the milestone's knowledge lives

- **Research record (primary sources only):**
  `releases/R0325_Machine_Timing_Master_Clock/docs/research_machine_timing_ground_truth.md`
  — findings F-1…F-13 (clock ratio; line/field structure; DMA slot
  allocation with the first source-read transcription of AHRM Figure 6-9;
  priorities and the 68000 even-cycle rule; 68000 bus cycle and wait
  states; every M68000 User's Manual Section 8 timing table; interrupt
    pending semantics; blitter cycle cost; the AHRM's own odd/even naming
  inconsistency between Ch. 2 and Ch. 6), hypotheses H-1…H-7 and the
  disclosed simplification S-1.
- **Architecture design (milestone-wide):**
  `releases/R0325_Machine_Timing_Master_Clock/docs/machine_timing_architecture.md`.
- **Normative decisions:** `docs/adr/0013-cck-master-clock-and-machine-step.md`
  (Accepted 2026-08-22, with a 2026-08-23 editorial note recording the
  renumbering below). **ADR-0014** —
  `docs/adr/0014-cpu-instruction-timing-exposure.md`, Accepted
  2026-08-23 — is R0326's own record; its numbering note is the
  authoritative mapping for the renumbering. Scheduled: **ADR-0015**,
  the timed bus path (the record ADR-0013 calls "ADR-0014"), at the
  bus-wiring Release.

## The execution model, in five sentences (so a compacted session keeps it)

Time is a CCK counter owned by `am_timing_t`; the 68000 clock is exactly
2 × CCK; no frequency is used inside the machine. Instruction handlers
stay atomic; every CPU bus cycle (a 16-bit word transfer — a 32-bit
access is two, each separately granted) is timed: the machine advances
one CCK at a time — Timing first, then every participant in AHRM
priority order, the 68000 last — and at each CCK the arbiter decides,
with the chipset's state as of that CCK, whether the access may complete
there (a grant is decided at the CCK it applies to, never predicted);
bus cycles are charged when they occur and the remainder of the
documented total `n` (User's Manual Section 8) at instruction end, so
the total charged is exactly `n`. The chipset is caught up lazily at each
bus cycle and each instruction boundary; pending interrupts are sampled
at the start of each step (User's Manual 6.3.2). `am_machine_step` is a
quiescence boundary conditioned on machine state, never the caller: one
CCK when the CPU is not executing (not yet driven / stopped / halted);
one exception-processing sequence when one is recognised at the
boundary; otherwise one instruction, CCK-exact. Accuracy: instruction
totals (exact where tabulated; maxima a recorded convention) and the
placement of boundary events are cycle-accurate; intra-instruction
placement, the count of even-slot phase waits, and exception-entry
duration are event-accurate (H-2, H-3, H-6, H-7) until bus-trace
evidence exists. The CPU initiates clock advance; Timing owns the clock.

## Planned Release sequence (each gets its own Gate 0; not commitments)

| Release | Concept | Notes |
|---|---|---|
| R0325 | CCK master clock; `am_machine_step` meaning (ADR-0013) | **FROZEN 2026-08-22** |
| R0326 | CPU publishes `n(r/w)` per executed instruction (Manifest Sec 20.3) — **ADR-0014, Accepted 2026-08-23** | **ACTIVE.** Gates 0–2 complete on Fable; Gate 2 PASS WITH CONDITIONS; mechanism + a ten-form proof set. New CPU execution state → singleton, rule 13. **The seven-batch data rollout after it runs as ordinary SEQUENTIAL Releases** — see the batching note below |
| R0327 | Batch B1: Table 8-2/8-3 (MOVE/MOVEA), 76 rows | **FROZEN 2026-08-23.** All EXACT, no divergence found. |
| R0328 | Batch B2: Table 8-4's ADD/ADDA row + Table 8-1, 77 rows | **FROZEN 2026-08-23.** All EXACT, `**` bump resolved and verified, no divergence found. |
| R0329 | Batch B3: Table 8-4's SUB row + Table 8-1, 78 rows | **FROZEN 2026-08-23.** All EXACT, no divergence found, no authoring correction needed. SUB/SUBA at 100% coverage. |
| R0330 | Batch B4: Table 8-4's AND/OR rows + Table 8-1, 106 rows | **FROZEN 2026-08-23.** All EXACT, no divergence found, no authoring correction needed. AND/OR at 100% coverage of their existing addressing-mode surface (AND's own B/W `pcdi` gap is pre-existing, unaffected). |
| R0331 | Batch B5: Table 8-4's EOR row + Table 8-1, 24 rows | **FROZEN 2026-08-23.** All EXACT, `***` footnote resolved by direct code inspection (`EOR Dn,Dn` is a complete standalone value, not a composition base — the two readings are numerically indistinguishable, since Table 8-1's own Dn/An row is 0,0,0; settled by confirming `handle_eor_[bl]_dn_dn` call no `am_memory_*` function at all), exhaustive cross-check (all 24 forms, not sampled) given the genuine interpretive risk. EOR at 100% coverage of its own addressing-mode surface. |
| R0332 | Batch B6: Table 8-4's CMP/CMPA row + Table 8-1, 57 rows | **FROZEN 2026-08-23.** All EXACT, confirmed no `**` bump on the Long row (unlike ADD/SUB/AND/OR) by both the printed table text and direct code inspection (`handle_cmp_l_dn_dn`/`handle_cmpa_l_an`/`handle_cmpa_l_dn` contain no addressing-mode-dependent cost logic at all). CMP/CMPA at 100% coverage of their own existing dispatch-table surface; CMP's pre-existing "no An-source row" gap confirmed still true, unaffected. |
| R0333 | Batch B7, first slice: Table 8-5's ADDI/SUBI rows + Table 8-1, 48 rows | **FROZEN 2026-08-23.** All EXACT, confirmed the `op #,Dn` column's own standalone (no `+`) reading and the single-register-field opcode convention (genuinely different from every Table 8-4 mnemonic) by direct code inspection before any constant was written. ADDI/SUBI at 100% coverage of their own existing dispatch-table surface. First Release outside Table 8-4. |
| R0334 | Batch B7, second slice: Table 8-5's ANDI/EORI/ORI rows + Table 8-1, 72 rows | **FROZEN 2026-08-23.** All EXACT, confirmed ANDI's own differing Long `op #,Dn` value (`14(3/0)` vs EORI/ORI's `16(3/0)`) by both primary source text and direct code inspection; confirmed and excluded ANDI/EORI/ORI's own six Table 8-12 CCR/SR handlers. ANDI/EORI/ORI at 100% coverage of their own Table 8-5 surface. |
| R0335 | Batch B7, third slice: Table 8-5's CMPI row + Table 8-1, 24 rows | **FROZEN 2026-08-23.** All EXACT, confirmed CMPI's own read-only `op #,M` shape (`w=0` throughout) by direct code inspection, matching CMP's own shape at Table 8-4. CMPI at 100% coverage of its own existing dispatch-table surface. |
| R0336 | Batch B7, fourth slice: Table 8-5's MOVEQ row, 1 row | **FROZEN 2026-08-23.** EXACT, the smallest possible slice - one dispatch row, one printed value, confirmed zero memory access and the register-at-bits-11-9 convention by direct code inspection. MOVEQ at 100% coverage. |
| R0337 | Batch B7, fifth and FINAL slice: Table 8-5's ADDQ/SUBQ rows + Table 8-1, 52 rows | **FROZEN 2026-08-23. Table 8-5 closed entirely.** All EXACT, confirmed the footnote's own correct reading (absent Byte An form, not absent Long) and the genuine ADDQ-vs-SUBQ Word `op #,An` asymmetry (4 vs 8) by direct code inspection. ADDQ/SUBQ at 100% coverage. |
| R0338 | Batch B8, first slice: Table 8-6's CLR/NEG/NEGX/NOT rows + Table 8-1, 96 rows | **FROZEN 2026-08-23.** All EXACT, confirmed the real-read-then-write memory shape and the bare-size register-form naming convention by direct code inspection. Disclosed correction: CLR.W swapped to TST.W in 3 pre-existing "unattached form" tests (R0327's own predicted recurrence). CLR/NEG/NEGX/NOT at 100% coverage. |
| R0339 | Batch B8, second slice: Table 8-6's NBCD row + Table 8-1, 8 rows | **FROZEN 2026-08-23.** All EXACT, exhaustive cross-check, no disclosed correction needed. NBCD at 100% coverage. |
| R0340 | Batch B8, third slice: Table 8-6's TAS row + Table 8-1, 8 rows | **FROZEN 2026-08-23.** All EXACT (documented), registered new disclosed simplification S-2 and exception-list entry X-P7 (TAS's own indivisible bus lock, not modelled, corroborated by AHRM finding F-6). All checks passed first run. TAS at 100% coverage. |
| R0341 | Batch B8, fourth slice: Table 8-6's Scc row (Register only), 16 rows | **FROZEN 2026-08-23.** Gate 0 reversed-burden-of-proof: Outcome A, existing mechanism (Bcc/STOP/DIVU's own outcome-dependent EXACT pattern) sufficient, no escalation. Zero divergence, all checks first-run clean. Scc's own Memory column has no dispatch row at all (disclosed CPU-implementation gap). Register-direct form at 100% coverage. |
| R0342 | Batch B8, fifth and FINAL slice: Table 8-6's TST row + Table 8-1, 24 rows | **FROZEN 2026-08-23. Table 8-6 closed entirely.** All EXACT, confirmed TST's own size-invariant, no-"double for Long" composition (Memory base equals Register at every size) by direct code inspection; double-entry verified against both a hand-typed Table 8-1 and a re-derivation from R0338's own already-verified CLR constants. Discharged R0341's own reserved placeholder-swap obligation (`TST.W` → `ASL.W (An)`, 4 call sites), necessity and sufficiency both confirmed by actual before/after Gate 4 runs. TST at 100% coverage. |
| R0343 | Batch B9: Table 8-7's single Shift/Rotate row (all 8 mnemonics) + Table 8-1, 103 rows | **FROZEN 2026-08-23. Table 8-7 closed.** The campaign's FIRST computed-`n` publication (`6+2n`/`8+2n`), settled as EXACT from ADR-0014's own Decisions 1 and 4 rather than escalated - the formula is named verbatim in the Accepted ADR. Found and pinned the raw-vs-effective count trap: ROXL/ROXR take a zero-net-effect early return at count mod 9/17/33 yet still cost `base+2*count`; asserted per size. All 104 handlers verified programmatically. Placeholder swap discharged (`ASL.W (An)` -> `CMPM.W (An)+,(An)+`, a WORD form being required). Run on Opus at Francesco's CLI choice (rule 14 deviation, recorded). |
| R0344 | Batch B10: Table 8-8's four Bit Manipulation columns + Table 8-1, 68 rows | **FROZEN 2026-08-23. Table 8-8 closed.** Primo batch a kind MISTO: 62 `EXACT` + 6 `MAXIMUM`. L'unico asterisco di 8-8 va letto per cella - copre solo le forme Long register di BCHG/BCLR/BSET; **le forme Long di BTST NON sono stellate e restano EXACT**, perche' BTST non scrive mai. Classificazione gia' decisa da ADR-0014 Decision 5 (Classe M), nessun meccanismo nuovo. Solo `n` e' massimo: `r`/`w` esatti ovunque, tutte e 68 MATCH row. Nessun placeholder swap dovuto (confermato da zero-diff). Eseguito su Opus per scelta CLI di Francesco (deviazione rule 14, registrata). |
| R0345 | Batch B11: Table 8-9's remaining rows (BRA, BSR, 16 DBcc), 18 rows | **FROZEN 2026-08-23. Table 8-9 closed (32/32).** DBcc ha TRE celle outcome-dependent che differiscono in `r` oltre che in `n` - pattern Scc di R0341 esteso da due costanti a tre, mappatura letta dai tre percorsi di successo di `resolve_dbcc`. Tre nuove voci exception list: X-P8 (BRA.B), X-P9 (BSR.B), X-P10 (DBcc counter expired), tutte fetch-ahead S-1; **non accorpate a X-P1**, la cui clausola "(if resolver-shared)" e' falsa. Correzione dichiarata a un test congelato di R0326: RISCRITTURA, non sostituzione, perche' BRA ne era il soggetto e non un placeholder. Opus per scelta CLI. |
| R0346 | Batch B12: Table 8-10's JMP/JSR/LEA/PEA rows, 28 di 56 righe | **FROZEN 2026-08-23. Table 8-10 NON chiusa.** MOVEM (28 righe) deferito con causa: possiede due celle in quarantena da R0326 Sec 8.3 piu' la formula popcount e l'asse di direzione - il suo Release deve regolare le celle con convenzioni numerate. Celle complete, nessuna composizione con Table 8-1 (primo batch dal R0327). Nuova voce X-P11: 4 forme con -1 read (JMP ai/ix/pcix, JSR ai); LEA e PEA combaciano ovunque perche' non trasferiscono il controllo. Asimmetria JMP 14(3/0) vs JSR 22(2/2) su ix notata ma NON messa in quarantena: F-10 ha segnalato due altre celle in questa tabella e non questa. Opus per scelta CLI. |
| R0347 | Batch B13: Table 8-10's MOVEM rows, 28 righe | **FROZEN 2026-08-23. Table 8-10 CHIUSA.** Discarica la quarantena R0326 Sec 8.3: **X-C3** (`12+8n(3+2n/0)`) e **X-C4** (`16+4n(4+n/0)`), entrambe pubblicate come kind CONVENTION. Immagine di pagina NON ottenuta - dichiarato, non glissato; presa la via della convenzione numerata che Sec 8.3 prevede. Corroborate da misura: a n=8 il valore stampato di MOVEM.L `(An)+` avrebbe il modello che ECCEDE il documentato di 7 read, direzione impossibile sotto prefetch. Prima forma con `n`, `r` E `w` tutti dipendenti dal conteggio (struct a 6 coefficienti). Nuove S-3 e X-P12: le 16 forme M→R leggono una parola in meno perche' il 68000 ne legge una oltre l'ultimo registro - **non** S-1, quindi helper dedicato. Opus per scelta CLI. |
| R0348 | Batch B14: Table 8-11 (ADDX, SUBX, CMPM, ABCD, SBCD), 19 righe | **FROZEN 2026-08-23. Table 8-11 chiusa.** **Tutte e 19 combaciano** - nessuna voce di eccezione, convenzione, semplificazione o flag: prima tabella dalla 8-5 senza nulla in sospeso, registrato come risultato perche' e' la controprova che le divergenze altrove sono localizzate e non una deriva sistematica. Discarica l'obbligo del placeholder: `CMPM.W` → **`MULU.W (An)`**, scelto per longevita' (residuo stellato di Table 8-4 = ultimo batch della campagna) e per il vincolo word-or-long; entrambi i motivi ora scritti nei commenti dei test. Gate 4 pre-swap fallito su 3 call site, come previsto. Opus per scelta CLI. |
| R0349 | Batch B15: Table 8-12 (Miscellaneous) + ILLEGAL, 65 righe | **FROZEN 2026-08-23. Table 8-12 chiusa; quarantena R0326 Sec 8.3 COMPLETAMENTE discaricata.** **X-C5** (RTR `20(5/0)`, kind CONVENTION): segnalata su base semantica, quindi risolvibile dal codice - `handle_rtr` esegue davvero 4 read; col valore stampato il modello ECCEDEREBBE il documentato. Asimmetria MOVE to CCR/SR **spiegata** dalla misura (CCR combacia a tutti i 12 modi, SR e' +1 a tutti i 12: MOVE to SR cambia S e T e l'hardware ricarica il prefetch). **S-4/X-P14: incoerenza trovata NEL MODELLO** - `move_sr_dest` scrive senza il read documentato mentre `clr` lo esegue; registrata, non riparata. Due errori di collocazione publish presi dai test (TRAPV, CHK). Opus per scelta CLI. |
| R0350 | Batch B16: Table 8-13 (MOVEP), 4 righe | **FROZEN 2026-08-23. Table 8-13 chiusa.** Unica istruzione della campagna con conteggi documentati in BYTE, non in parole - verificato contro gli handler invece di leggere le cifre a valore facciale. Tutte e 4 combaciano. |
| R0351 | Batch B17: residuo stellato di Table 8-4 (MULU/MULS/DIVU/DIVS), 43 righe | **FROZEN 2026-08-23. ULTIMO BATCH DI DATI: 1164/1164 righe pubblicano.** ADR-0014 Decision 5 riservava a questo batch la scelta su MULS/MULU: adottata la **formula esatta documentata** `38+2n` (EXACT) perche' la fonte la stampa per intero; DIVU/DIVS restano **MAXIMUM** perche' per loro nessuna formula e' documentata. Le due regole di conteggio riconciliano sul massimo stampato 70 ai rispettivi casi peggiori (`$FFFF` e `$5555`), con i valori incrociati asseriti a prova che sono distinte. Placeholder ritirato **senza successore**: i 4 call site riscritti, non sostituiti. Opus per scelta CLI. |
| B8 (further slices) / B9–B(n) (identifiers assigned as each opens) | The rest of the instruction-timing data rollout: Table 8-6's last remaining mnemonic (TST, carries the placeholder-swap obligation - reserved successor: ASL.W (An)); 8-7/8 shifts+bits; 8-9/10 flow control+MOVEM; 8-11/12/13 the rest (including Table 8-12's own ANDI/EORI/ORI-to-CCR/SR forms, deferred from B7's second slice; TAS's own future locked-bus-cycle obligation, S-2; and Scc's own missing memory-form addressing modes, a CPU Architecture milestone concern, not Machine Timing's own) | each flips its row gates, extends the exception list, carries its own independent test transcription; **sequential, not batched** until Francesco extends the Optimization Protocol |
- **S-4 (R0349): `handle_move_sr_dest_*` non esegue il read read-modify-write documentato.** Table 8-12 stampa MOVE from SR verso memoria come `8(1/1)`, la stessa forma di CLR, e `handle_clr_*` esegue deliberatamente quel read (R0338). I 7 handler `move_sr_dest_*` scrivono senza leggere. Incoerenza interna al modello, non un artefatto del manuale. Renderli coerenti e' lavoro di architettura CPU, fuori dallo scope di Machine Timing - registrato qui come il gap delle forme memoria di Scc a R0341.
| (after the campaign) | Timed bus path on Memory's bus attachment + CPU wiring (**ADR-0015**, resolving ADR-0004/0005); `am_machine_step` clauses (ii)–(iii); even-slot rule (H-3); interrupt boundary poll (level 0); STOP state | closes ADR-0012's "both halves together". Campaign-first is a **chosen** dependency, not a forced one — Francesco may pull this Release forward, with `UNAVAILABLE` forms taking a disclosed refuse-to-step posture |
| R0328+ | level-7 edge detection, exception priority arbitration, `am_machine_run_*` helpers as first needed | |
| (Custom Chipset milestone) | slot-class table with real DMA channels, Copper/blitter priority, interlace/LOF, refresh slots (H-5) | consumes the arbiter interface the bus-wiring Release defines |
| (Platform-layer Release) | real-time pacing against a HAL hardware tick — first Target-Side-applicable Release since R0123 | Francesco performs the hardware step |

## Hypotheses register (must be carried, never silently promoted)

| ID | Open question | Convention in force | Verify at |
|---|---|---|---|
| H-1 | Which NTSC lines are 228 CCK long (phase of the alternation) | odd `vpos` → long; line 0 short | Custom Chipset beam-counter work / any primary-source statement |
| H-2 | Intra-instruction placement of bus cycles and idle clocks (Section 8 gives totals only) | handler access order, earliest grant; remainder of the documented n charged at instruction end | bus-trace evidence (Visual68000-style track, later, separate) |
| H-3 | CPU bus-cycle phase vs the even CCK slot; wait when mis-phased | first CPU-eligible free slot ≥ start; mis-phase waits exactly one CCK | same as H-2; first DMA channel |
| H-4 | ROM/fast accesses phase-aligned to even slots or unconditioned | none needed until regions exist | Memory System milestone |
| H-5 | Exact refresh slot indices within $00–$07 | none needed until refresh DMA exists | Custom Chipset refresh Release |
| H-6 | Autovectored interrupt-acknowledge duration and E-clock phase (Table 8-14's 44(5/3) assumes a 4-clock IACK; Amiga IACK is VPA/E-synchronised; E phase undefined at power-on) | none needed before the bus-wiring Release; E phase to be fixed by a documented convention | the bus-wiring Release / ADR-0015: consult User's Manual Sec 3.7, Sec 5, Appendix B |
| H-7 | IPL sample point relative to the instruction's last bus cycle (Figure 5-11) *[AMENDED by ADR-0023 A2 (R0563), RATIFIED 2026-11-18: the reason is inaccurate (Figure 5-11, UM p.5-10, places the sample at the end of S4 of the last bus cycle; G0 t1 §2). H-7 now covers chipset-event level changes only ("sampled at the boundary CCK", kept, reason rewritten in A2.3 D-A2.3, trigger: bus-trace evidence). Register-write changes are CC-41 / R-IPL-LAT.]* | sample at the start of the step, same CCK as the previous boundary (ADR-0013 Decision 2) | bus-trace evidence; Figure 5-11 re-read at the bus-wiring Release |
| H-8 | The clocks a partially-executed instruction consumed **before** a Group 0 (Address Error) fault. Table 8-14 documents the entry (50(4/7)); Section 8 documents totals for *completed* instructions; the pre-fault time appears nowhere | the published cost of an Address-Error-consumed execution is the entry cost alone (X-C2, R0326) | bus-trace evidence would show the aborted instruction's pre-fault cycles directly. **Named consequence:** for deep effective addresses the pre-fault plus entry bus cycles can exceed the published 50 clocks (illustration corrected at R0352's Gate 3: the originally-cited `MOVE.L (xxx).L,(xxx).L` has no dispatch row in this codebase — no memory-to-memory MOVE is decoded; the real, tested instance is `ADDI.L #imm,(xxx).L` trapped on its destination read, 14 word cycles = 28 CCK vs the published 25), a second instance of ADR-0013 3(c)'s negative-remainder class — latent while nothing is charged, and a named obligation of ADR-0015 |
| S-1 (disclosed simplification, Sec 17.6 — not a hypothesis) | The 68000's fetch-ahead is documented to exist (Section 8, Table 8-9, Table 8-14) but is not modelled | none — totals are exact without it; consequence: stale-fetch semantics for code modifying the following word(s) | Historical Validation failure attributable to stale fetch, or bus-trace evidence; remedy is a CPU-internal prefetch queue (ADR-0013 Decision 5's reopen condition) |
| S-2 (disclosed simplification, registered R0340/B8 slice 3 — not a hypothesis) | TAS's own MC68000-documented indivisible (locked) read-modify-write bus cycle is not modelled — `handle_tas_*`'s own 7 memory forms each perform a plain, interruptible read then a plain, interruptible write, confirmed by direct inspection of every handler. Corroborated by AHRM finding F-6 ("the indivisible read-modify-write cycle... will not fit into a DMA memory access slot"), independently captured in R0325's own research before this question was asked. Extends R0326's own Class P framework (`specs/instruction_timing_semantics.md` Sec 8.4, which explicitly anticipated single-operand mnemonics needing this) with exception-list entry **X-P7**: documented `n(r/w)` is published and charged exactly as composed; the model's own real access is one read short at every memory form (writes identical), confirmed exhaustively (all 7 forms) at R0340's own Gate 4, first run, zero correction needed | none — TAS's own documented figure is published faithfully; consequence: TAS's own real execution in this model is interruptible by DMA in a way the documented figure assumes it is not | bus-trace evidence, or the Custom Chipset milestone's arbiter work — **trigger transferred by ADR-0015 Decision 12** (no lock primitive at the bus-wiring Release: with no DMA participant a lock is unobservable, and AHRM F-6 makes the eventual enforcement an arbiter-side exclusion whose semantics are Custom Chipset research) |

## Known Architectural Gaps Registry (this milestone)

Inherited from `CPU_MILESTONE_STATE.md`, with their new status:

- **Interrupts, DMA, bus arbitration/contention, cycle-accurate timing** —
  now *this* milestone's job; decomposed into R0326, the B1–B7 data
  rollout, and the bus-wiring Release in the sequence table above.
- **A Machine Bus abstraction (ADR-0004/0005)** — to be introduced by
  the bus-wiring Release as the timed access path (ADR-0015), earlier than ADR-0005's
  own predicted trigger, for the reason given in
  `machine_timing_architecture.md` Sec 6.
- **PC ownership / transient state (`instruction_pc`/`next_pc`)** —
  **closed at design level by ADR-0013 (Decision 5); structural
  confirmation owed at the bus-wiring Release / ADR-0015** (no participant reachable from
  the catch-up loop has any path to `am_cpu_t`, traced in code). No new
  CPU state. Reopen if a prefetch queue, any bus-originated exception, or
  a change to ADR-0011's Group 0 pushed-PC convention is ever introduced.
- **ADR-0012's re-examination trigger ("a per-access cycle or bus-cycle
  accounting model")** — **re-examined at design level by ADR-0013
  (Decision 6) and standing; structural confirmation owed at
  the bus-wiring Release / ADR-0015, R0324-style, against the implemented bus path** (bus
  path carries no CPU state; ADR-0012's mask-update-immediately-follows
  invariant still holds with the attachment present on `am_memory_t`).
- **The historical Amiga Chip RAM / full memory map** — unchanged; Memory
  System milestone (after this one). Consequence for this milestone: the
  only region that exists is historically chip RAM, so the bus-wiring
  Release's arbiter
  treats every access as a chip-bus access, correctly.
- **Raspberry Pi 4 bare-metal work beyond R0123** — unchanged; the
  real-time pacer is the first Target-Side-applicable Release.

New in this milestone:

- **Interlace / long fields (LOF), VHPOSR encoding** — Custom Chipset;
  `am_timing_t` will gain an explicit line-count interface then.
- **`AM_MACHINE_VIDEO_STANDARD = PAL`** — provisional machine-profile
  choice (Manifest Sec 15.2) pending Francesco's confirmation and the
  profile mechanism.
- **Placement of milestone-wide documents inside R0325's `docs/`** —
  **confirmed by Francesco 2026-08-22** (no `docs/architecture/`;
  repository structure unchanged, Manifest Sec 6.3).
- **`AM_MACHINE_VIDEO_STANDARD = PAL`** — **confirmed by Francesco
  2026-08-22** as the provisional reference configuration (supersedes the
  "pending confirmation" entry above); still to be absorbed by the
  machine-profile mechanism.
- **ADR-0015's obligations (a)–(i)** (ADR-0013, Alternatives C) and the
  recommended items not yet applied: the `frame` wrap note and the stale
  "Roadmap Sec 8" placeholder comment (Gate 3 housekeeping); rule 13's
  heading ("across Gates 2–4") vs its bullets (Gates 2–3) in the
  protocol document (Francesco to clarify at leisure); the suite-count
  convention to be stated once in R0325's Gate 4 report.
- **TAS's own indivisible (locked) read-modify-write bus cycle is not
  modelled** — registered as disclosed simplification **S-2** and
  exception-list entry **X-P7** at R0340 (batch B8, slice 3); see the
  Hypotheses register above. A new, named obligation for the
  bus-wiring Release (ADR-0015): an actual locked-bus-cycle primitive,
  should DMA-slot contention around TAS ever need precise modelling
  (AHRM finding F-6 already documents that TAS's own indivisible cycle
  will not fit a DMA slot at all — a hard exclusion the arbiter will
  need to enforce, not merely a timing detail).
- **Registrazioni di ADR-0015 (fase design, 2026-08-23; implementazione a
R0352/R0353):** **X-C6** riservata — resto di boundary negativo per
esecuzioni consumate da Group 0 con EA profondi: si addebita solo il
tempo realmente concesso, convenzione numerata che risolve la
conseguenza nominata di H-8 (gate: invariante `4*(r+w) <= n` su tutte
le celle pubblicate, asserita al Gate 4 di R0352). **X-C7** riservata —
costo dell'entry di interrupt autovettorizzato = Table 8-14 `44(5/3)`
come stampato, footnote IACK-4-clock dichiarata, kind CONVENTION,
pubblicata dal percorso d'entry a R0353; H-6 resta aperta col modello
E-clock deferito al lavoro CIA/Paula. **X-P15** riservata — la sequenza
di reset esegue 4 dei 6 read documentati (coppia prefetch S-1).
**Nuovo open check, non-quarantinante:** l'immagine di pagina di
Figure 2-6 (M68000 UM) come conferma economica dell'ordine delle parole
a 32 bit — l'ordine e' regolato dal testo normativo del manuale
(l'ordinale «the second word» + lo scopo dichiarato della figura),
inferenza a ragionamento esplicito per disciplina F-13; nessun dato
pubblicato e nessun grant ne dipende. **H-7:** il re-read di Figure
5-11 e' discharged by disclosure (waveform illeggibile in forma testo,
stesso limite di Appendix B); convenzione invariata, resta aperta.
**Registro gap: l'item ADR-0004/0005 (Machine Bus deferito) si chiude
con ADR-0015** — il bus e' deciso; conferma strutturale alle release di
implementazione.

**Scc's own memory-destination addressing modes are not implemented
  at all** — found at R0341 (batch B8, slice 4): every one of the 16
  condition-code dispatch rows uses `MASK=0xFFF8` (register-direct
  only); no `handle_s<cc>_ai`/`_al`/`_aw`/`_di`/`_ix`/`_pd`/`_pi`
  handler exists anywhere, for any condition. Table 8-6's own Memory
  column (`8(1/1)+`, identical for both outcomes) therefore has no
  dispatch row to attach timing data to. This is CPU-architecture
  work (new addressing-mode decoding for 16 opcodes), not a
  timing-data question — out of scope for the Machine Timing
  milestone's own data-rollout campaign entirely; owner and timing
  are Francesco's own call (CPU Architecture milestone territory,
  closed per `CPU_MILESTONE_STATE.md`, would need its own reopening
  decision).
- **Open transcription checks** — now four cells, all quarantined (no
  data published for any form that touches one) until a page-image
  re-check or a batch-registered convention: the two MOVEM cells and the
  one MOVE.L cell flagged in the Research record's F-10, plus **Table
  8-12's RTR 20(2/0)**, found at R0326's Gate 0 and confirmed at its
  Gate 2 to be semantically impossible — RTR pops a CCR word and a PC
  long, so `r` cannot be 2; 20(5/0) is the value consistent with the
  table's own zero-idle pattern for RTE (20(5/0)) and RTS (16(4/0)), but
  it is **not adopted**, because the anomaly is most plausibly a
  text-extraction defect and the page image is the cheap decisive check.
  Owner: whichever future batch reaches Table 8-12 (B7 closed at R0337
  without touching it — Table 8-12 was never in its own scope; ANDI/
  EORI/ORI's own deferred CCR/SR forms, R0334, share the same future
  owner).

---

## Two items awaiting Francesco's word (neither blocks R0326)

1. **Batching sanction — NOT granted, so not used.** R0326's Gate 2 found
   that `docs/guides/CONCURRENT_RELEASE_PROTOCOL.md` expires by its own
   text with the CPU Architecture milestone ("Extending it to future
   milestones requires Francesco's explicit approval"), and that this
   file's earlier "may batch under the Optimization Protocol" sentence
   was the session's wording, not his approval. **Until he extends it,
   the B1–B7 data rollout runs as ordinary sequential Releases** —
   slower, fully compliant, and nothing in R0326 depends on the grant.
2. **The ADR renumbering** (R0326's record took ADR-0014 in creation
   order; the timed-bus-path ADR becomes ADR-0015) was applied under his
   standing autonomy grant of 2026-08-23 and is **subject to his
   ratification**. The editorial note in ADR-0013 and the numbering note
   in ADR-0014 both say so. R0325's frozen documents and the verbatim
   reviews were deliberately left unedited (Manifest Sec 11.2), so a
   reader of those still meets the old name — which is exactly what the
   authoritative mapping exists to resolve.
3. **`~/.claude/settings.json` carries `"effortLevel": "xhigh"`**, while
   `CLAUDE.md`, this file and every design-phase record assert
   `effortLevel: max`. Almost certainly the same tier under a different
   name, but flagged rather than assumed (Manifest Sec 7.2): either the
   records' wording is informal and should be read as "the maximum tier",
   or the setting has drifted and should be corrected.

## Next Atomic Action

**Nessuna release in coda: la milestone e' completa nei suoi quattro
componenti.** Il prossimo atto e' di Francesco — le cinque ratifiche
consolidate elencate nello status qui sopra. Alla ratifica: questo file
diventa storia chiusa (come CPU_MILESTONE_STATE.md), la milestone
successiva del Roadmap e' **Memory System** (mappa degli indirizzi,
Chip RAM, regole di ownership, visibilita' — F-8/H-4 gia' registrate
come suoi input), che apre con la propria fase e le proprie decisioni
di modello. Se invece Francesco chiede altro lavoro dentro Machine
Timing (p.es. il trace hook §23.2 per la pista Visual68000, o un
E-clock anticipato), quello riapre da qui con un Gate 0 proprio.

Model policy for a data batch: it introduces no new architecture and no
new CPU state, so it is **not** escalated — Gate Model Policy rule 11's
Sonnet default applies to every Gate, and the design-phase override does
not reach it (no research or design is involved: the data is already
transcribed in F-10 and the contract is Accepted). Escalate only if its
own Gate 0 genuinely finds otherwise.

After B7's remaining slices (and however many further slices the other
tables need): the bus-wiring Release (ADR-0015).

---

## R0326 in one paragraph (so a compacted session keeps it)

The CPU publishes
the documented `n(r/w)` of each executed instruction (Manifest Sec 20.3).
the documented `n(r/w)` of each executed instruction as new CPU state,
`last_instruction_timing` — `{ kind, n, r, w }`, four `uint16_t`, written
by one static helper at the point of last knowledge (the handler, or
centrally inside `am_cpu_raise_exception` for instruction-originated
vectors), never by the dispatch table, because an execution consumed by
an Address Error must publish the entry's cost and not the instruction's.
`kind` ∈ NONE / UNAVAILABLE / EXACT / MAXIMUM / CONVENTION makes the
disclosure machine-readable: during the rollout a per-row gate keeps
un-migrated forms honestly `UNAVAILABLE` rather than stale. Values are
**documented only** — actual bus-cycle counts stay unowned here (ADR-0013
obligation C(g) gives them to ADR-0015) and are measured in the test
harness by linking with GNU `ld --wrap` on the six `am_memory_*` symbols,
so the cross-check is non-tautological and no machine source or call site
changes. Two numbered conventions are recorded rather than hidden: **X-C1**
publishes STOP as 8(2/0) where the source prints 4(0/0) (the printed cell
is only intelligible through the prefetch stream S-1 does not model; 8 is
the two real fetches' bus time with zero invented idle — the minimum
non-fabricated value), and **X-C2/H-8** gives an Address-Error-consumed
execution the entry cost alone. Source data: the Section 8 tables
transcribed in R0325's Research record, F-10.

Then the bus-wiring Release (timed bus path, ADR-0015 — obligations (a)–(i) are listed in
ADR-0013's Alternatives C and must all be settled there), with autonomy
resumed as for the CPU milestone: stop only at a bare-metal validation
step, a genuinely insurmountable blocker, or a decision this file names
as Francesco's.
