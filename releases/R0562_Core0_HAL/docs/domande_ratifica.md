# R0562 - Domande: che cosa fa il core 0 oltre al ciclo dei colour clock

Testi: `docs/research/r0562_core0_hal/gate0_findings.md` (la ricerca), `docs/adr_0066_a2_digest_draft.md` e `docs/adr_0084_a_clean_core2_draft.md` (bozze, NON ratificate). Nessuna riga di codice finché non rispondi. Il Gate 0 è solo lettura del codice, conti e numeri già in archivio; **nessun test sulla scheda è stato fatto o simulato.**

**In breve.** Il core 0 spende, fuori dal ciclo dei colour clock, circa **15-23 mila cicli a riga** (15-24 % di B) [stima]; il buco di *Spooky Town* è **3,6 mila** a t = 40. Le cose misurate sulla scheda (R0537) sono già 5,0-5,3 mila: il disegno 4,1-4,6 mila, l'audio e la tastiera 0,5, Paula 0,4. Due voci non sono in nessuna cattura e sono le più grosse:
- **la pulizia della cache dell'immagine** (`dc cvac` su 1,3 MB a ogni campo, sul core 0): **6,0-8,3 mila** a riga, *calcolati* da un minimo di R0456 su un altro stadio, mai misurati;
- **i digest dei record**: la scheda li calcola a ogni riga e **nessuno li legge** se non è attaccata una "linea" di hash (solo l'immagine di hash e l'esportatore); **1,4-3,9 mila** a riga, *stimati* (ipotesi: 4-6 cicli per byte).

Il Gate 2 alla cieca su Opus serve per B e C (sotto), non per A.

---

## Q1. Quali proposte porto al Gate 1?

- **A - digest solo con la linea attaccata.** Si cambia `am_bus.c` (tre righe): la macchina calcola e produce **esattamente** le stesse cose; si smette solo di calcolare un valore che nessuno legge. Nessun core si muove. Risparmio 1,4-3,9 mila a riga (stima). Gate 2 su Sonnet.
- **B - la pulizia sul core 2, accanto al flip.** Solo HAL. **Cambia una tua decisione:** ADR-0084 D4.7 dice "la pulizia resta sul core 0, prima della pubblicazione... il core 2 non pulisce" (e la regola F6 del worker). Risparmio 6,0-8,3 mila a riga (calcolato, minimo). Nuovo contratto di ordinamento tra core: **Gate 2 alla cieca su Opus**, Gate 3 su Opus.
- **C - disegno, taglio e pulizia sul core 3** (lavoratore di presentazione). Risparmio 10-13 mila. **Riapre il tuo R0546 Q1 (a)** e il testo di E-PRES-FULL (ADR-0084 D14.2): è una nuova architettura. Opus per Gate 2 e Gate 3.

**Opzioni.**
- **(a) A + B.** Sono indipendenti, piccole, non si sovrappongono a R0559-R0561 nei file sorgente; A non muove core, B usa il core 2 già occupato dal flip.
- (b) Solo A.
- (c) A + B + C.
- (d) Niente: solo la strumentazione (Q2).

**Consiglio: (a).** Insieme valgono 7-12 mila a riga contro un buco di 3,6 mila, senza toccare il bus loop degli altri tre. C la tengo come riga di registro (R-PRES-CORE3): si apre solo se A, B e R0559-R0561 messi insieme non passano la regola L. B dipende da un numero calcolato: se preferisci vederlo misurato prima, Q2.

## Q2. Si misura prima? Una immagine di ricerca, un avvio (tuo)

Un'opzione di ricerca, spenta di default, sull'immagine con il core flip: legge il contatore `CNTPCT` attorno alla pulizia, al disegno, al drain dell'audio/tastiera, ai digest e al passo dello scarico (`am_bus_present`), e li stampa in ogni finestra da 5 s. Un avvio da circa 6,5 minuti su *Spooky Town*; può viaggiare nella visita unica con le immagini impilate di R0559-R0561. Trasforma i numeri "calcolati" e "stimati" in misurati e dimensiona la voce più grande rimasta (il "glue" per passo, 1,7-4,3 mila, stima), che né io né R0559-R0561 abbiamo toccato.

**Opzioni.**
- **(a) Sì**, nella visita unica.
- (b) No: si procede con Q1 e si legge l'effetto con la regola L.

**Consiglio: (a).** Costa un avvio che già farai, non cambia l'immagine di serie, e dice se B vale il suo Opus *prima* di scriverlo; se risulta sotto 2 mila a riga, lo ritiro.

## Q3. A cambia che cosa la macchina di serie calcola (non che cosa fa)

I digest sono il "documento d'identità" del record per l'hash di riga (ADR-0066 D6, ADR-0067 D4). A li calcola solo con la linea attaccata (cioè sempre nell'Oracolo e nell'immagine di hash, mai nell'immagine di serie). Le condizioni che propongo, tutte obbligatorie, nello spirito della tua Q6 del 2026-11-07: l'Oracolo a epsilon = 0; l'hash dell'intera macchina a ogni riga con la linea attaccata; **un confronto con la linea staccata contro quella attaccata sui quattro titoli** (stato finale, righe, audio uguali). Per la scheda: *"quando sul PC le immagini sono identiche saltiamo il test sulla board"* (tua regola, 2026-11-15); l'immagine di serie cambia nel codice del core 0, quindi te lo chiedo invece di applicarla io.

**Opzioni.**
- **(a) Sì, con quelle condizioni; nessuna riga della scheda oltre alla visita unica.**
- (b) Sì, ma una riga di scheda con l'Oracolo su *Workbench 1.3* come in R0558.
- (c) No.

**Consiglio: (a).** L'hash che vede la scheda (immagine H) calcola ancora i digest, e il confronto sul PC è esaustivo sul percorso nuovo (nessuna linea): la differenza è solo un valore che nessuno legge.

---

**Cose che NON ti chiedo, perché non sono decisioni:** Paula sul core 3 (0,4 mila, non vale un core; ADR-0080 D8); la cadenza del drain audio/tastiera (R-SPOOKY-CATH-AUDIO è aperto: non si tocca l'audio alla cieca); il "glue" per passo (si dimensiona con Q2, e dopo che R0559 e R0561 hanno fuso, perché tutti toccano `am_machine.c`).

**Quello che non so.** Il costo vero della pulizia sulla scheda; i cicli per byte del digest; i byte per riga e i passi per riga di *Spooky Town*; se R0559-R0561 da soli bastano già a coprire i 3,6 mila (allora A e B sono margine e robustezza, non l'unica strada).

---

## Le sue risposte (2026-11-16, come ricevute)

> R0562: Q1 a; Q2 a; Q3 a

Lette contro le opzioni qui sopra: Q1 (a) A + B al Gate 1, C resta riga di registro (R-PRES-CORE3); Q2 (a) l'immagine di ricerca con lo strumento, un avvio di *Spooky Town* nella visita unica; Q3 (a) le condizioni proposte per A, nessuna riga della scheda oltre alla visita unica.
Il Gate 2 di B (su Opus, alla cieca) è una revisione del testo e gira subito; **il Gate 3 di B (il codice) parte solo dopo la lettura dello strumento**, e B si ritira se la pulizia misura sotto 2 mila cicli a riga (Q2, come scritto sopra).

*(2026-11-16, correzione della sessione: la frase qui sopra sul Gate 2 di B era una lettura della sessione, non sue parole, e anticipava l'ordine scritto nel documento di release (`R0562_Core0_HAL.md:58`: il Gate 2 di B dopo la lettura dello strumento). Il Gate 2 di B, tentativo 1, è girato comunque come revisione del solo testo ed è BLOCCATO (`gate2b_review_1.md`). **B è fermo fino alla lettura dello strumento**, come dice la sua Q2 a; la revisione 2 e il tentativo 2 si fanno solo se la pulizia misura almeno 2 mila cicli a riga. Deviazione registrata, non nascosta.)*


## La ratifica di A (2026-11-16, come ricevuta)

> R0562 A: ratifico

L'emendamento ad ADR-0066 (proposta A, revisione 3, Gate 2 PASS al tentativo 2) è ratificato. Gate 3 su Sonnet, con le prove della sua Q3 a.


## Domanda per lo strumento: ADR-0085 Emendamento A4 (2026-11-16, revisione dopo il Gate 2 dello strumento)

Il Gate 2 dello strumento è **PASSATO al secondo tentativo** (`gate2i_review_2.md`; il primo, `gate2i_review_1.md`, era bloccato perché la tua Q2 a autorizza la *misura* ("un'opzione di ricerca, spenta di default ... un avvio"), ma lo strumento fa quattro cose che per S1 (R0558) hai ratificato con un emendamento: estende ADR-0085 D8, legge il contatore di cicli sul core 0 (ADR-0057 D2.1), classifica una nuova opzione sotto ADR-0082 D1 / CD7, dichiara un pezzo di CMake come strato dei controlli congelati). Quindi **la corsa sulla scheda aspetta la tua ratifica di A4** (`adr_0085_a4_probe_draft.md`; il testo è `specs/core0_probe.md`, revisione 2).

**Cambiamenti rispetto a quello che avevi approvato in Q2.** (1) Usa il contatore di **cicli** `PMCCNTR` (non `CNTPCT`): esatto, nell'unità della regola (96.450 cicli a riga). (2) **Non misura più i digest** (la revisione 1 aveva due ganci in `src/machine`): non servono né alla decisione su B né alla tua ratifica di A, e toglierli lascia lo strumento **solo HAL** (nessun file di `src/machine`, `include/` o `reference/`), senza conflitto con A. L'effetto di A lo leggono le immagini impilate della visita. (3) La pulizia gira dentro il callback di riga (`bound`), non dentro quello di campo: corretto nel testo e nel lettore; la decisione sulla pulizia non cambia.

**Che cosa autorizza la tua ratifica (e nient'altro).** L'opzione `AMINDS_CORE0_PROBE`, spenta di default, con cinque rifiuti e il testimone ` core0-probe=on`; il pezzo di CMake come ottavo strato dei controlli congelati (`tests/r0542_frozen_view.py`, `tests/check_cores_default.sh` CD1 e CD7, e una riga in `mutate_default_flip.sh`). **Non** tocca B12, `check_component_observation.sh`, `src/machine`, l'immagine di serie (identica byte per byte: provato) né ADR-0084.

**Soglie che sono mie, non tue (A4.5): le ratifichi in blocco.** Tua resta una sola: la pulizia sotto 2.000 cicli a riga ritira B. Mie: la **mediana** delle finestre come statistica; finestre con `t >= 30 s` e **almeno 20**; una finestra con lo strumento oltre il **10 %** dei suoi cicli non conta per le altre colonne (ma la pulizia sì: **ripiego "solo pulizia"**, dichiarato prima della visita, decisione comunque tua); tiling entro il **2 %**; **CONTESTED** solo se la mediana è entro il 10 % di 2.000 *e* i quartili la scavalcano (altrimenti decide la mediana); una riga `[C0P]` rovinata annulla solo la sua finestra, più di **3** annullano la cattura; il totale del lavoro entro il **5 %** dell'`O_P` di S1 allo stesso `t`; UART attaccata in ritardo: tabella ma nessuna decisione.

**Opzioni.**
- **(a) Ratifico A4 come scritto:** l'opzione **non** è un termine di blocco del default dei core (l'immagine da misurare è quella di serie più lo strumento), classificata in CD7 con la sua ragione; soglie come sopra.
- **(b) Ratifico, ma l'opzione è il sedicesimo termine di blocco:** la ricetta deve scrivere a mano `-DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CUT=ON`; costa un cambio del testo fissato in CD1 (da 15 a 16 termini), righe nuove in CD2 e il ricalcolo del patch dichiarato di R0546.
- **(c) Non ratifico / cambio qualcosa** (dimmi che cosa: una soglia, il ripiego, l'opzione).

**Consiglio: (a).** È la strada più piccola; il pericolo che CD7 chiude (un'opzione che accende il default per sbaglio) qui non esiste, perché l'opzione è una foglia e serve `-DAMINDS_CORE0_PROBE=ON` esplicito; con (b) una ricetta sbagliata misura un'immagine diversa, che è proprio quello che lo strumento non deve fare.

**Quello che non so.** Il costo vero di un'`isb` sul A72 (non è nel repository: lo misura l'immagine, `in` e `full`); i passi per riga di *Spooky Town* (se sono tanti, N6 annulla le finestre e vale il ripiego); se l'immagine con lo strumento, che ha un layout di codice diverso, si comporta come quella di serie (R0546: il layout ha spostato un esito).


## La ratifica di A4 (2026-11-16, come ricevuta)

> R0562 A4: ratifico e R0561: ratifico; Q1 a; Q2 a; Q3 b; Q4 a

La prima parte, *"R0562 A4: ratifico"*, ratifica l'ADR-0085 Emendamento A4 come scritto (`adr_0085_a4_probe_draft.md`, revisione 2, Gate 2 dello strumento PASS al tentativo 2) con le soglie di A4.5 in blocco, cioè l'opzione (a) qui sopra: `AMINDS_CORE0_PROBE` non è un termine di blocco del default dei core, classificata in CD7. Le modifiche ai controlli congelati elencate in A4.4 sono autorizzate da questa ratifica e da niente altro. L'immagine con lo strumento (`kernel8-r0562-probe.img`, sha256 `24e1ccc9...`) può entrare nella visita impilata. La seconda parte riguarda R0561 ed è registrata nel suo ramo (`r0561-gate0`).
