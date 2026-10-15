# R0544 - Domande per Francesco (A-Q1, A-Q2, A-Q3), revisione 1.1

**Stato: PRONTA da mostrare.** Il Gate 2 (la revisione indipendente, fatta alla cieca) è passato **con condizioni**; le sette condizioni (C1-C7) e le note sono state tutte applicate (revisione 1.1, 2026-10-15; vedi il registro delle revisioni in `docs/adr_0083.md`). Il testo tecnico è in `docs/adr_0083.md` (bozza) e in `specs/cores_acceptance.md`. Questa pagina dice solo che cosa devi decidere, in italiano semplice. Le prove fatte in una cartella fuori dal progetto (poi cancellata) sono in `docs/prototype/`; non ho toccato il codice del progetto.

**Il cambiamento già applicato.** Hai scritto: *«R0510-B: riapri come R0546, prima della chiusura.»* Quindi la tua risposta Q7 (a) ("lasciarlo parcheggiato") non vale più: R0510-B diventa la release **R0546** (la presentazione su un core libero, che cambia immagine al momento giusto per togliere lo "strappo"), dopo R0544 e **prima di chiudere** la milestone. R0544 non sposta niente e non tocca il codice.

*Corrispondenza con l'ADR: A1, A2, A5 sono la voce A-Q1; A4 è A-Q2 (quando si fanno le sedute); A3 è la voce A-Q3 (E-PRES-FULL) con D4.*

## 1. Che cosa fa R0544, in breve

- **La velocità, senza nuove sedute.** Metto accanto le prove del Reference di R0540 (11 ottobre) e quelle dell'immagine finale di R0543 (14 ottobre). Siccome l'immagine finale gira già in tempo reale, il numero che esce è un "**almeno**" (un minimo, non un massimo): *Capricorn One*, fase pesante, **almeno 1,044** (è semplicemente 100 diviso 95,75: la macchina è tenuta a 100, il Reference faceva 95,75); *State of the Art*, circa 1,00 su tre finestre; *Workbench 1.3*, nessun numero (il Reference era già al tempo reale). Dove il Reference legge più di 100 (per esempio *Capricorn One* a 205 secondi, 114) **non si può dire né un miglioramento né un peggioramento**: lo scrivo così.
- **Non è un "×1,5", e conviene saperlo una volta per tutte.** Il numero 1,044 confronta con il *Reference*, che sulla scheda andava già vicino al tempo reale. Rispetto all'immagine *di prima* (senza core aggiuntivi) la macchina è passata da circa 76 a **almeno 100** sulla fase pesante (almeno 1,31, la lettura di R0543): è un'altra misura, contro un'altra cosa, e nel verbale di chiusura le tengo separate e le etichetto.
- **L'Oracolo sulla scheda su tutti e tre i titoli.** Due avvii a freddo per te (circa 10 minuti): *Capricorn One* e *Workbench 1.3*, con l'immagine "hash". Limite dichiarato: si vede solo il primo minuto di ciascuno ("scheda: primo minuto"), non la fase pesante.
- **E-PRES-FULL** (lo svuotamento "d'emergenza" del registro di presentazione) resta, ma con una scadenza **più debole** di quella che avevi ratificato (vedi A3).
- **La chiusura della milestone** viene dopo R0546. Per ora scrivo solo la scaletta e una bozza.

## 2. Le scelte

### A1 - Come leggo la velocità, e che cosa vuol dire "non ambigua" (ADR-0083 D1)

Avevi detto: riusare le prove vecchie, e fare una nuova seduta del Reference solo se la lettura è ambigua. Ho dovuto dire **prima** che cosa vuol dire "ambigua". La mia proposta: è ambigua se (1) la stessa macchina, misurata in due giorni diversi, dà numeri diversi; oppure (2) l'immagine finale, in qualche finestra, non è al tempo reale. Per (1) uso un controllo che abbiamo già: l'immagine di R0540 del 11 ottobre e quella "prima del flip" di R0543 del 14 ottobre sono la **stessa macchina**. L'ho provato di nuovo per tutti e tre i titoli (anche *Capricorn One*): costruite con lo stesso nome sono identiche byte per byte, e ricostruite con i *loro* nomi originali danno esattamente gli stessi codici (sha256) registrati allora. Dico "ambigua" se la differenza mediana supera 1 punto, o una finestra supera 2 punti, o ci sono meno di 5 finestre confrontabili.

**Da dove vengono 1, 2 e 5** (non li ho presi dai dati):
- **1**: il `ratio` è un numero intero; due letture arrotondate della stessa capacità differiscono al più di 1.
- **2**: il margine del risultato è 4,4 punti; la metà è circa 2.
- **5**: è il campione più piccolo il cui valore di mezzo non si sposta per due finestre anomale.
Con i dati che abbiamo, il verdetto è lo stesso per **qualsiasi** soglia da 1 in su.

**Che cosa certifica "non ambigua", e che cosa NO** (il Gate 2 ha chiesto di dirlo chiaro):
- Certifica **solo** "nessuna deriva da un giorno all'altro": confronta due immagini *serial* a due giorni di distanza.
- **Non** copre quanto è ripetibile il Reference stesso (ho un solo avvio per titolo) e **non** copre la "lotteria della disposizione" del 6,3 % (R0460: due compilazioni diverse possono differire così).
- Il margine di 1,044 (4,4 %) è **più piccolo** di quella lotteria. Quindi 1,044 dice "l'immagine finale è almeno pari al Reference, entro la lotteria", **non** un margine misurato.
- Solo la fase pesante di *Capricorn One* (quattro finestre identiche) pesa su un numero stampato.

- **(a) Raccomandata:** soglie 1 / 2 / 5, con queste avvertenze scritte nella riga del risultato.
- **(b)** altre soglie, dimmi quali.

**Risposta da copiare:** `A1 a` (oppure `A1 b` con le soglie).

### A2 - L'Oracolo sulla scheda: la regola (D2)

Per ognuno dei due avvii: il confronto con l'host deve dire `PASS` su almeno 3.000 quadri, tutte le righe `[BF]` uguali (con al più 2 righe "non confrontate": di solito 0 o 1, la riga tagliata dallo spegnimento), nessun `FATAL` né `WARNING`. Si ferma a 3.100 righe `[BH]` o a 205 secondi; ordine: 1 *Capricorn One*, 2 *Workbench 1.3*. Valgono le tue due decisioni del 12 ottobre (le righe di picocom non sono output della scheda; l'ultima riga tagliata dallo spegnimento si mette da parte; la tua risposta lunga di allora era "D1 a, D2 ripeti, D3 b" ma estendo **solo** D1 a). Non c'è la "coppia" (un avvio per titolo, la coppia uguale l'abbiamo già vista su *State of the Art*). Meno di 3.000 quadri a 205 secondi è un fallimento, non si aggiusta. Una differenza di hash o un blocco: mi fermo e ti dico, non ripeto.

**Un rischio che ti dico adesso:** *Workbench 1.3* sulla scheda non ha mai girato con l'immagine hash. Se è più lenta del previsto e non arriva a 3.000 quadri in 205 secondi, la prova fallisce **per tempo**, non perché il calcolo sia sbagliato. I dati di *Capricorn One* fanno pensare che 205 secondi bastino con margine, ma lo dirà la seduta.

- **(a) Raccomandata:** così.
- **(b)** vuoi anche la coppia (quattro avvii invece di due).

**Risposta da copiare:** `A2 a` (oppure `A2 b`).

### A3 - E-PRES-FULL è una scadenza più debole: la accetti? (D3, D4)

Prima c'era scritto (ADR-0072, tua decisione): lo svuotamento "d'emergenza" del registro di presentazione, quando i core sono accesi, sarebbe un'attesa, che il Manifesto vieta, quindi la milestone *Components on Cores* **deve sostituirlo**. Ora propongo: **lo sostituiamo quando la presentazione si sposta fuori dal core 0**. Non è una correzione, è un **indebolimento**: da "deve, entro la milestone" a "quando qualcosa si sposta". Lo dico chiaro perché è una tua decisione.

- **"Fuori dal core 0"** vuol dire: chi *legge* il registro (lo svuotamento e l'uso che ne fa `fb_on_line`) gira su un core diverso dal core 0. **Se R0546 sposta solo il flip** (il cambio di immagine a vblank) e lascia lo svuotamento sul core 0, E-PRES-FULL **resta** e non scade; in quel caso nel verbale di chiusura scrivo comunque che fine fa, con la regola "scade a qualsiasi spostamento di chi legge il registro".
- Il picco di 199-200 righe su 512 è di *State of the Art* soltanto; gli altri due titoli leggono 1-2. È il margine su cui R0546 dovrà progettare.
- **G-GIC** resta "solo se serve" e **R-SMP-PREFETCH** ti viene riproposto una volta sola, **alla chiusura (dopo R0546)**.

Due modi di applicare la modifica:
- **(a) Raccomandata:** annotazione adesso; emendamento formale del testo di ADR-0072 al Gate 0 di R0546, quando si sa dove va la presentazione e l'emendamento può dirlo.
- **(b)** emendamento formale subito, con la ratifica di ADR-0083.

**Risposta da copiare:** `A3 a` (oppure `A3 b`; oppure `A3 no`, con quello che cambi).

### A4 - Quando facciamo le sedute di accettazione? (A-Q2: D1.9, D2, D5)

Questa è una conseguenza della tua decisione su R0546 che non ti avevo ancora chiesto per bene. R0546 sposta la presentazione su un altro core: è una release di *posizionamento*, quindi l'immagine finale **molto probabilmente cambia**. E ripetere la lettura su un'immagine nuova non è solo rilanciare uno script: servono **le tue sedute sulla scheda** (almeno 3 avvii nuovi, uno per titolo, più **un avvio nuovo dell'immagine "prima del flip" nello stesso giorno**, perché il controllo di deriva non si può rifare con le prove vecchie: sono dell'11 e del 14 ottobre). In tutto, circa 25-40 minuti (una stima). In più, l'Oracolo sulla scheda potrebbe doversi ripetere: lo dichiara il Gate 0 di R0546.

- **(a)** faccio le sedute di R0544 adesso sull'immagine di oggi (i due avvii hash, circa 10 minuti; la lettura della velocità non costa tempo sulla scheda, usa le prove già salvate) e **le ripeto** sull'immagine finale di R0546.
- **(b) Raccomandata:** **rimandare le sedute di R0544 all'immagine finale di R0546**, così la milestone ha **una sola seduta di accettazione**. R0544 consegna adesso ADR-0083, gli strumenti (script di lettura e secondo lettore, test con errori inseriti, script del verdetto, ricetta delle immagini hash, prova di identità) e la scaletta della chiusura; lo script di velocità lo provo comunque sulle dodici prove già salvate (come collaudo dello strumento, non come accettazione); i due avvii hash e la lettura di chiusura si fanno sull'immagine di R0546.
- **(c)** altro.

Perché consiglio (b): l'accettazione è dell'immagine finale, e quella di oggi probabilmente non lo è; con (a) spendi 10 minuti adesso e poi di nuovo tutto più avanti. **Il costo di (b), onesto:** R0544 si chiude senza una prova sulla scheda tutta sua, e i primi avvii hash di *Capricorn One* e *Workbench 1.3* (mai fatti) li facciamo accanto a un'immagine cambiata, quindi un eventuale disaccordo si distinguerebbe meno facilmente da un effetto di R0546 (lo attenuo con i controlli sull'host, che si fanno prima). Con (a) scopri prima eventuali problemi. Scegli tu.

**Risposta da copiare:** `A4 b` (oppure `A4 a`, oppure `A4 c` con quello che vuoi).

### A5 - Tutto il resto, in blocco

L'ADR elenca (voce A-Q1, i-xvii) ogni cosa che ho aggiunto a quello che avevi risposto. In sintesi: l'abbinamento esatto delle prove; la forma del numero ("media dei `ratio`" per la fase pesante, "mediana" accanto, sempre chiamato "almeno"); il modo di leggere un "almeno" sotto 1,000 ("né miglioramento né peggioramento dimostrato"); la prova di identità sui tre titoli e contro i codici registrati; il controllo che l'immagine di R0543 sia quella che esce; il nome `r0544-bench-h`; il controllo `git diff` che ora include anche `tools`; il controllo sull'host prima della seduta; le regole di validità delle prove salvate (se una prova già salvata è rovinata, **te lo segnalo**, non la rifaccio) e i codici d'uscita; la regola "se la lettura è ambigua, ti segnalo e non lancio io la nuova seduta del Reference"; il limite sulle righe "non confrontate" (al più 2); la frase "scheda: primo minuto" nel verbale; il verbale che porta, accanto a 1,044, la lettura di R0543 (almeno 1,31, altra misura); tre righe nuove nel registro (R-READ-DRIFT, R-ORACLE-MINUTE, R-ACC-REPEAT); il Gate 2 su Sonnet.
**Una voce che puoi togliere:** il secondo lettore in Perl con i suoi test e il piccolo script del verdetto con il suo secondo lettore sono più del minimo (un lettore in Python, uno in Perl e un esecutore di errori inseriti, per dodici file e due catture); seguono la convenzione di R0540/R0542, ma se vuoi meno strumenti, dillo.

**Risposta da copiare:** `A5 sì in blocco` (oppure `A5` seguito dalle voci che togli).

## 3. Riga unica da copiare

`R0544 A-Q1: A1 a; A2 a; A3 a; A4 b; A5 sì in blocco.`

## 4. Cosa non so

- Se le soglie del controllo (1, 2, 5) sono quelle giuste: ho spiegato da dove vengono, ma il controllo non vede la ripetibilità del Reference né la lotteria del 6,3 %, che è più grande del margine di 1,044.
- Quanto dura davvero la cattura di *Workbench 1.3* fino a 3.100 quadri con l'immagine hash (non misurato: la seduta lo dirà; il limite è 205 secondi, e se non basta il fallimento è "di tempo").
- Se a *Workbench 1.3* l'Oracolo sulla scheda e l'host restano d'accordo fino a 3.100 quadri (mai fatto): se non è così, mi fermo con una segnalazione.
- Che cosa contengono i primi 3.100 quadri di *Capricorn One* (forse soprattutto avvio e caricamento): lo guardo sull'esportazione host prima della seduta, altrimenti nel verbale scrivo "non so".
- Se R0546 sposta solo il flip o anche chi legge il registro: lo decide il suo Gate 0.
