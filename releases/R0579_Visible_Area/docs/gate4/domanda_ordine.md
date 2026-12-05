# R0579 — Gate 4: la domanda G4-1 (l'ordine dei dischi)

Versione finale del 2026-12-04. Corregge la bozza `domanda_ordine.txt` con il controllo indipendente `question_check_ordine.txt`: 15 affermazioni, 12 vere, 3 imprecise, 0 false e 0 senza fonte. Il controllo ha corretto le tre imprecisioni e aggiunto il contesto che mancava. Qui sotto c'è il suo testo corretto, parola per parola.

**Domanda ("Ordine dischi"):** "R0579: i due lettori dicono NON VALIDO (causa ORDINE), ma il log e' buono. Dopo la scelta nel menu il drive resta vuoto 2 secondi (100 campi, ADR-0071) e solo dopo il log scrive 'inserted'. Al Workbench e a State of the Art hai premuto Ctrl-Amiga-Amiga dentro quei 2 secondi, quindi il riavvio e' venuto prima di 'inserted'; a Capricorn One dopo. Il foglio diceva che il lettore vuole 'inserted' prima del riavvio, ma non ti diceva di aspettare. Non c'e' rischio di dischetto sbagliato: il vecchio esce subito e il riavvio non lo rimette (ADR-0071 D7). Le foto mostrano i tre titoli partiti. Se il lettore accetta 'inserted' prima o dopo il riavvio, tutti e due dicono PASSA: 784 colonne, 5 buffer, regola L in 35 finestre fino a t=175, nessun guasto, le tue risposte come servono. Il ratio 84 a t=95 e' il cambio di Capricorn (fermata 0,95 s) e rientra anche nella regola piu' severa."

**Opzioni:**

- **a: "Correggi il lettore (Recommended)"** — "Il lettore accetta 'inserted' prima o dopo il riavvio (resta obbligatorio 'loaded' prima), scritto come scostamento accanto a D-16; lo cambio dopo aver visto il log, e lo dico. Rendo uguali i due lettori, provo sul PC i guasti di ordine che restano e rileggo il log: se dice PASSA ti propongo il congelamento."
- **b: "Rifai la seduta"** — "Un avvio uguale, circa venti minuti, con una riga in piu' nel foglio: dopo la chiusura del menu aspetta 3 secondi prima di Ctrl-Amiga-Amiga. I lettori restano come sono."
