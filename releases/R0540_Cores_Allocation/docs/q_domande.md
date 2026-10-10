# R0540 - Domande per Francesco (in parole semplici)

Siamo all'inizio di *Components on Cores*: il momento in cui un pezzo della macchina (Denise, quella che disegna lo schermo) passa a girare su un secondo core, mentre il primo core continua a fare tutto il resto. Questo è il Gate 0 di R0540: ho solo letto, misurato sui dati che abbiamo già e scritto. Non ho toccato né il codice né la scheda. Qui sotto ci sono le 11 decisioni che spettano a te. Per ognuna: di cosa si tratta, cosa propongo, e una riga di risposta che puoi copiare.

Il documento completo, con i numeri e le fonti, è `R0540_Cores_Allocation.md` (domande) e `docs/gate0_research.md` (ricerca). Il controllo delle citazioni (`docs/sources/verify_quotes.sh`) dà "ALL QUOTATIONS PRESENT", 95 controlli.

**In una frase.** Propongo che R0540 non scriva codice: decide l'architettura (un nuovo ADR-0079), misura una volta sola quanto va il Reference (la macchina vecchia, congelata) sulla scheda, e chiude alcune righe in sospeso. Denise sul core 1 viene dopo, in R0541, con il "filo di sicurezza" (tripwire) che hai voluto.

---

## Q1 - Che cos'è R0540

**Di cosa si tratta.** Si può fare il passo piccolo (solo decisioni e una misura del Reference), oppure mettere tutto insieme.
**Propongo.** (a) ADR-0079 + una seduta tua sulla scheda per misurare il Reference. Nessuna modifica al codice. Denise sul core 1 diventa R0541.
**Perché.** Prima l'architettura, poi il codice. Il tripwire è un punto di stop: meglio fissare prima i numeri di confronto.
**Risposta suggerita:** *"Q1: a."*

## Q2 - Chi va su quale core

**Di cosa si tratta.** Dove mettere i pezzi.
**Propongo.** Core 1: Denise. Core 0: tutto il resto (68000, Copper, Blitter, audio, presentazione, tastiera, dischi). Core 2 e 3: fermi. Se poi i dati dicono che riportare le righe di Denise al core 0 costa troppo, il passo dopo è mettere la presentazione accanto a Denise.
**Perché.** Denise è il 36-44% del tempo di una riga sulla scheda. Tutto il resto, spostabile, vale meno del 5%. Il costo di sincronizzare i core è piccolo (80-120 cicli in più per ogni core aggiunto).
**Risposta suggerita:** *"Q2: sì."*

## Q3 - Le regole di base per far parlare i due core

**Di cosa si tratta.** Alcune regole che il nuovo ADR fisserebbe: nessun interrupt (il core 1 dorme e viene svegliato da una scrittura); il programma di Denise sul core 1 è scritto in C (finora i core secondari avevano solo assembler), con regole proprie; nell'immagine "hash" (quella che prova che la scheda calcola come il PC) si toglie il divieto di usare i core. C'è una coda di righe da disegnare, profonda 256. Se si riempie, ci sono tre scelte:
 (i) il core 0 aspetta un attimo all'inizio della riga successiva;
 (ii) la macchina si ferma con un errore;
 (iii) si cambia il formato dei record (lavoro grosso).
**Propongo.** (i). Il risultato dello schermo non cambia, cambia solo il tempo, e un programma legittimo non ferma mai la macchina. Questo però è una *tua lettura* del Manifest §17.3 ("nessuna attesa tra core dentro una riga"): io la leggo così, per l'ADR-0072 invece sarebbe (ii).
**Risposta suggerita:** *"Q3: (i)."* (oppure *"Q3: (ii)"* se preferisci che si fermi)

## Q4 - Il filo di sicurezza (tripwire): come lo misuriamo

**Di cosa si tratta.** Hai deciso che, quando Denise va sul core 1, in *Capricorn One* (t = 185-200 s) ogni riga deve stare in 96.450 cicli, altrimenti il milestone torna a te. Bisogna dire come si misura.
**Propongo.** Una sola immagine che alterna campi "seriali" (Denise sul core 0, come oggi: è il controllo) e campi "paralleli" (Denise sul core 1), secondo una tabella bilanciata di 16 campi. Si legge la media dei 5 secondi di ogni finestra t = 185, 190, 195, 200, su due avvii: ognuna deve essere ≤ 96.450. Si registrano anche mediana, 95° percentile e campo peggiore, e quanto costa il core 1 a scrivere in memoria. Se il 95° percentile supera il limite ma la media no, te lo segnalo, ma non è uno stop. Previsione scritta prima: 76-81 mila cicli, più 1-3 mila per riportare le righe.
**Perché.** Il confronto nello stesso programma cancella le differenze di layout (6,3%) e di temperatura. E la tabella tiene la macchina sotto il tempo reale, così il "freno" del governor non nasconde il numero.
**Risposta suggerita:** *"Q4: sì."* (o *"Q4: sì, ma lo stop è sul 95° percentile"*)

## Q5 - Lo strumento di profilo (E-LPROF)

**Di cosa si tratta.** Sono quattro righe che abbiamo messo nel codice della macchina solo per misurare. Dovevano sparire quando Denise lascia il core 0.
**Propongo.** (a) Cancellarle tutte in R0541. Le catture e lo strumento restano nella storia del repository.
**Alternative.** (b) togliere solo la parte di Denise; (c) tenerle fino alla fine del milestone.
**Risposta suggerita:** *"Q5: a."*

## Q6 - Misurare il Reference sulla scheda

**Di cosa si tratta.** Il numero che abbiamo ("ratio 95") viene da un'immagine vecchia, prima che il Reference esistesse come lo intendiamo oggi. `r0472-ref` non è il Reference.
**Propongo.** Costruisco io un'immagine del Reference (il commit `40be259d` più le due correzioni, e verifico che coincida con la cartella `reference/`). Tu fai sei avvii a freddo, nell'ordine R F F R R F, su *State of the Art*, *Capricorn One* e *Workbench 1.3*. Circa 40 minuti con i cambi di scheda. Io non giudico nulla: riporto i numeri.
**Risposta suggerita:** *"Q6: sì."*

## Q7 - Il "speedup contro il Reference" della Roadmap

**Di cosa si tratta.** Dove il Reference sta già a 100 o più (era 99-102 su *State of the Art*), il governor lo frena a 100: non si vede quanto sarebbe veloce. Lì lo speedup si può dire solo "almeno".
**Propongo.** (a) Per ora accettare "almeno" dove è frenato, senza una soglia numerica. Quando vedi i numeri, se vuoi, aggiungi una soglia minima (b), per esempio "nessuna fase più lenta del Reference dove il Reference è sotto 100".
**Risposta suggerita:** *"Q7: a."*

## Q8 - Cosa NON costruiamo in questo milestone

**Di cosa si tratta.** Il GIC (il controllore degli interrupt) e spostare tastiera/dischi su un altro core.
**Propongo.** Non costruirli. Nessuno dei primi spostamenti ha bisogno di un interrupt. R0510-B (il flip sincrono col video) può aspettare la presentazione su un core, che può controllare il contatore del tempo senza GIC. Le righe restano aperte con il loro innesco, e il nuovo ADR per la porta di input (R-IC-PORTCORE) non serve ora.
**Risposta suggerita:** *"Q8: sì."*

## Q9 - Prefetch e registri L2

**Di cosa si tratta.** (1) Sulla scheda i prefetch della cache L2 risultano ridotti (istruzioni: spento; dati: distanza 16 invece di 22). Rimetterli al valore normale è una scrittura a livello EL2 che potrebbe bloccare tutto se vietata. (2) I registri di configurazione L2 non sono leggibili dal nostro codice.
**Propongo.** (1) Lo teniamo come opzione ("facoltativa"): lo facciamo solo se il tripwire arriva vicino al limite (sopra circa 90 mila cicli) o se lo vuoi tu; prima servirebbe una piccola prova che scrive lo stesso valore e vede se si blocca. (2) La riga L2 diventa "solo se serve": il tripwire misura già il traffico L2 con i contatori.
**Risposta suggerita:** *"Q9: sì a tutte e due."*

## Q10 - Le righe del registro

**Di cosa si tratta.** La tabella con 23 righe aperte e cosa fare di ciascuna (sezione 14 della ricerca). Un punto da confermare: E-PRES-FULL "scade con Components on Cores" lo leggo come "entro la chiusura del milestone", non subito.
**Risposta suggerita:** *"Q10: sì."*

## Q11 - Quale modello

**Di cosa si tratta.** Gate 2 e 3 su Opus (il Gate 2 è una revisione cieca dell'architettura), Gate 0, 1, 4, 5 su Sonnet; oppure tutto su Sonnet con un solo Gate 2 cieco su Sonnet, come per R0538 e R0539.
**Propongo.** Opus per Gate 2 e 3: l'ADR decide un'architettura nuova (primo codice C su un core secondario, primi dati della macchina scritti da due core). Un errore qui arriva fino alla scheda.
**Risposta suggerita:** *"Q11: Opus per Gate 2-3."* (oppure *"Q11: tutto Sonnet"*)

---

**Risposta tutta insieme, se sei d'accordo con me su tutto:** *"R0540: Q1 a, Q2 sì, Q3 (i), Q4 sì, Q5 a, Q6 sì, Q7 a, Q8 sì, Q9 sì, Q10 sì, Q11 Opus."*
