# R0568: the freeze question (after the question check, `question_check_freeze.txt`)

## The Italian summary above the question

**R0568 (P3, l'enumerazione USB sul core 3): il Gate 4 si chiude con S2b PASS.**

- **S2b**: lo stesso log, riletto con la revisione 7 ratificata, senza una nuova seduta, dà S2 VERDICT PASS.
  - Il joystick è la catena {0738:2217, 0079:181C}: 57.801 rapporti, lo stacco a 119 s, il riattacco sulla presa 2.
  - La tastiera ha mandato 138 rapporti, il mouse 802, e la demo è andata come sempre.
  - Il FAIL letto con la revisione 6 resta nel verbale.
  - Il Gate 3 della revisione 7 ha cambiato il lettore, con 14 casi di prova nuovi e 12 mutanti nuovi (K102-K113), tutti uccisi. Il log di S2, riletto, dà lo stesso FAIL di prima.
- **L'unione con main** è provata su un ramo a parte. R0571 è già in main, quindi R0568 va dopo (ADR-0092 D13.3).
  - Ci sono 8 conflitti, tutti nei punti che le due release toccano insieme: liste, blocchi di CMake, la catena dei livelli. Sono risolti tenendo le voci di entrambe, prima quelle di R0571.
  - Fuori dall'unione, tutto nel registro della prova:
    - una toppa dichiarata di R0568 è ritagliata: le righe tolte e aggiunte sono le stesse, cambiano il contesto e i numeri di riga;
    - il livello di R0568 nella catena diventa il quindicesimo;
    - due controlli di struttura: quello di R0568 toglie prima le modifiche di R0571 e R0570, quello di R0567 la toppa di R0568. Nessuna asserzione è cambiata.
- **L'immagine di serie**, ricostruita dall'albero unito, è identica byte per byte a `kernel8-r0569-shipped.img`: sulla scheda non cambia niente. Anche l'immagine S2b ricostruita è identica a quella che hai provato.
- **Nessuna lettura della regola L e nessuna seduta** sono dovute a questa unione. La rilettura della regola L tocca a chi cambia il menu (R0572 e P4 di Native USB), non a R0568.
- **I controlli rapidi passano**, compresi i due controlli di struttura dopo la correzione, e la verifica completa li rilegge comunque. I mutanti: 103 su 106 uccisi, con 3 argomentati equivalenti; 43 su 43; 76 su 76.
- **Un difetto vecchio:** `mutate_smp_bar.sh` (R0536) fallisce, nello stesso modo anche su main oggi, e la verifica completa non lo esegue. La sua lista è rimasta indietro da R0562: mancano R0562 e R0564. Lo correggo subito dopo l'unione, con un commit a parte su main, registrato, perché R0572 dovrà aggiungervi la sua voce.
- **La verifica completa** è in corso sulla punta del ramo unito. È lo stesso contenuto che main avrà dopo l'unione, perché main avanza fino a quel commit. Ci vuole un'ora e mezza, forse un po' di più.

## The question

"R0568: congelo e unisco a main?"

- **"a: congela e unisci (Recommended)"**: "Se la verifica completa passa, main avanza fino al ramo unito. Poi ricontrollo l'immagine di serie, congelo R0568 e correggo mutate_smp_bar.sh a parte. Se la verifica fallisce due volte per la stessa causa non di tempo, mi fermo e torno da te. Dopo: R0572 (il menu a schede) dal suo Gate 3 su main."
- **"b: aspetta"**: "Non unisco. Dimmi cosa vuoi vedere prima."
