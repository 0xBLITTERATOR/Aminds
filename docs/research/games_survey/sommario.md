SOMMARIO PER FRANCESCO - i giochi della cartella "Aminds game" sul PC
=====================================================================
(Ricerca, nessuna modifica a src/ o reference/. Dettagli e prove: findings.md, stessa cartella.)

TABELLA (macchina di main, Kickstart 1.3 come sulla scheda, disco in DF0; input da copione)
OK = visto sul PC; KO = non ci arriva; da definire = non ho visto abbastanza per dirlo.

  titolo                 | Intro | Schermata gioco | come ci si arriva / perche' no
  -----------------------+-------+-----------------+-----------------------------------------------------
  Xenon                  | OK    | OK              | fuoco joystick (porta 2) su "PRESS FIRE"
  Bomb Jack              | OK    | OK              | clic sinistro (schermo blu col puntatore), poi fuoco
  Bubble Bobble          | OK    | OK              | tasto "1" su "PRESS 1 OR 2 TO PLAY"
  Altered Beast          | OK    | OK              | menu del trainer col MOUSE: giu' su "Start Game" e clic
  Double Dragon          | OK    | OK (senza tasti)| fuoco joystick; KO se si preme un TASTO (bug modello B)
  Giana Sisters          | OK    | OK              | joystick sinistra/destra sul titolo (1 o 2 giocatori)
  Turrican               | OK    | OK              | fuoco; livello 1 giocato (vite e tempo che scendono)
  Pang                   | OK    | KO su main      | crash dopo il caricamento (bug modello A); OK con la
                         |       | (OK con fix A)  | correzione di prova: mappa delle citta' e livello 2-4
  Samurai                | OK    | OK (parziale)   | clic sinistro, poi tasto "5: START": titolo e scelta del
                         |       |                 | personaggio. Attenzione: tasti premuti al CLI mettono in
                         |       |                 | pausa la startup-sequence (comportamento AmigaDOS)
  Fire and Ice           | OK    | da definire     | chiede il DISCO DATI (disco 2); inserito, carica una
                         |       |                 | striscia-mappa ma il livello non l'ho visto
  Lionheart              | da    | da definire     | schermo del trainer con caratteri SPAZZATURA (non e' il
                         | defin.|                 | bug A); poi logo Thalion, chiede il DISCO B; con B il menu
                         |       |                 | OPZIONI funziona col joystick, il gioco non l'ho avviato
  Last Ninja 3           | OK    | da definire     | chiede il DISCO 2; con il disco 2 carica lentissimo
                         |       |                 | (~1 cilindro ogni 4 s) a schermo nero, poi resta nero
  Shinobi                | OK    | KO              | con tasti: blocco nell'handshake tastiera (bug B); senza
                         |       |                 | tasti: titolo, poi schermo nero (causa da definire)
  Toki                   | OK    | KO              | Guru 0000000B dopo i crediti Ocean, con o senza tasti,
                         |       |                 | anche con la correzione A (causa da definire)
  Arkanoid (compilation) | OK    | KO/da definire  | "a" + INVIO al CLI, titolo OK; dopo l'avvio schermo blu
                         |       |                 | scuro, motore acceso (non e' il bug A; da definire)
  Double Dragon II       | KO    | KO              | ADF difettoso: il file "z" e' lungo 0 byte
  Pegasus (demo)         | OK    | n/a             | demo, va da sola
  tek-crapbox-25 (demo)  | OK    | n/a             | menu di un pacchetto demo, va da solo

  Totale giochi (16): schermata di gioco OK per 8 (Xenon, Bomb Jack, Bubble Bobble, Altered Beast,
  Double Dragon, Giana Sisters, Turrican, Samurai parziale), 9 con Pang corretto; KO 4 (Pang su main,
  Shinobi, Toki, Double Dragon II) piu' Arkanoid; da definire 3 (Fire and Ice, Lionheart, Last Ninja 3).

L'Oracolo (macchina contro il Riferimento congelato, epsilon = 0, immagine e suono): PASSATO in tutte le
65 esecuzioni non modificate, con e senza copione di input. Con la correzione di prova applicata a
entrambi (macchina e Riferimento) e' PASSATO in tutte le 8 esecuzioni (Pang 9.000 campi compreso).
Per questo i due bug qui sotto non li vede: sono anche nel Riferimento.

I DUE BUG DEL MODELLO TROVATI (entrambi comuni a macchina e Riferimento)
- A) WORDSYNC del controller disco (Pang). Il "cancello" che fa partire il DMA del disco solo dopo la
  parola di sincronismo viene aperto da un sincronismo visto mentre il DMA e' SPENTO. Il loader di Pang
  spegne il DMA, aspetta 92 ms con il motore acceso, poi legge: la lettura parte a meta' settore,
  l'ultimo settore esce dal buffer, il checksum fallisce, il loader smette dopo 4 settori su ~220 e il
  gioco scompatta spazzatura. Prova: il buffer della traccia, decodificato, comincia 94 parole dentro il
  settore 8; con una correzione di una riga (solo in una build di prova, fuori dal repository) Pang
  gioca. Il manuale (node0195: "DMA will start with the following word") e WinUAE (al nostro pin
  975a167c riarma l'attesa a ogni avvio del DMA) sono d'accordo.
  Proposta: una release che corregga Riferimento e macchina (emendamento ad ADR-0031).
- B) Uscita seriale del CIA (Double Dragon, Shinobi). Alla pressione di un tasto il gestore di
  tastiera del gioco risponde al tasto scrivendo SDR in modalita' USCITA e aspetta l'interrupt SP
  (fine trasmissione, ICR bit 3) in un ciclo senza uscita. Il modello non ha l'uscita seriale: e'
  "rimandata" per scelta (am_cia.c, scrittura di SDR: "OUTPUT mode stays deferred"), quindi l'interrupt
  non arriva mai e il gioco si blocca a schermo nero. Prova: il ciclo di attesa disassemblato
  (Double Dragon $767BA, Shinobi $5E3C) e Double Dragon che senza tasti arriva al gioco.
  Proposta: una release che implementi l'uscita seriale del CIA (Timer A come generatore di baud,
  8 bit, poi SP in ICR; AHRM node0140/0141/0147), Riferimento e macchina.

ALTRO
- Double Dragon II: ADF difettoso, non il modello (la CPU scompatta il gioco identico, byte per byte,
  a una riscrittura indipendente in Python; il gioco salta a $7F000 dove non c'e' nulla perche' "z"
  e' vuoto). Serve un'altra copia del disco.
- Toki, Shinobi senza tasti, Arkanoid, Lionheart (caratteri spazzatura), Last Ninja 3 (lentezza),
  Fire and Ice dopo il disco 2: cause non ancora determinate; i sintomi precisi sono in findings.md.
- Chiedono il secondo disco: Fire and Ice (disco dati), Lionheart (disco B), Last Ninja 3 (disco 2).
  Lo strumento fa gia' "disk insert" da copione e l'ho usato.
- Molti intro dei crack aspettano il PULSANTE SINISTRO DEL MOUSE, non il joystick (Pang, Bomb Jack,
  Fire and Ice, Toki, Samurai); il menu di Altered Beast si comanda solo col mouse.
- Il riepilogo "come input": per il gioco sulla scheda conviene prima il mouse, poi il joystick; i tasti
  bloccano Double Dragon e Shinobi finche' il bug B non e' corretto.

MIGLIORI CANDIDATI PER LA PRIMA SEDUTA SULLA SCHEDA
- Xenon, Bubble Bobble, Bomb Jack, Turrican, Giana Sisters, Altered Beast: arrivano al gioco sul PC con
  l'Oracolo esatto.
- Double Dragon solo col joystick (non toccare la tastiera).
- Pegasus e tek-crapbox-25 (demo che vanno da sole) come prova di carico senza input.
- Pang dopo la release A; Shinobi dopo la release B; Double Dragon II solo con un ADF buono.

DOVE SONO LE IMMAGINI (solo in scratch, mai committate)
- /home/francesco/aminds-build/games-survey/sheets/ (tavole per titolo)
- /home/francesco/aminds-build/games-survey/runs/<titolo>/frames/ e runs2/<titolo>/frames/
