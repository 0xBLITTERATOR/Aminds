# ADR-0072 Emendamento A2 (revisione 6): le domande ancora aperte, in italiano semplice

Modello in uso per questo documento: Sonnet (Sonnet 5.5). Stato: A2 resta PROPOSTO, non ratificato. Il testo da ratificare è `docs/adr_0072_a2.md` (revisione 6) con `specs/window_copy_r3.md` (revisione 6). La domanda già decisa da te (Q5, prezzo di `r`: opzione (a), "My choise is (a) keep 1/3 knowingly") è scritta nel testo; qui sotto restano solo le domande su cui devi ancora rispondere.

**Come leggere**: per ogni domanda c'è la mia raccomandazione e una spiegazione breve. Una risposta "come raccomandato" per tutte va benissimo.

---

**Q1. Allineare i buffer a 16 byte (D1), oppure usare l'allineamento a 8 byte come ripiego?**
Raccomandazione: **D1 (16 byte)**.
Perché: è solo una dichiarazione, non cambia il codice, e fa fare alla copia delle righe molte meno istruzioni (1.883 per riga contro 3.127 con i 8 byte). Costa pochi byte in più nelle strutture.

**Q2. Mettere i contatori della CPU (PMU) sulla riga di stato del Kickstart (D2)? Questo modifica due punti di un tuo ADR (ADR-0057, D2.2 e D6.0).**
Raccomandazione: **sì**.
Perché: senza questo strumento il prossimo test sulla scheda ripete quello di ieri: vediamo un numero (`ratio`) ma non sappiamo se a muoverlo è stata la copia o la disposizione casuale del codice. Costa circa 1.850 byte di immagine e un po' di testo in più sulla riga di stato; non cambia nulla del comportamento dell'Amiga emulato. Se ratifichi, annoto i due punti dell'ADR-0057.

**Q2b. Aggiungere anche il micro-test "copy bench" all'avvio, come previsione misurata?**
Raccomandazione: **no**.
Perché: è costruito e provato, ma i controlli strutturali già ratificati lo rifiutano (la parte HAL leggerebbe e scriverebbe i buffer del modello); ammetterlo vorrebbe dire modificare quattro regole che hai già approvato. La previsione a intervallo basta, ed è verificabile.

**Q3. Abbandonare la `memcpy` "non allineata a 8 byte" come prossimo rimedio?**
Raccomandazione: **sì**, cambiando la condizione di riapertura (R-MEMCPY-UNALIGNED).
Perché: è più lenta di D1 sui casi reali e due delle regole hardware di cui avrebbe bisogno non sono documentate nel repository. Se la vuoi comunque, devi prima procurare tu gli estratti del manuale Arm (DDI 0487).

**Q4. Allargare la finestra dichiarata a [256, 904) per risparmiare altre 527 istruzioni per riga?**
Raccomandazione: **no**.
Perché: il guadagno è sotto il rumore della disposizione del codice, e si allenterebbe una regola ratificata in A1 (le costanti che `fb_on_line` legge).

**Q5 (la parte che resta). La regola di superamento del prossimo test (spec r3, par. 6) è accettabile nel suo insieme?**
Raccomandazione: **sì**.
Cosa decidi qui: l'intervallo previsto (da 3,96 a 7,40 punti di `ratio`), cioè il minimo fisico di una CPU che esegue al massimo 3 istruzioni per ciclo più la tolleranza di 0,5 punti; il fatto che il "3" viene da un'informazione sul fetch e non da un dato ufficiale sul ritiro delle istruzioni; l'aggiustamento (se K ha eseguito meno istruzioni altrove, quel vantaggio viene tolto dal conto); e il nuovo test di chiusura di R-PRES-COPY (la sola copia, senza i vantaggi dovuti alla disposizione del codice, deve comunque arrivare al minimo meno la tolleranza).
Già deciso da te: prezzo di `r` a 1/3 di ciclo, in entrambi i casi. Rischio che hai accettato: se quelle istruzioni costano meno di 1/3, una scusa "dovuta a r" viene accettata (fino a circa 1,8 punti) e K si congela con il rilievo scritto, senza tornare al Gate 3. L'opzione (b) (prezzo a due livelli) resta registrata come alternativa.
Un limite dichiarato: se K ha meno salti sbagliati (mispredict), questo non viene sottratto dal conto; può nascondere al massimo 10 cicli per salto.

**Q6. Fare una nuova revisione cieca (Gate 2) su questa revisione 6, e un test sulla scheda con C, K, K-hash e, per chiudere R-PRES-COPY, anche R?**
Raccomandazione: **sì alla revisione**, perché il test di chiusura e la compensazione di `r` sono regole nuove che nessun revisore ha ancora visto; **sì alla parte R** se hai quattro minuti in più: senza R la riga R-PRES-COPY resta aperta e la release si congela con quel rilievo (onesto, ma la domanda originale resta senza risposta). La seconda clausola ratificata ("non più di un punto sotto `logs/r0528_P1.log`") resta com'è; dimmi se la vuoi togliere (sarebbe una modifica a un testo ratificato).

**Q7. Confermare che la parte con l'immagine "hash" (K-hash) è obbligatoria nel prossimo test?**
Raccomandazione: **sì, obbligatoria**.
Perché: D1 cambia la disposizione delle strutture sulla scheda, e questo confronto è l'unica prova che la scheda produce lo stesso stato della simulazione sul PC. Sono circa 5-6 minuti. La sera del 2026-10-08 era stata omessa per distrazione, non per scelta; se vuoi rinunciarvi, dillo esplicitamente.

---

**Frase di ratifica che puoi usare** (modifica le risposte che vuoi cambiare):

> ratifico A2 ad ADR-0072 (revisione 6): Q1 sì, Q2 sì, Q2b no, Q3 sì, Q4 no, Q5 sì (regola nel suo insieme), Q6 sì (revisione cieca e parte R), Q7 sì (hash obbligatorio)

Se invece non vuoi ratificare ancora, basta dire "prima la revisione cieca su A2 revisione 6": la lancio senza toccare altro.
