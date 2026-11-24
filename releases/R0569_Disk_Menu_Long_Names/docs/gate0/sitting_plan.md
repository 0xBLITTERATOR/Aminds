R0569 - PIANO MINIMO DELLA SEDUTA (Gate 0, proposta)
=====================================================

Data: 2026-11-23. Proposta del Gate 0. Le immagini si costruiscono solo al Gate 3, dopo la tua ratifica
dell'emendamento A2 all'ADR-0086. Tutti i passi sulla scheda sono tuoi: io non collego, non carico e non avvio niente.

La tua regola: "dobbiamo ridurre al minimo e all'essenziale i run sulla board".

Il PC decide gia' tutto quello che puo' decidere. Prima della seduta, sul PC:
- i 31 nomi della tua scheda entrano nel catalogo, in quest'ordine: Altered Beast 1 e 2 ai posti 1 e 2, Samurai al
  posto 23;
- ogni riga del menu, per ogni nome fino a 78 caratteri, e' identica byte per byte a quella di oggi;
- i tre nomi esatti, su un'immagine FAT32 di prova, si leggono e si caricano col loro nome lungo;
- la macchina emulata non cambia (l'Oracolo e i golden restano uguali).

Due cose le sa dire solo la scheda: il tuo occhio sul menu e un avvio del codice nuovo.

VARIANTE (a), RACCOMANDATA: NESSUN AVVIO IN PIU'. La prova sale sull'avvio S1 di R0567 (la sonda USB).
Vale solo se: (1) R0569 ha finito il Gate 3 prima che si costruisca l'immagine di S1; (2) il controllo
check_cck_structure.sh legge SAME sull'immagine F di R0569 (cosi' la regola D-A3.8 non chiede la riga di Spooky
Town); (3) tu accetti una riga in piu' nel foglio di S1 (domanda D3).

  kernel                                  | nome log              | esito da verificare
  ----------------------------------------+-----------------------+------------------------------------------------------
  kernel8-r0567-s1-usbprobe/              | r0567_s1_usbprobe.log | PRIMA tutto S1 come scritto nel suo foglio (desktop di
  (l'immagine di S1, costruita su main    |                       | Workbench 1.3, puntatore, le tue due risposte).
   con R0569 gia' dentro; la cartella ha  |                       | POI, prima di spegnere:
   il suo config.txt con kernel= e il suo |                       |  1. premi F12: il menu si apre;
   SHA256SUMS; Workbench 1.3 nel drive)   |                       |  2. con le frecce trovi i tre titoli: Altered Beast
                                          |                       |     Disk 1 e Disk 2 (prima pagina, in cima) e Samurai
                                          |                       |     (terza pagina); in alto a destra il conto e' "/31";
                                          |                       |  3. su "Altered Beast ... (Disk 1 of 2).adf" premi
                                          |                       |     Invio: compare "Inserting Altered Beast ...", il
                                          |                       |     menu si chiude;
                                          |                       |  4. Ctrl-Amiga-Amiga: parte Altered Beast.
                                          |                       | Mi dici: "tre titoli si/no, Altered Beast parte si/no".
                                          |                       | Nel log: [R0564] catalogue 1..31, nessuna riga
                                          |                       | "not in the catalogue", e la riga del caricamento di
                                          |                       | Altered Beast col nome intero.

  Il verdetto di S1 resta quello di R0567. La riga di R0569 si legge a parte: se il menu sbaglia, S1 non cambia.

VARIANTE (b), SE (a) NON SI PUO': UN AVVIO SUO. E' la forma dell'avvio 1 di R0565, che hai gia' fatto.

  kernel                                  | nome log              | esito da verificare
  ----------------------------------------+-----------------------+------------------------------------------------------
  kernel8-r0569-f-spooky/                 | r0569_f_spooky.log    | 1. Spooky Town fino in fondo col menu MAI aperto: la
  (l'immagine F di R0569, menu acceso,    |                       |    regola L in ogni finestra (lead_min_us >= -5.000 us),
   Spooky Town nel drive; config.txt con  |                       |    throttled 0 (lo legge rule_l_reader.py); tu: nessun
   kernel= e SHA256SUMS)                  |                       |    rallentamento, nessun crepitio.
                                          |                       | 2. poi F12, i tre titoli, Invio su Altered Beast Disk 1,
                                          |                       |    Ctrl-Amiga-Amiga: parte Altered Beast (come sopra).

Rientro, in tutte e due le varianti: la cartella kernel8-r0565-shipped (l'immagine consegnata oggi).

Che cosa decide l'esito (deciso prima):
- tre titoli si, Altered Beast parte si (e, in (b), la regola L tiene): PASSA, R0569 va al congelamento;
- un titolo manca, o Altered Beast non parte: NON PASSA. Si legge il log; il PC ha gia' provato il catalogo, il
  menu e il caricamento, quindi il primo sospetto e' la scheda (il nome sulla scheda diverso da quello del log di
  R0565);
- in (b), la regola L non tiene col menu chiuso: NON PASSA, si torna al Gate 1 (lo spostamento dei dati nella
  memoria e' il sospetto da misurare).

Variante (c), non raccomandata: nessun avvio, congelamento sulle sole prove del PC, come R0566. R0566 non
cambiava nessun byte dell'immagine; R0569 li cambia.
