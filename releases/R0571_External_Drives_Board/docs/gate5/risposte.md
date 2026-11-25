# R0571 Gate 5: his answers, 2026-11-25

Put to him as AskUserQuestion selections after Gate 4 (11 of 11 PASS, `docs/gate4_record.md`) and after the question check (`docs/gate4/question_check.md`), whose corrected wording is what he saw. Before the questions he was told, as information (the checked wording): "Con DF0 vuoto, la Kickstart 1.3 (nel modello) riconosce DF1 all'accensione, al campo 104, ma poi non lo legge più: un dischetto messo in DF1 all'accensione resta inutilizzato finché non metti un dischetto in DF0. Hai scelto tu che si carichi comunque (C-3 a). Che la Kickstart 1.3 vera parta solo da DF0 non l'ho trovato scritto nel Manuale di riferimento dell'hardware (AHRM); il Manuale di riferimento delle librerie (RKRM) non l'ho controllato, e quindi non lo do per vero né per falso." (H2: information, no decision asked.)

## The freeze

**Question:** "R0571 (DF1-DF3 sulla scheda e /aminds/drives.txt, dietro un'opzione spenta di serie): il collaudo sul PC è passato, 11 righe su 11 (cinque test rieseguiti ora; le altre righe poggiano sulle registrazioni del Gate 3); nessuna seduta (P2 non ne prevede). L'immagine di serie non cambia: compilata senza l'opzione è identica byte per byte a kernel8-r0569-shipped.img. Al congelamento si toglie dalla verifica il test r0571_off_view, che confronta con una base fissa (f7e2a83e) e dopo l'unione non avrebbe più senso (R0570 fece lo stesso con il suo r0570_hunks). Entra in main prima di R0568: l'ADR-0092 che hai ratificato (D13.3) prevede che, se R0571 è pronto per primo, l'ordine si inverta e R0568 si riallinei. Congelo e unisco?"

**Options:**
- "a: congela e unisci (Recommended)": "R0571 entra in main; l'immagine consegnata resta kernel8-r0569-shipped.img; nessun avvio. Il Gate 3 di P3 (R0572) potrà partire quando anche R0568 sarà in main (R0572 aspetta entrambi)."
- "b: aspetta": "Resta sul suo ramo; dimmi cosa vuoi vedere prima."

**His answer:** **"a: congela e unisci (Recommended)"**

## H1, the DF0 write-backs

**Question:** "Dopo aver caricato un dischetto in DF1 (provato sul PC; DF2 e DF3 usano lo stesso meccanismo), le funzioni che riscrivono sulla SD l'intero dischetto di DF0 si rifiutano e non scrivono niente (verificato sul file di DF1). Sulla scheda non vengono mai chiamate (le usano solo i test sul PC). Le lasciamo così?"

**Options:**
- "a: sì, il rifiuto resta (Recommended)": "Nessun codice in più. Se un giorno serviranno, si rivedranno con una loro modifica."
- "b: renderle usabili": "DF0 tiene un suo percorso separato. Costo: un campo in più rispetto al testo ratificato (ADR-0092 D4.1), quindi, a mio parere, una modifica da ratificare."

**His answer:** **"a: sì, il rifiuto resta (Recommended)"**
