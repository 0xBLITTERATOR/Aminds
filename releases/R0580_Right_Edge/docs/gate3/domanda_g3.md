# R0580 — Gate 3: le quattro domande per Francesco

Versione finale del 2026-12-05. Corregge la bozza `domanda_g3.txt` con il controllo indipendente
`question_check_g3.txt`: 64 affermazioni, 49 vere, 2 FALSE, 11 imprecise, 2 senza fonte; 11 omissioni.
Tutto applicato:

- **Le due FALSE.**
  - 1b riscritta: il compilatore copiava `am_denise_reset` in quelle tre funzioni già nella base, quindi "non copiarla" non avrebbe tenuto la lista com'è.
  - I file vecchi corretti sono dieci, di sette release, non cinque. Corretto anche nel registro.
- **Le due senza fonte.**
  - Tolta la "mezza giornata".
  - Tolta "la prossima revisione insieme alla consegna".
- **Le imprecise.**
  - I 24 titoli: confrontato il numero di schermate.
  - I mutanti: quattro uccisi da un altro caso.
  - `den_load_words`: funzione vecchia, due istruzioni, a ogni dato.
  - Lo stesso azzeramento anche in `bus_den_hand_over`.
  - "Non ho deciso io" tolto: le correzioni sono già fatte.
  - Due impronte registrate mosse dal codice.
  - NTSC: la macchina rifiuta di partire.
  - "Attribuibile", non "sicuramente".
  - La riga 5 di R0579 è la regola L.
  - Con 175 quasi nulla resta "non attribuito".
- **Le omissioni.** Aggiunti:
  - le correzioni fatte prima di chiedere, e il costo di un rifiuto;
  - callgrind non fatto;
  - i tre scostamenti dei lettori (TA-12..14);
  - DIFFERS su F e P;
  - i costi di 2b e 2c;
  - la distrazione possibile in 2a;
  - W7/W9 non rinforzati;
  - T_F rifatto dalla cattura. Il coordinatore ha eseguito `derive_t_r0580.py` su `logs/r0579_s1_f.log` (sha256 43c06628…): T = 175 s, 35 finestre, la peggiore −3.231 µs a t=10.
  - D-0 e D-z gli erano già stati detti; D-v è nel testo.

Le raccomandazioni restano le stesse; il controllo le condivide tutte e quattro.

---

## Contesto (nel messaggio, prima delle domande)

Il PC ha finito il Gate 3 di R0580.

**La verifica completa.** È passata su una copia pulita, al quarto tentativo, in 113 minuti.
- I primi due si erano fermati su due errori di scrittura miei, nei messaggi della verifica.
- Il terzo si è fermato su una prova di R0555, che la regola ratificata cambia: è uno dei dieci file del punto 1 della domanda 3.

**L'Oracolo seriale (ε = 0).** È passato sui quattro titoli, immagini e audio.

**Gli altri titoli.**
- State of the Art cambia in 8.828 righe, come misurato.
- Capricorn One e Workbench 1.3 sono identici byte per byte.
- Sui 24 titoli il numero di schermate cambiate è quello misurato prima della ratifica. I 18 che non dovevano cambiare sono identici.

**Le tre immagini (H, F, P).** Sono pronte: costruite due volte, identiche. Non te le consegno prima delle tue risposte.

**Il controllo sul codice del core 0.** Dice "diverso" su F e P, in una sola istruzione, l'azzeramento dei quattro byte nuovi al reset. Il ciclo di ogni colpo di clock è uguale. La specifica prevede questo caso: la regola L si legge su F e su P.

**Cose fatte male, già registrate.**
- Il disco si è riempito per pochi minuti (04:52–04:55). Il mio lavoro è stato rifatto.
- La prima verifica del congelamento di R0579 si era fermata per il carico che R0580 aggiungeva. Te l'avevo detto.

Il Gate 3 è fermo su una riga che la specifica dice di fermare. Ti chiedo quattro cose.

---

## Domanda 1 (G3-F10, il fermo)

**Domanda:**
"R0580: la prova che confronta i pezzi del programma con quelli di oggi (T-ID) si ferma, come dice la specifica. Nel pezzo di Denise cambiano tre funzioni che la lista dichiarata non nomina: am_denise_init, am_denise_continue, am_denise_process_reset_only. Il compilatore ci copiava dentro am_denise_reset già prima. am_denise_reset è dichiarata, e la sua copia ora contiene un'istruzione in più, che azzera i quattro byte nuovi: è l'unica differenza. La stessa istruzione compare anche, nell'immagine intera, nel passaggio fra i core (bus_den_hand_over). In più den_load_words cambia come scritto dalla revisione 3: due istruzioni che, a ogni dato caricato, aprono la riga. Tutti gli altri pezzi sono identici. Le accetto?"

**Opzioni:**
- **"a: accetto (Recommended)"**: "Le funzioni in cui il compilatore copia una funzione dichiarata contano come dichiarate (la specifica lo scrive già per den_window). La lista ne guadagna tre, con questo registro, e den_load_words è accettata. Le immagini restano quelle; il Gate 3 riparte."
- **"b: prima correggi la specifica"**: "Scrivo una revisione della specifica (solo testo) che aggiunge le quattro funzioni alla lista, e te la porto da ratificare prima della seduta. Le immagini restano quelle; c'è un giro di domande in più."

## Domanda 2 (G3-F9, il file dei drive)

**Domanda:**
"R0580: l'immagine H (l'Oracolo sulla scheda, avvio 1) legge /aminds/drives.txt. Con ARKANOID.ADF in DF1, come sulla tua scheda, State of the Art cambia già alla schermata 105, e l'Oracolo fallirebbe per un motivo che non è R0580. Come faccio?"

**Opzioni:**
- **"a: rinomino il file per l'avvio 1 (Recommended)"**: "Prima dell'avvio 1 rinomini drives.txt (per esempio drives.off), e prima dell'avvio 2 gli rimetti il suo nome. Il lettore controlla la riga dei drive dell'avvio 1: se dice DF1 collegato, l'avvio non vale e si ripete. L'Oracolo resta contro il riferimento con il solo DF0, come scrive la specifica. Che il nome sia stato rimesso per l'avvio 2 te lo ricorda il foglio; il lettore non lo controlla."
- **"b: un riferimento con DF1 collegato"**: "Il file resta. Preparo un secondo riferimento dell'Oracolo con DF1 collegato, che la specifica non nomina, e cambio i lettori: vanno riprovati sul PC."
- **"c: un'immagine H senza drive esterni"**: "Il file resta. Ricostruisco H senza i drive esterni, due volte, rifaccio la prova d'identità su H e cambio i lettori. È un'immagine diversa da quella scritta nella specifica."

## Domanda 3 (nove punti in cui ho seguito la specifica non alla lettera)

**Domanda:**
"R0580: in nove punti non ho potuto seguire la specifica alla lettera, o mancava qualcosa. Ho già fatto quello che è nel registro, senza la tua parola. (1) Dieci file di prova di sette release vecchie, che la specifica non nomina: otto corretti perché la regola ratificata cambia quello che controllano (la finestra azzerata ora è chiusa; CLXDAT dopo il reset legge $0000); due sono impronte registrate, rigenerate perché il codice è cambiato. Sono già corretti: se li rifiuti tornano indietro, la verifica completa fallisce di nuovo e il Gate 3 resta fermo. (2) Per l'Oracolo dei core la specifica nomina lo script di R0541; ho usato quello di R0555 che lo ha sostituito (ADR-0085), e passa. Quello di R0541 fallisce allo stesso modo anche sulla base, prima di R0580. (3) Il confronto fra i due alberi su NTSC non può valere: su NTSC la macchina rifiuta di partire. Lo stampo, non lo conto. (4) Una riga della seduta legge 'rows_dropped', che nessuna riga della scheda stampa: se non compare mai, quella parte non serve. (5) Per il quadro non allargato, in due punti la specifica nomina due tasti diversi da non leggere: il lettore non decide su nessuno dei due e te li riporta. (6) Una prova senza la regola verticale doveva cambiare solo le righe 0 e 308: ne cambia 3.508, tutte sulle righe dove la regola agisce. (7) Quattro mutanti sono uccisi da un caso diverso da quello nominato; i due casi nominati (W7, W9) non li rinforzo. (8) I conteggi di callgrind, chiesti solo per informazione, non ci sono: valgrind non è installato. (9) Il lettore legge tre righe in un ordine diverso da quello della tabella: la scheda bloccata prima di tutto, gli 'hash vecchi' al primo campo diverso, la fine dell'avvio 3 dalla durata (l'immagine del Pico non ha l'USB). Li accetti?"

**Opzioni:**
- **"a: accetto tutti e nove (Recommended)"**: "Restano come nel registro di R0580. Nessuna immagine cambia; il Gate 3 riparte."
- **"b: voglio vederli uno per uno"**: "Ti porto i nove punti separati, ciascuno con le sue opzioni, prima della seduta."

## Domanda 4 (G3-F3, T_F)

**Domanda:**
"R0580: nell'avvio F, se Spooky Town va in ritardo, il lettore dice che il ritardo è attribuibile a R0580 solo fino al punto in cui l'immagine di oggi (R0579) è stata letta senza menu. Dopo quel punto il ritardo è 'non attribuito', e ti propongo un avvio in più con l'immagine di oggi prima di decidere. La specifica scrive 125 secondi ('se la seduta di R0579 ha passato la sua riga 5', che è la regola L: l'ha passata), ma dice anche di ricavare la cifra dalla cattura di R0579. Ricavata, la cifra è 175 secondi: 35 finestre senza menu, tutte nel limite. Quale uso?"

**Opzioni:**
- **"a: 175 secondi (Recommended)"**: "È la regola della specifica applicata alla cattura vera. L'avvio F finisce quando apri il menu, verso i 150 secondi, quindi quasi ogni ritardo conterebbe come di R0580, e l'avvio in più non servirebbe quasi mai. Il lettore lo riceve come valore alla lettura."
- **"b: 125 secondi"**: "La cifra scritta. Un ritardo fra 125 e 150 secondi è 'non attribuito', e prima di decidere ti propongo un avvio in più con l'immagine di oggi."
