R0576 - Gate 5: la domanda di congelamento, come posta (dopo il controllo di una sessione nuova: question_check.md)

"R0576 (gli altri joystick USB standard): la seduta S4 e' PASS. Le tue nove risposte sono si'. La q7 l'avevi scritta 'NO'; ti ho detto che il lettore dava FAIL solo per quella risposta e
ti ho chiesto che cosa avevi visto; hai risposto 'ho sbagliato a scrivere, la direzione non è cambiata'. Il log e' d'accordo con te: le interfacce del ricevitore non sono mai state usate come
joystick (che e' proprio quello che la q7 sorvegliava). Le prossime domande le scrivo in forma positiva.
Dal log: il Competition Pro riconosciuto per nome a ogni collegamento (due volte); le due interfacce del ricevitore lette quattro volte e giudicate 'non joystick' come aveva previsto il PC;
il controllo del tempo (regola L) regge (14 finestre fino al menu, nessuna oltre -5.000 us); nessun pacchetto perso; la lettura delle carte d'identita' dura al massimo 7 us; il rischio del
lettore 'torn' ora e' una regola che boccia, e nel tuo log le righe 'torn' sono 0 su 332.
Il lettore e' stato corretto PRIMA della seduta, con due revisioni cieche e le loro correzioni (senza l'attesa di due minuti un avvio fatto bene sarebbe stato annullato, NON VALE);
dopo aver visto il log non e' cambiato niente. Il verify completo su un clone pulito (commit eaab75af): 36.112 PASS, nessun FAIL vero; dopo quel commit sono cambiati solo il lettore,
i suoi test e i documenti (il codice della scheda identico), e i test del lettore passano.
Che cosa resta aperto (la tua D1 b): sulla scheda nessun pad diverso dal Competition Pro; 'tutti i joystick standard' e' provato sul PC (R-USB-PAD-REAL); e non e' escluso che un pad
sconosciuto, interrogato per la sua carta d'identita', cambi identita' come aveva fatto il Competition Pro (R-USB-PAD-IDENT). Se la prova sul PC basta, o se vuoi una seduta con un altro
pad, lo decidi tu alla chiusura della milestone.
Congelo e unisco a main? L'immagine di serie non cambia (resta kernel8-r0575-shipped: tastiera, mouse e joystick USB restano spenti dietro le loro opzioni fino a P6); il rientro resta
kernel8-r0572-shipped. Dopo l'unione il prossimo passo e' P6: l'immagine di serie passa all'USB."
- "a: congela e unisci (Recommended)": R0576 congelata e unita a main (nessun push); poi P6.
- "b: non ancora": dimmi che cosa vuoi vedere prima (per esempio una seduta con un altro pad).
