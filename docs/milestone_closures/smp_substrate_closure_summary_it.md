# SMP Substrate: proposta di chiusura (riassunto per Francesco)

2026-10-10. È una **proposta**: non cambia nulla finché non decidi tu. Il dettaglio
(ogni promessa, ogni riga del registro, le correzioni fatte, l'elenco esatto di cosa si
modifica quando chiudi) è nella sezione "Closure audit (prepared 2026-10-10)" in fondo a
`SMP_SUBSTRATE_MILESTONE_STATE.md`.

## Cosa ha dato il milestone

- Liberati i core 1-3 della scheda: partono dal firmware in 5-6 microsecondi, ognuno con il suo stack e le sue tabelle di eccezioni (R0534-R0535).
- Misurato quanto costa far parlare due core: circa 0,3 microsecondi per un "avanti e indietro" (R0536), e quanto lavora Denise sulla scheda: 36-44 % della riga (R0537).
- Il numero che decideva: **il parallelo conviene** (1,65 contro una soglia di 1,31 sulla fase più pesante). Tu hai deciso **"Go per SMP Substrate"** (R0538). È un numero calcolato, non misurato su una macchina parallela vera: per questo il milestone successivo parte con la tua **tagliola** (*tripwire*).
- Core liberati e FPU/SIMD attivi su tutti i core, **già nell'immagine normale**: la prova sulla scheda (S F F S) è in fascia 1, cioè nessun costo visibile (R0539).
- Manca una cosa promessa dalla Roadmap: l'interrupt controller (GIC), che hai rinviato tu. Nessuna riga aperta blocca la chiusura.

## Cosa propongo, riga per riga (un rigo per gruppo)

**Chiuse (con prova):**
- **R-FLIP-STALEDIR** (cartella di compilazione vecchia che tiene l'opzione spenta): la seduta è passata con cartelle nuove; resta la regola "cartella nuova" nel foglio di istruzioni.
- **R-BAR-PAULA** (la lista di Paula letta a capacità piena): l'hai già decisa tu ("A-Q2 no"); la chiudo come decisa.
- 28 righe erano già chiuse dai rilasci (R0534-R0539); le elenco solo per memoria.

**Passano a *Components on Cores* (79 righe + 1 nuova), ognuna col suo proprietario e il suo trigger:**
- **La tagliola (R-GNG-TRIPWIRE)** è la prima riga: al primo rilascio che mette Denise su un core, la fase più pesante di *Capricorn One* deve stare sotto 96.450 cicli per riga, con controllo nella stessa immagine; se no, **il milestone torna da te**.
- Le righe dello strumento di profilo (E-LPROF e R-LPROF-*, 9), quelle del barrier ancora aperte (4), quelle della sostanza SMP (stack, mappa della memoria, interruzioni asincrone, L2, firmware: 7), le tre righe del flip (R-FLIP-DECL, -SCAN, -L1D), R-ENGPROF-STALE, R-TEST-WS, R-DEBUG-DENISE-MEMCMP.
- Le 49 righe che *Independent Components* aveva messo qui (quasi tutte "cose che cambiano solo con i componenti su core diversi"): passano com'erano.
- **G-GIC (riga nuova):** il GIC non l'abbiamo costruito, lo decide *Components on Cores* al suo Gate 0.

**Va al registro residuo del Reference:** **R-PIN-STALE** (la compilazione `-DAMINDS_LAYOUT=pin` non si collega): è una riga della politica di layout (ADR-0057), dove sta già R-LAYOUT-LOTTERY. R-LAYOUT-LOTTERY era già là: la tolgo dall'elenco perché era un doppione.

**Restano tue (10 righe, nessuna è scattata):** R0510, R-PT8, R-BL-IDLE, R-0023-I5, R-0023-TIMING, C-SW1, R-SW-LOSS, R-0061-VISIBLE, R-0061-HIST, R-UART-RX-DAMAGE.

Ho anche corretto nei file cinque piccole cose vecchie (per esempio: la riga R-SMP-FLIP diceva "da fondere in main da parte sua", ma main è già uguale al ramo). Elenco nell'audit, "Inconsistencies found".

## Le domande, solo tue

**Q1. Il firmware sulla scheda (V5 di R0539).** Prima della seduta del flip non hai detto se il firmware era lo stesso delle ultime volte (`start4.elf` del 18/06/2026, nessun `armstub*.bin`). Dai log non si legge. Il risultato (fascia 1) regge comunque, perché tutte e quattro le prove sono sulla stessa scheda; ma la regola chiedeva una tua frase. *Spiegazione:* se il firmware è cambiato, scatta una riga di controllo sul firmware (R-PROBE-FWREV) e bisogna rifare la sonda; non cambia la fascia. **Domanda:** il firmware era rimasto quello dell'ultima volta?

**Q2. Il GIC: chiudiamo senza?** La Roadmap elenca "il controller delle interruzioni" tra le cose di SMP Substrate. Tu, alla domanda Q9 di R0539, hai detto no a costruirlo adesso. Il GIC serve solo quando qualcuno vuole ricevere interruzioni su un core, o per dare un timer a R0510-B (la presentazione sincronizzata al vblank). Propongo di chiudere senza GIC e di aprire la riga G-GIC in *Components on Cores*; la Roadmap non la tocco (è tua), ne parliamo alla sua prossima revisione. **Domanda:** va bene chiudere così? E vuoi che prima o poi annotiamo la Roadmap?

**Q3. Le proposte in blocco.** Chiusure (R-FLIP-STALEDIR, R-BAR-PAULA), passaggio di 79 righe a *Components on Cores*, R-PIN-STALE al registro residuo del Reference, R-LAYOUT-LOTTERY tolta dal doppione. **Domanda:** le accetti tutte, o ne sposti qualcuna?

**Q4. Due strumenti "da tenere o da togliere".** (a) **R-PROBE-FRAGMENT**: il codice della sonda dei registri (R0534) è spento di default in `boot.S`; serve per riconfrontare il firmware se cambia. (b) **R-FLIP-DECL**: il meccanismo che fissa i pezzi di codice dichiarati del flip. Entrambi dicevano "decide l'audit di chiusura". Cancellarli richiede un rilascio di codice. Propongo di **tenerli**, spenti, con trigger "il primo rilascio che dovrebbe modificarli". **Domanda:** li teniamo?

**Q5. La misura dei prefetch (R-SMP-PREFETCH).** Al Gate 0 di R0533 hai detto "misurare prima": il firmware azzera le distanze di prefetch della L2, e rimetterle potrebbe dare un po' di velocità. Nessun rilascio l'ha misurato (non serviva per la correttezza) e il proprietario indicato non esiste più. È una questione di prestazioni, la terza nella tua scala di priorità. **Domanda:** vuoi che sia un rilascio facoltativo di *Components on Cores* (confronto in una sola immagine), oppure la lasciamo in vista senza programmarla?

**Q6. R-UART-RX-DAMAGE (byte persi sulle catture lunghe).** A R0537 *Capricorn One* ha superato i 3,5-4 minuti senza perdere nulla; non riprodotto, non chiuso. L'adattatore e le sedute sono tuoi. **Domanda:** la lasciamo aperta tua, con la regola "catture lunghe solo se necessario"?

**Q7. Il ramo `r0539-gate3`.** È identico a `main` (stesso commit, sia in locale sia su origin). **Domanda:** lo cancello (locale e remoto), o lo lasci?

## La frase di chiusura

Se sei d'accordo con tutto, puoi dire, come per *Independent Components*:

> **"Chiudo SMP Substrate. Accetto le proposte: le righe passano a Components on Cores come da audit, R-PIN-STALE al registro residuo del Reference, R-FLIP-STALEDIR e R-BAR-PAULA chiuse. Il GIC resta fuori e va a Components on Cores. Il firmware era [lo stesso / cambiato: …]."**

(Aggiungi eccezioni se vuoi: per esempio "R-PROBE-FRAGMENT lo cancelliamo", "il confronto dei prefetch lo programmiamo", "cancella il ramo r0539-gate3". Sulle risposte che non dai, applico la proposta.)

Dopo le tue parole: il file di stato di SMP Substrate diventa storia chiusa, si apre il file di *Components on Cores* a Gate 0 (prossimo rilascio R0540), si aggiorna `CLAUDE.md`. L'elenco esatto è al punto 5 dell'audit. Il Reference e la Roadmap non vengono toccati.
