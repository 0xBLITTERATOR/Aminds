# R0544 - Domande per Francesco (A-Q1), revisione 1

**Da mostrare solo dopo il Gate 2** (la revisione indipendente, fatta alla cieca). Il testo tecnico è in `docs/adr_0083.md` (bozza) e in `specs/cores_acceptance.md`. Questa pagina dice solo che cosa devi decidere, in italiano semplice. Le prove fatte in una cartella fuori dal progetto (poi cancellata) sono in `docs/prototype/`; non ho toccato il codice del progetto.

**Il cambiamento di oggi, applicato.** Hai scritto: *«R0510-B: riapri come R0546, prima della chiusura.»* Quindi la tua risposta Q7 (a) ("lasciarlo parcheggiato") non vale più: R0510-B diventa la release **R0546** (la presentazione su un core libero, che cambia immagine al momento giusto per togliere lo "strappo"), dopo R0544 e **prima di chiudere** la milestone. R0544 non sposta niente e non tocca il codice.

## 1. Che cosa fa R0544, in breve

- **La velocità, senza nuove sedute.** Metto accanto le prove del Reference di R0540 (11 ottobre) e quelle dell'immagine finale di R0543 (14 ottobre). Siccome l'immagine finale gira già in tempo reale, il numero che esce è "almeno": *Capricorn One*, fase pesante, **almeno 1,044**; *State of the Art*, circa 1,00 su tre finestre; *Workbench 1.3*, nessun numero (il Reference era già al tempo reale). Non è un "×1,5" e non lo presento come tale.
- **L'Oracolo sulla scheda su tutti e tre i titoli.** Due avvii nuovi per te (circa 10 minuti): *Capricorn One* e *Workbench 1.3*, con l'immagine "hash". Limite dichiarato: si vede solo il primo minuto di ciascuno, non la fase pesante.
- **E-PRES-FULL** (lo svuotamento "d'emergenza" del registro di presentazione) resta, con la scadenza corretta: vale finché la presentazione gira sul core principale. **R0546 è la release che la farà scadere**, quindi sarà lì che si decide come sostituirla.
- **La chiusura della milestone** viene dopo R0546. Per ora scrivo solo la scaletta e una bozza.

## 2. Le scelte

### A1 - Come leggo la velocità, e quando la lettura è "ambigua" (ADR-0083 D1)

Avevi detto: riusare le prove vecchie, e fare una nuova seduta del Reference solo se la lettura è ambigua. Ho dovuto dire **prima** che cosa vuol dire "ambigua". La mia proposta: è ambigua se (1) la stessa macchina, misurata in due giorni diversi, dà numeri diversi; oppure (2) l'immagine finale, in qualche finestra, non è al tempo reale. Per (1) uso un controllo che abbiamo già: l'immagine di R0540 del 11 ottobre e quella "prima del flip" di R0543 del 14 ottobre sono la **stessa macchina** (l'ho provato: costruite con lo stesso nome, sono identiche byte per byte). Dico "ambigua" se la differenza mediana supera 1 punto, o una finestra supera 2 punti, o ci sono meno di 5 finestre confrontabili. **Onestà:** ho visto i risultati del controllo (differenza mediana 0, al più 1 punto) prima di scrivere queste soglie, che sono però l'unità del `ratio` e il doppio, non scelte per far tornare il conto. Con queste regole la lettura risulta **non ambigua**.

- **(a) Raccomandata:** soglie 1 / 2 / 5 come proposte.
- **(b)** altre soglie, dimmi quali.

**Risposta da copiare:** `A1 a` (oppure `A1 b` con le soglie).

### A2 - L'Oracolo sulla scheda: la regola (D2)

Per ognuno dei due avvii: il confronto con l'host deve dire `PASS` su almeno 3.000 quadri, tutte le righe `[BF]` uguali, nessun `FATAL` né `WARNING`. Valgono le tue due decisioni del 12 ottobre (le righe di picocom non sono output della scheda; l'ultima riga tagliata dallo spegnimento si mette da parte). Non c'è la "coppia" (un avvio per titolo, la coppia uguale l'abbiamo già vista su *State of the Art*). Meno di 3.000 quadri a 205 secondi è un fallimento, non si aggiusta. Una differenza di hash o un blocco: mi fermo e ti dico, non ripeto.

- **(a) Raccomandata:** così.
- **(b)** vuoi anche la coppia (quattro avvii invece di due).

**Risposta da copiare:** `A2 a` (oppure `A2 b`).

### A3 - E-PRES-FULL e R0546 (D3, D4)

Confermi la nuova scadenza ("finché la presentazione gira sul core principale; la sposta R0546 per prima") e che **G-GIC** resti "solo se serve" e **R-SMP-PREFETCH** ti venga riproposto una volta sola, **alla chiusura (dopo R0546)**?

**Risposta da copiare:** `A3 sì` (oppure `A3 no`, con quello che cambi).

### A4 - La chiusura dopo R0546 e la lettura ripetuta (D1.9, D5)

Questa è una conseguenza della tua decisione su R0546 che non ti avevo ancora chiesto. R0544 legge la velocità e l'Oracolo per l'**immagine di oggi** (Denise sul core 1). Se R0546 sposta anche la presentazione su un altro core, l'immagine finale cambia: allora la lettura di chiusura si **ripete su quell'immagine**, con le stesse regole (lo script ha un parametro per il nome dell'immagine). Il verbale di chiusura (con tutte le righe del registro) lo metto davanti a te solo dopo R0546.

- **(a) Raccomandata:** sì, ripetere su R0546 se cambia l'immagine.
- **(b)** la lettura di R0544 basta, anche se R0546 cambia l'immagine.

**Risposta da copiare:** `A4 a` (oppure `A4 b`).

### A5 - Tutto il resto, in blocco

L'ADR elenca (voce A-Q1, i-xiv) ogni cosa che ho aggiunto a quello che avevi risposto: l'abbinamento esatto delle prove, la forma del numero ("media dei `ratio`" per la fase pesante, "mediana" accanto), il modo di leggere un "almeno" sotto 1,000 ("nessun miglioramento mostrato", non un peggioramento), la prova che l'immagine di R0543 è quella che esce, il nome `r0544-bench-h`, il controllo sul host prima della seduta, il secondo lettore in Perl con i suoi test, tre righe nuove nel registro (R-READ-DRIFT, R-ORACLE-MINUTE, R-ACC-REPEAT), il Gate 2 su Sonnet. Ratifichi tutto in blocco, salvo quello che scrivi?

**Risposta da copiare:** `A5 sì in blocco` (oppure `A5` seguito dalle voci che togli).

## 3. Riga unica da copiare

`R0544 A-Q1: A1 a; A2 a; A3 sì; A4 a; A5 sì in blocco.`

## 4. Cosa non so

- Se le soglie del controllo (1, 2, 5) sono quelle giuste: le ho scritte dopo aver visto i numeri.
- Quanto dura davvero la cattura di *Workbench 1.3* fino a 3.100 quadri con l'immagine hash (non misurato: la seduta lo dirà; il limite è 205 secondi).
- Se a *Workbench 1.3* l'Oracolo sulla scheda e l'host restano d'accordo fino a 3.100 quadri (mai fatto): se non è così, mi fermo con una segnalazione.
