# ADR-0072 Emendamento A2 (revisione 7): le domande ancora aperte, in italiano semplice

Modello in uso per questo documento: Sonnet (Sonnet 5.5). Stato: A2 resta PROPOSTO, non ratificato. Il testo da ratificare è `docs/adr_0072_a2.md` (revisione 7) con `specs/window_copy_r3.md` (revisione 7). Non è prevista un'altra revisione cieca: la revisione 7 è il testo che ratifichi direttamente, come A1, che fu ratificato dopo aver applicato le condizioni di un "passa con condizioni". La domanda già decisa da te (Q5, prezzo di `r`: opzione (a), "My choise is (a) keep 1/3 knowingly") è scritta nel testo; qui sotto restano le domande su cui devi ancora rispondere.

**Come leggere**: per ogni domanda c'è la mia raccomandazione e una spiegazione. Le raccomandazioni sono mie; la risposta a ciascuna domanda è tua.

---

**Q1. Allineare i buffer a 16 byte (D1), oppure usare l'allineamento a 8 byte come ripiego?**
Raccomandazione: **D1 (16 byte)**.
Perché: è solo una dichiarazione, non cambia il codice, e fa fare alla copia delle righe molte meno istruzioni (1.883 per riga contro 3.127 con gli 8 byte e circa 3.700 con la `memcpy` non allineata). Sposta la dimensione di `am_machine_t` di 24 byte e quella del registro di 4.096 byte, quindi cambiano tre "pin" di dimensione (c'è il precedente) e si corregge il lettore del controllo di struttura. Se preferisci nessun cambio di dimensione, gli 8 byte sono la stessa idea con 1,65 volte le istruzioni.

**Q2. Mettere i contatori della CPU (PMU) sulla riga di stato del Kickstart (D2)? Questo modifica due punti di un tuo ADR (ADR-0057).**
Cosa cambia, esattamente:
1. **ADR-0057 D2.2** diceva che la lettura dei contatori (per non perdere un overflow) si fa ai venti confini di riga, "fuori dal ciclo di passi del modello". D2 aggiunge una lettura **a ogni confine di riga del ciclo di passi del Kickstart** (circa 15.600 volte per secondo di macchina). Resta fuori da `am_machine_step` e da `src/machine`; l'intervallo tra due letture è circa 17 ms contro un limite di 0,95 s. L'alternativa, un timer a interruzione, è scartata perché sarebbe meccanismo nuovo.
2. **ADR-0057 D6.0** faceva della stampa di un blocco `[PMU]` su ogni immagine una convenzione di Platform Output. D2 aggiunge un campo ` pmu:` **su ogni riga di stato del Kickstart, di ogni immagine che contiene lo stadio Kickstart** (bench, hash, scrittura-e-riavvio, Kickstart spedita). Oggi D6.0 non è rispettata dalle immagini senza stadi di bring-up (dal R0497); questo campo la soddisfa.

Raccomandazione: **sì**.
Perché: senza questo strumento il prossimo test sulla scheda ripete quello di ieri: vediamo un numero (`ratio`) ma non sappiamo se a muoverlo è stata la copia o la disposizione casuale del codice. Costa circa 1.850 byte di immagine (D1 ne risparmia 2.060), una funzione nuova nella parte HAL e circa 107 caratteri in più su ogni riga di stato; cambia la disposizione del codice, quindi il controllo viene ricostruito. Non cambia nulla del comportamento dell'Amiga emulato. Non è stato provato sulla scheda in questo stadio (R0460 ha provato le stesse funzioni in altri stadi). Se ratifichi, annoto i due punti dell'ADR-0057 e le specifiche di R0460.

**Q2b. Aggiungere anche il micro-test "copy bench" all'avvio, come previsione misurata?**
Raccomandazione: **no**.
Perché: è costruito e provato, ma i controlli strutturali già ratificati lo rifiutano (la parte HAL leggerebbe e scriverebbe i buffer del modello); ammetterlo vorrebbe dire modificare quattro regole che hai già approvato (ADR-0072 D9/D10, ADR-0067 A1, ADR-0072 A1.D4), e le sue chiamate cambierebbero quale codice `memcpy` esegue il modello. La previsione a intervallo basta, ed è verificabile.

**Q3. Abbandonare la `memcpy` "non allineata a 8 byte" come prossimo rimedio?**
Raccomandazione: **sì**, cambiando la condizione di riapertura (R-MEMCPY-UNALIGNED).
Perché: è più lenta di D1 sui casi reali e due delle regole hardware di cui avrebbe bisogno non sono documentate nel repository (la terza, quella con la MMU spenta, sì). Se la vuoi comunque, devi prima procurare tu gli estratti del manuale Arm (DDI 0487).

**Q4. Allargare la finestra dichiarata a [256, 904) per risparmiare altre 527 istruzioni per riga?**
Raccomandazione: **no**.
Perché: il guadagno è sotto il rumore della disposizione del codice, e si allenterebbe una regola ratificata in A1 (le costanti che `fb_on_line` legge).

**Q5. La regola di superamento del prossimo test (spec r3, par. 6) è accettabile nel suo insieme?**
Raccomandazione: **sì**.

*Cosa decidi qui.*
- **L'intervallo previsto, con i suoi due estremi.** Il minimo fisico è 4,46 punti di `ratio`: una CPU che esegue al massimo 3 istruzioni per ciclo non può risparmiare meno cicli di (istruzioni tolte ÷ 3). Il valore centrale è 6,90 punti: le istruzioni tolte girerebbero alla velocità media misurata sul kernel di controllo (circa 2,0 istruzioni per ciclo; l'estremo alto dipende da questo dato). La regola accetta da **3,96 a 7,40 punti**: dal minimo meno 0,5 al centro più 0,5. Il bordo basso è verificato in cicli e comincia a segnare una mancanza a 3,91 (differenza trascurabile, dichiarata). I numeri sono quelli di un esempio (`ratio` 75, IPC 2,0): la scheda dirà se sono giusti.
- **Due punti deboli dichiarati.** Il "3" viene da un'informazione sul fetch (le istruzioni consegnate al decodificatore), non da un dato ufficiale sul ritiro delle istruzioni; e la tolleranza di 0,5 punti è ricavata da una sola coppia di prove del controllo, senza lo strumento: è una stima, un campione sottile. Sta a te dire se 0,5 va bene.
- **Come si giudica un guadagno.** Non lo si confronta più solo con l'intervallo. La regola calcola il "divario proprio della copia": di quanti cicli K impiega più di quanto la sola copia avrebbe dovuto dare, dopo aver restituito ciò che K ha risparmiato per altre vie, cioè meno salti sbagliati (*mispredict*), contati a 10 e a 20 cicli ciascuno, e meno istruzioni altrove, a 1/3 di ciclo l'una. Se quel divario supera la tolleranza (6,67 × 10⁷ cicli) è una **mancanza**, anche se il guadagno è dentro l'intervallo. Una mancanza è **attribuita** alla disposizione casuale del codice solo se il conto dei salti sbagliati e delle istruzioni in più di K (a 10 cicli per salto e 1/3 per istruzione) copre tutto il divario calcolato con la restituzione più alta (20 cicli per salto); è **indeterminata** (si torna al Gate 3, salvo tua decisione) se lo copre solo il conto più alto contro il divario più basso; altrimenti non è attribuita. La regola di R0460 chiedeva di coprire metà del divario; questa chiede tutto. Un guadagno sopra l'intervallo viene segnalato come "aiutato dalla disposizione" con un conto dello stesso tipo.
- **Quando R-PRES-COPY si chiude.** Solo se il divario calcolato con 20 cicli per salto è dentro la tolleranza (cioè la sola copia, senza i vantaggi dovuti alla disposizione del codice, raggiunge comunque il minimo meno la tolleranza), la parte R è stata eseguita (Q6) e il resto vale.
- **Che cosa garantisce la regola.** Ai prezzi dichiarati (un salto sbagliato costa da 10 a 20 cicli; un'istruzione `r` costa 1/3 di ciclo) una copia che non ha raggiunto il suo minimo non viene mai "attribuita", e R-PRES-COPY si chiude solo se la sola copia l'ha raggiunto. Fuori da questi prezzi la regola sbaglia: sono i quattro punti qui sotto.

*Già deciso da te:* prezzo di `r` a 1/3 di ciclo, in entrambi i casi. *Che cosa hai accettato, con le dimensioni, e che cosa aggiunge la revisione 7:*
1. **Se un'istruzione `r` costa meno di 1/3** (fino a niente), una scusa "dovuta a `r`" viene accettata, ai bordi consentiti, fino a circa 2,33 × 10⁸ cicli (circa 1,8 punti), e K si congela con il rilievo scritto, senza tornare al Gate 3 e senza una tua decisione. È lo scambio: meno ritorni al Gate 3.
2. **Se costa più di 1/3** (verso 0,5, la media del controllo, o oltre), un guadagno dovuto a meno istruzioni è sottostimato e **R-PRES-COPY è protetta solo fino al prezzo, non del tutto** (la revisione 6 ti diceva che il test di chiusura la proteggeva: non è così). Il residuo è (costo − 1/3) × le istruzioni risparmiate. Esempio del revisore: la sola copia vale 3,17 punti (1,29 sotto il minimo), K esegue 0,6 × 10⁹ istruzioni in meno a 0,5 cicli l'una, il guadagno totale è 5,69 punti, dentro l'intervallo; il test di chiusura è soddisfatto per un soffio (1,05 × 10⁷ cicli) e **R-PRES-COPY si chiude**. Al bordo consentito (0,7 × 10⁹ istruzioni a 0,5 cicli) il residuo è circa 0,9 punti. È la direzione già da te accettata con (a), vista nel test di chiusura: l'ho scritta, non l'ho cambiata, perché il prezzo è tuo. Vedi Q5b.
3. **Salti sbagliati.** La revisione 6 non sottraeva i salti sbagliati risparmiati da K e lo dichiarava come limite. Il revisore ha mostrato che poteva nascondere fino a 20 cicli per salto (non 10), senza un tetto nella regola, e far "attribuire" una copia che non aveva risparmiato nulla. La revisione 7 li sottrae (a 10 e a 20 cicli), come consigliato. Resta che i 10-20 cicli per salto sono un intervallo dichiarato in anticipo (R0460), non misurato.
4. **Uno scarto dalla tua lista registrata.** Nella tua decisione era scritto che R-PRES-COPY "resta aperta … ogni volta che `r` > 0 è nominato (C1 del tentativo 4)". Il test di chiusura sostituisce quella clausola (dalla revisione 6): un `r` > 0 nominato non tiene più aperta la riga se la sola copia raggiunge comunque il minimo (esempio: guadagno 9 punti, `r` = +0,3 × 10⁹, margine 4,76 × 10⁸ cicli), e il test prende anche casi che C1 non prendeva. Se vuoi C1 com'era, dillo: il testo di chiusura aggiunge "e nessun `r` > 0 nominato".

L'opzione (b) (prezzo a due livelli: una scusa dovuta a `r` diventa "indeterminata" e torna al Gate 3) resta registrata come alternativa; il suo costo è un possibile ritorno al Gate 3 a torto. Raccomandazione sulla regola: **sì**, perché senza di essa un terzo colpo di fortuna del codice potrebbe rimandare di nuovo la release per una causa fuori dalla regola, e con essa un divario è scusato solo fino ai conti in cicli, con l'esposizione qui sopra dichiarata.

**Q5b. Nel solo test di chiusura di R-PRES-COPY, contare le istruzioni risparmiate (`r` positivo) a 1/IPC (circa 0,5 cicli, il costo medio di un'istruzione sul controllo) invece che a 1/3?**
Raccomandazione: **sì**.
Perché: con 1/3 il test può chiudere R-PRES-COPY anche se la sola copia è ben sotto il suo minimo (l'esempio di Q5, punto 2). Con 1/IPC lo stesso esempio fallisce di 8,95 × 10⁷ cicli e la riga resta aperta. Cambia **solo** se R-PRES-COPY si chiude: non cambia se K si congela, né la verifica della mancanza, né l'attribuzione, né la tua opzione (a) lì. Costo: un guadagno con `r` positivo chiude la riga meno spesso (possibile "aperta" a torto), e la prova che un guadagno non segnalato passa sempre il test regge solo fino a `r` × (1/IPC − 1/3), al massimo 1,17 × 10⁸ cicli.

**Q6. Fare la parte R del test (con C, K, K-hash e, per chiudere R-PRES-COPY, anche R), tenendo la seconda clausola di chiusura già ratificata?**
La revisione cieca che questa domanda chiedeva prima è fatta: i tentativi da 1 a 6 sono registrati. La revisione 7 non ha avuto un'altra revisione cieca e non è prevista: è il testo che ratifichi direttamente. Le regole nuove della revisione 7 (la sottrazione dei salti sbagliati in ogni ramo, Q5b) sono scritte da me e controllate con uno script, non da un revisore; se vuoi un settimo tentativo, dillo.
Raccomandazione sulla **parte R**: **sì**, se hai circa tre minuti in più di prova (più il cambio del kernel): senza R la riga R-PRES-COPY resta aperta e la release si congela con quel rilievo (onesto, ma la domanda originale resta senza risposta).
**Seconda clausola** ("non più di un punto sotto `logs/r0528_P1.log`"): resta com'è, come seconda condizione. Legge la serie di quel file dalla riga 180 in poi: `r0530-bench` su *State of the Art*, con `t=` contato da un reset caldo Ctrl-Amiga-Amiga, quindi un controllo non uguale. Raccomandazione: tenerla; dimmi se vuoi toglierla (sarebbe una modifica a un testo ratificato).

**Q7. Confermare che la parte con l'immagine "hash" (K-hash) è obbligatoria nel prossimo test?**
Raccomandazione: **sì, obbligatoria**.
Perché: D1 cambia la disposizione delle strutture sulla scheda, e questo confronto è l'unica prova che la scheda produce lo stesso stato della simulazione sul PC. Sono circa 5-6 minuti: cambio del kernel e due minuti senza toccare nulla, poi lancio `board_compare`. Il foglio di istruzioni che ho scritto io (l'orchestratore) per il test dell'8 ottobre 2026 ha lasciato fuori questa parte **per omissione, non per una decisione**; se vuoi rinunciarvi, dillo esplicitamente.

---

**Frase di ratifica che puoi usare** (modifica le risposte che vuoi cambiare):

> ratifico A2 ad ADR-0072 (revisione 7): Q1 sì, Q2 sì, Q2b no, Q3 sì, Q4 no, Q5 sì (regola nel suo insieme, compresi lo scarto da C1 e il residuo del punto 2), Q5b sì, Q6 sì (parte R e seconda clausola tenuta), Q7 sì (hash obbligatorio)

Se invece non vuoi ratificare ancora, basta dire "prima una settima revisione cieca su A2 revisione 7": la lancio senza toccare altro.
