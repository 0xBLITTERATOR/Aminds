# R0579 — Gate 3: le domande G3-1 e G3-2 per Francesco

Versione finale del 2026-12-04. È la bozza `domanda_g3.txt` corretta dal controllo indipendente `question_check_g3.txt`, che ha esaminato 23 affermazioni: 15 vere, 8 imprecise, nessuna falsa e nessuna senza fonte. Le correzioni sono applicate tutte: il testo qui sotto è quello corretto del controllo, parola per parola.

**Premessa.** "R0579 ha finito il Gate 3 sul PC: la verifica completa e' passata (exit 0) sulla testa unita a R0578; un primo tentativo si era fermato in un lanciatore di prove di R0543, che non copiava la cartella di R0579, ed e' stato corretto. L'immagine della seduta, kernel8-r0579-f, e' pronta. Prima di dartela ci sono due punti in cui il lettore o il codice non possono seguire alla lettera la specifica che hai ratificato. Te li chiedo."

## G3-1, "Cambio disco"

"R0579: come deve trattare il lettore del log il rallentamento al cambio di dischetto? La specifica dice: se dopo 30 secondi la velocita' (ratio) scende sotto 100, la seduta si ferma. Ma ogni cambio di dischetto ferma la macchina per progetto, circa 0,7-0,8 secondi (ADR-0071, ADR-0086), e la riga di stato che chiude quei 5 secondi scende sotto 100: nel log vero della tua seduta di R0578 dice 87 e 86 (righe 246 e 310). La seduta di R0579 fa tre cambi: letta alla lettera, la regola fermerebbe ogni seduta, anche una buona."

- **a: "solo la riga del cambio (Recommended)"**: "Il lettore scrive la velocita' della sola riga che chiude un cambio di dischetto, senza giudicarla (quindi anche un valore molto basso passa); ogni altra riga sotto 100 resta STOP e una riga senza velocita' non e' mai scusata. La regola L (i primi due minuti, prima del menu) non cambia. E' gia' fatto e provato sul PC con il log vero."
- **b: "pavimento dalla fermata"**: "Il lettore accetta quella riga solo se la velocita' non e' sotto quella che la fermata stampata nel log per quel caricamento permette (nel log vero: 87 e 86 contro 86 e 84). Piu' severa; il lettore va rifatto e riprovato prima della seduta."

## G3-2, "Lista funzioni"

"R0579: accetti una funzione in piu' nella lista di quelle che cambiano? Sul quadro largo il pannello del menu resta centrato dalla formula di sempre e finisce a 72 colonne dal bordo sinistro (VA-7.2). La specifica indica la riga di codice, ma quella riga sta dentro am_fb_rpi4_panel_attach e la lista delle funzioni che possono cambiare (VA-10.3) non la nominava; la stessa specifica dice che una funzione fuori lista ferma il Gate 3. Il testo di quella funzione non e' cambiato: cambia solo il calcolo della posizione, che il compilatore copia dentro dalle funzioni d'aiuto."

- **a: "accetto l'aggiunta (Recommended)"**: "La funzione resta nella lista (gia' aggiunta, con una nota datata); la seduta si prepara subito."
- **b: "fermo R0579"**: "Niente seduta; rivediamo la lista e il motivo prima di andare avanti."

## Per informazione (nessuna risposta)

"Tra le prove vecchie aggiornate per nome, due toccano una regola: check_interlace_gating.sh conta 4 letture invece di 3, e test_dm_panel.c di R0564 salta le colonne 666-671 sul quadro da 672 colonne, dove ora disegna R0579. La scena 'OF' di State of the Art dura meno di un secondo: il foglio ti chiede una raffica di foto o un video."
