R0576 - Gate 4 (seduta S4, 2026-12-01): le risposte di Francesco, testuali
==========================================================================

Log: logs/r0576_s4_f.log (sha256 a9ec5250bbdc87cca3083eeba0ae11927f8b87d49518f8f8db5df7a5c3afd377), immagine kernel8-r0576-f (sha256 08a70c44...).

Il suo primo messaggio, testuale:
  q1	Il joystick era collegato prima di accendere? SI
  q2	Il puntatore segue la mano in tutte e quattro le direzioni? SI
  q3	Il tasto sinistro seleziona un'icona? SI
  q4	Il tasto destro apre la barra dei menu? SI
  q5	Il gioco del joystick è partito? SI
  q6	Il Competition Pro muove e spara? SI
  q7	Scrivendo sulla tastiera con una direzione tenuta, la direzione non cambia? NO
  q8	Dopo aver staccato il Competition Pro non resta nessuna direzione premuta? SI
  q9	Dopo aver ricollegato il ricevitore, la tastiera funziona? SI

Lettura con queste risposte (docs/gate4/reading_s4_first.txt): S4 VERDICT FAIL (ANSWER-PRESA: q7 no); ogni regola del log sana.
Il coordinatore gli ha detto il verdetto (S4 VERDICT FAIL per la sola q7, ogni regola del log sana) e gli ha chiesto che cosa aveva visto (fermo, altra direzione, pausa, tasti premuti)
prima di proporre qualunque cosa. Quindi la correzione e' arrivata DOPO che aveva letto il FAIL (correzione 2026-12-01: lo dico qui in chiaro, il controllo della domanda di Gate 5 lo aveva letto al contrario).

La sua risposta, testuale:
  "ho sbagliato a scrivere, la direzione non è cambiata"

Quindi q7 = si (la domanda era in forma negativa: "la direzione non cambia?"). Lettura con q7 si (docs/gate4/reading_s4.txt): S4 VERDICT PASS, uscita 0.
Il log e' coerente con la sua correzione: nessuna interfaccia del ricevitore e' mai stata guidata come joystick (px drv=0, notjoy=4, pd other=4), che e' la presa di controllo che q7 sorvegliava;
il passo d e' visibile (circa 80 pressioni di tasto a t=1160-1175 s del terzo tratto) senza nessun segno nel log.
Nota per le sedute future: le domande in forma negativa invitano a questo errore; le prossime le scrivo in forma positiva ("la direzione resta la stessa?").
