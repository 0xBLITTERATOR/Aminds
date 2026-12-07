# R0582 — Gate 0: le domande per Francesco (versione finale, 2026-12-07)

Modello: Opus 5.5. Questa versione corregge la bozza `domanda.txt` dopo il controllo di un agente nuovo (Sonnet), `question_check_gate0.txt`: 39 affermazioni, 22 vere, 14 imprecise, 0 false, 3 senza fonte, 11 omissioni.

**Correzioni applicate:**
- I 2083 cicli sono per riga dello schermo, misurati su un'immagine di 672 colonne. I 505 e 560 µs sono un nostro calcolo, proporzionale ai byte.
- I 560 µs sono il risparmio lordo. Quanto ne torna indietro al core 0 non si sa: lo dice la seduta.
- "Almeno 56 quadri" è una stima. Viene da una lettura di R0581 e da un risparmio calcolato sul PC.
- Il "3%" è un modello. A t=10 conta solo per il 95% dei quadri, che è quanto si vede.
- I 10 rilievi hanno una risposta scritta, non ancora riesaminata. La barriera viene dal manuale ARM (D7.5.9.15 e B2.6.9).
- La seconda regola per i quadri in ritardo può dare scatti, non solo un quadro ripetuto.
- Tolti i dettagli dell'avvio di prova senza fonte: i 10 minuti e la descrizione dell'immagine.
- **Omissioni aggiunte:**
  - le tue parole sul terzo giro;
  - l'ordine di unione con R0581;
  - il DC ZVA del terzo giro;
  - che velocità del core 2 e disturbo sul core 0 sono ignoti;
  - i costi di ogni opzione nel testo dell'opzione;
  - l'esame su Opus.

---

## Contesto

- **La tua decisione.** Il 7 dicembre hai scelto "c: tutt'e due in parallelo": il terzo giro di R0581 e, a parte, questa release. R0582 sposta la pulizia dell'immagine dal core 0 al core 2. Arriva fino alla ratifica, che dai tu. Le tue parole: "Se il terzo giro passa, decidi tu se la pulizia continua."
- **Cos'è la pulizia.** A ogni quadro il core 0 riscrive in memoria l'immagine appena disegnata, perché la scheda video la legge da lì.
  - Sulla scheda costa 2083 cicli per riga dello schermo, misurati a R0562 su un'immagine di 672 colonne.
  - Riportato alle immagini di oggi (un nostro calcolo): circa 505 µs a campo con il quadro di serie, circa 560 µs con quello alto di R0581.
- **Il core 2 oggi aspetta quasi sempre.** Di solito lavora circa 53 µs ogni 20 ms per cambiare l'immagine. Ogni 24 secondi fa una pausa di circa 6 ms per riallinearsi.
- **La macchina non cambia.** Si sposta solo un lavoro della presentazione: il confronto con la macchina di riferimento resta esatto.
- **Cambia una tua decisione.** Il 15 ottobre, per R0546, avevi ratificato che la pulizia restava sul core 0. Alla ratifica te lo dico per esteso.
- **Il primo esame della bozza (novembre) si era bloccato su 10 rilievi.** Ognuno ha ora una risposta scritta, da riesaminare.
  - Il primo rilievo è la "barriera": prima di pulire, il core 2 deve aspettare di vedere gli ultimi pixel del core 0, altrimenti compaiono righe sporche.
  - Il manuale ARM lo conferma (sezioni D7.5.9.15 e B2.6.9). Con la barriera lo schema è corretto.
  - Resta un'ipotesi, come oggi: che la scheda video legga dalla memoria e non dalla cache.
- **Cosa mi aspetto a t=10 di Spooky Town.** È una stima, non una misura.
  - Il ritardo di quella finestra sembra accumularsi su almeno circa 56 quadri. Il numero viene da una lettura di R0581 e dal risparmio del secondo giro calcolato sul PC.
  - Basterebbe che arrivasse davvero al core 0 circa un sesto del risparmio per tornare sopra il limite di 5000 µs.
  - Quanto ne arriva, e quanto il core 2 disturba il core 0 mentre pulisce, non è scritto da nessuna parte: lo misura la seduta.
- **Il costo.** Se un quadro arriva meno di circa 0,6 ms prima del cambio d'immagine, il core 2 non ha ancora finito di pulirlo.
  - Secondo il modello succede a circa il 3% dei quadri. A t=10 succede al massimo al 5% dei quadri: almeno il 95% arriva con circa 9 ms di anticipo.
  - Ci sono due regole. Con la prima si cambia l'immagine fino a 0,6 ms più tardi: non è sicuro che arrivi sempre in tempo per lo schermo. Con la seconda si mostra ancora l'immagine vecchia, e possono esserci scatti.
  - Il primo esame chiedeva che tu vedessi i numeri del modello prima di scegliere. Te li porto alla ratifica: oggi non te lo chiedo.
- **Gli esami.** Il Gate 2 e il Gate 3 girano su Opus, perché è un meccanismo nuovo.

## Domanda 1. Che cosa porto all'esame?

- **"a: pulizia al momento della consegna (Recommended)":** "Quando il core 0 consegna un quadro, il core 2 mette la barriera, lo pulisce e lo manda allo schermo solo quando è pulito. È la bozza di R0562 riscritta sui 10 rilievi, il meccanismo più piccolo. Costo: circa il 3% dei quadri esce fino a 0,6 ms dopo, oppure si ripete, secondo la regola che sceglierai."
- **"b: pulizia riga per riga":** "Il core 2 pulisce dietro al core 0 mentre disegna. Nessun ritardo d'immagine, ma più meccanismo nuovo. Serve un dato condiviso a ogni riga, e la prova che nessuna riga venga riscritta dopo la pulizia: menu, schermate interlacciate, le due copie del disegno. Una riga riscritta sarebbe una riga sporca."
- **"c: tutte e due, sceglie l'esame":** "Le scrivo entrambe e il Gate 2 le confronta. Più tempo prima della ratifica."

## Domanda 2. Su che base, e cosa provi alla seduta?

- **"a: base main, poi si unisce dopo R0581 (Recommended)":** "Parto da R0580, congelata.
  - Se R0581 si congela prima, R0582 si adatta: un valore (quante righe pulire), un test da rifare e la verifica completa. Rileggo anche il DC ZVA del terzo giro.
  - Se R0581 resta ferma, l'ordine di unione lo decidi tu alla chiusura.
  - Alla seduta, se R0581 è ancora aperta, oltre all'immagine di R0582 c'è un'immagine di prova R0581+R0582. Serve a leggere t=10 sul quadro alto, dove sta il problema."
- **"b: base R0581":** "Parto dal ramo di R0581. Una sola linea di lavoro, ma costruisco su lavoro non congelato e devo seguire ogni cambio del terzo giro."
- **"c: base main, senza immagine combinata":** "Come a, ma alla seduta solo R0582, sul quadro di oggi (256 righe). Un avvio in meno, ma t=10 sul quadro alto resta da leggere."

## Domanda 3. Un avvio di prova prima della ratifica?

Non si sa quanto il core 2 impieghi a pulire, né quanto disturbi il core 0. Il modello lavora su un intervallo di tempi.

- **"a: no (Recommended)":** "Lo misura la seduta finale. Fino ad allora uso il modello con un intervallo. Nessun avvio in più, come chiede la tua regola di ridurre le sedute al minimo."
- **"b: sì, un avvio di prova":** "Un'immagine di misura solo per questo, prima della ratifica: la regola per i quadri in ritardo si sceglie su numeri della scheda. Prima va scritta ed esaminata."
- **"c: sì, nella seduta del terzo giro di R0581":** "Come b, ma nella stessa visita della seduta di R0581: nessuna visita in più. Però R0582 deve arrivare in tempo."
