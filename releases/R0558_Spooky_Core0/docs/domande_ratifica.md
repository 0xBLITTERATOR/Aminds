# R0558 - Domande di ratifica: l'Emendamento A3 (strumenti S1-S3) e il lead del regolatore

Testi: `docs/adr_0085_a3.md` (A3, PROPOSTO) e `docs/adr_lead_draft.md` (ADR-0052 Emendamento A3, bozza; il Gate 2 lo fa Opus alla cieca, non io). Nessuna riga di codice viene scritta finché non rispondi. Le tue parole finora: *"R0558: Q1 b, Q2 audio, Q3 a, Q4 a, Q5 sì, Q6 sì, Q7 sì"*. A2 (R0555-KSW) è già ratificato dalla tua Q5 e implementato (lo strumento conta `sw` solo se la classe cambia; l'immagine spedita è identica byte per byte).

**Cosa è cambiato dall'ultima volta, in breve.**
- I titoli di coda di R0557 (disegnati interi) sono ora **29-101 ms indietro** a `ratio=100`; il lead da 5 ms **non basta** per loro: un lead è un cuscinetto, non velocità. Da solo ripulisce 16 finestre su 34; le altre 18 (titoli di coda, t = 30-50, t = 120) vogliono un core 0 più veloce (l'audio "a eventi" che hai scelto).
- Ho corretto una mia conclusione: i 14-17 mila cicli in più di core 0 rispetto a R0553 sono **istruzioni in più (5-14 %) e IPC più basso (circa -8 %)**, non solo "la contesa con Denise". I contatori di Denise sulla scheda dicono che il suo traffico di memoria è piccolo. S3 serve a misurare tutta la sua presenza.

---

## Parte 1 - A3: gli strumenti della seduta (S1, S2, S3)

### A3-Q1. S1: l'attesa di passo, il campo del campo peggiore, gli eventi L2 sul core 0
**Cosa è.** Nell'immagine K tutti-P: (a) si contano i tick che il regolatore passa ad aspettare la scadenza (`pw`), così `O_P = T_P - W_P - PW_P` si legge in **ogni** finestra (oggi in 62 su 76 il passo nasconde il lavoro del core 0); (b) si stampa il numero del campo dell'intervallo peggiore (`tmaxf`) e quanti intervalli superano B (`nb`), così io posso rigiocare quel campo sull'host e dire cosa faceva; (c) due contatori del core 0 passano da "L1I" a "L2D access / L2D refill" (numeri 0x16 e 0x17 dal manuale Cortex-A72 e dall'Arm ARM, già nel repository; il core 1 li usa già).
- **(a) Sì, come scritto.** Costa una release di strumento e una seduta; non cambia l'immagine spedita (identica byte per byte, lo verifico).
- (b) Solo `pw` e `tmaxf`, senza gli eventi L2. Più semplice, ma resta il dubbio sull'IPC.
- (c) No.
**Consiglio: (a).**

### A3-Q2. S2: l'immagine K con il core flip acceso
**Cosa è.** Oggi K e core flip sono rifiutati insieme ("una combinazione che nessuno siede non si offre", ADR-0084). Non ho trovato un conflitto nel codice; era una scelta di quali immagini sedere. Con S2 il core 0 di K lavora come quello spedito (la presentazione sul core 2), il confronto più fedele. Se al Gate 3 le due cose non si compongono (ordine del taglio, limite di `.bss`), S2 cade e si siede solo S1+S3: lo decido e lo scrivo, non lo aggira nessuno.
- **(a) Sì, con la clausola "cade se non si compone".** Aggiunge un terzo avvio da circa 7 minuti.
- (b) No, S2 non serve: la presentazione costa circa 4 mila cicli (ADR-0083) e con S1 so già quanto vale il resto.
**Consiglio: (a)**, perché hai già detto sì a S1-S3; il valore di S2 è però piccolo, e (b) è una scelta difendibile se vuoi risparmiare un avvio.

### A3-Q3. S3: Denise "svuotata"
**Cosa è.** Un'immagine di ricerca in cui il worker del core 1 consuma i record e pubblica righe e `replayed_serial` come sempre, ma **non fa il lavoro di Denise**: l'immagine è sbagliata (la schermata è quella vecchia) e lo dice nel banner (`cores-k-noden`); non si può confrontare con l'Oracolo. Si legge `O_P` del core 0 con e senza Denise: la differenza è tutta la presenza di Denise (codice, coerenza, traffico).
- **(a) S3a poi S3b:** S3a salta il lavoro di Denise; S3b in più legge ogni riga del record (il traffico c'è, il calcolo no). Si siede S3b solo se S3a mostra una differenza. **Consiglio.**
- (b) Solo S3a.
- (c) No: non vuoi un'immagine "sbagliata" in nessuna seduta.

### A3-Q4. S3 tocca un file di `src/machine`
**Cosa è.** Per saltare il lavoro di Denise servono due blocchi `#ifdef AM_CORES_K_NODEN` in `src/machine/am_denise.c`, compilati **solo** nell'immagine S3 (come `AM_DEN_DEPTH` per l'immagine W). Ogni altra immagine, l'host e `verify` non li vedono; il Riferimento non si tocca.
- **(a) Sì, solo con la macro.** **Consiglio.**
- (b) No: S3 solo nel HAL (il worker rifà a mano le scritture); meno fedele (non vede la stessa quantità di lavoro) e più codice.

---

## Parte 2 - Il lead del regolatore (ADR-0052 Emendamento A3, bozza)

**Cosa è.** Oggi il regolatore aspetta la scadenza di ogni campo: se la macchina è in anticipo, lo spreca. Con il lead aspetta `L` in meno: la macchina può correre fino a `L` avanti, e un ritardo più piccolo di `L` si assorbe senza nessun campo "late". Il conteggio `late` e le parole della regola L **non cambiano** (si legge contro la scadenza vera). Non cambia lo stato pubblicato (il regolatore è HAL; nessuna funzione della macchina). Si applica solo all'immagine spedita. Costo: l'immagine può arrivare fino a `L` prima del suono (5 ms); l'input non peggiora.
**Limite onesto.** Se il lavoro medio supera la riga (i titoli di coda, 0,2 %), il cuscinetto si esaurisce in circa 3 secondi: serve la velocità.

### L-Q1. Quanto vale `L`
- **(a) 5 ms** (le tue parole). Copre i picchi misurati (+3,3 ms al massimo) e il ritardo costante di R0555.
- (b) 10 ms. Più cuscinetto, più sfasamento immagine/suono; nessun dato che lo chieda.
- (c) 20 ms (un campo intero). Aggiungerebbe una sola finestra (t = 300).
**Consiglio: (a).**

### L-Q2. Dove si applica
- **(a) Solo l'immagine spedita** (il predicato di ADR-0082), 0 per H, W, K e le varianti: le immagini degli strumenti e dell'Oracolo restano quelle dei loro studi, byte per byte. **Consiglio.**
- (b) Anche nelle immagini K: la lettura di K somiglierebbe di più a quella spedita, ma si rompe il confronto con le catture di R0555 e R0557.

### L-Q3. Il Gate 2 e quando si implementa
**Cosa è.** Il Gate 2 (revisione alla cieca) lo fa Opus, lanciato dal coordinatore. Il lead da solo ripulisce 16 finestre su 34; per le altre serve l'audio "a eventi".
- **(a) Gate 2 subito; l'implementazione dopo che la seduta S1 ha mostrato quanto slack c'è.** **Consiglio:** così il lead si dimensiona sui dati veri.
- (b) Gate 2 e implementazione subito, prima di S1.
- (c) Aspettare l'audio e rivalutare il lead dopo.

### L-Q4. Le parole della regola L
- **(a) Restano come sono** (`late = 0`, `ratio = 100`, `throttled = 0`, il tuo orecchio), con `late` contato contro la scadenza vera. **Consiglio.**
- (b) Ridefinire `late` ("più di 5 ms in ritardo"): sposta una definizione ratificata dal 2026-11-10 e il significato di ogni cattura da R0489; non lo propongo.

---

**Riassunto delle risposte che consiglio:** *"A3-Q1 a; A3-Q2 a (o b se vuoi un avvio in meno); A3-Q3 a; A3-Q4 a; L-Q1 a; L-Q2 a; L-Q3 a; L-Q4 a"*.
