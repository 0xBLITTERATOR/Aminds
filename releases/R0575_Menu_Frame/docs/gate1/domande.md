R0575 (External Drives P4) - Gate 1: le domande per Francesco
==============================================================

Contesto in breve. Hai scelto la variante 1: bordo bianco di 2 pixel, margine interno di 6, pannello 640 x 272, testo 78 colonne x 16 righe, nomi
interi fino a 76 caratteri (66 con "(in DFn)"). La bozza dell'emendamento A5 dell'ADR-0086 e la specifica sono pronte per la revisione cieca
(Gate 2); poi la ratifichi tu. Restano due scelte che sono tue: come si torna indietro, e quanti avvii. L'immagine con la cornice cambia solo quello
che il menu disegna: la macchina, i drive, i testi e i tasti restano come sono.

Domanda 1. Serve un'opzione di compilazione per poter rifare l'immagine di oggi dai sorgenti?
- "a: no, il ritorno indietro è il file kernel8-r0572-shipped.img (Recommended)": la cornice sta nel codice del pannello, che esiste già solo
  nelle immagini con il menu; le immagini senza menu restano identiche byte per byte; quelle con il menu cambiano (è lo scopo). Come per R0569.
  Costo: l'immagine di oggi si rifà solo ricompilando i sorgenti precedenti al merge di R0575, non con un interruttore.
- "b: sì, un'opzione AMINDS_MENU_FRAME, spenta = menu di oggi (byte per byte)": come hai voluto per R0572 (la tua D7 a). Costo: il menu ha un'altra
  forma nel codice (larghezza 80 o 78, geometria e disegno dietro l'opzione, in tutte e due le forme del testo), un'altra immagine da confrontare,
  e la bozza va rivista prima della revisione cieca.

Domanda 2. Quanti avvii alla seduta?
- "a: due, Workbench e Spooky Town (Recommended)": avvio 1 per guardare il menu su Workbench (il blu uguale al pannello, il caso che ti ha fatto
  chiedere il bordo); avvio 2 su Spooky Town con il menu aperto, per leggere la regola L e vedere il bordo sopra un gioco. Il pannello è più alto di 16
  pixel (272 invece di 256) e copre 136 linee invece di 128: il costo calcolato è +21..23 us a quadro, meno dell'1 % (0,7 %) del margine più piccolo letto con il menu
  aperto (3.244 us dal limite di -5.000 us); è un calcolo, non una misura.
- "b: uno solo, Workbench": la regola L con il menu aperto resta calcolata. Se il controllo della struttura (check_cck_structure.sh --verify, al
  Gate 3, sul PC) dà DIFFERS, l'avvio su Spooky Town torna obbligatorio (ADR-0085 A3, D-A3.8). Costo: una lettura in meno, la regola L con il menu
  aperto non misurata sulla scheda.

(2026-11-29: il testo di Domanda 2, come mostrato, diceva circa l'1 % del margine rimasto con il menu aperto (1.894 us); la cifra era sbagliata: 1.894 us = 5.000 - 3.106 us, e -3.106 us era a menu CHIUSO. Con il menu aperto: -1.173 us a t = 35 e -1.756 us a t = 40 (R0564, avvio 4); sull'immagine di serie (R0572, avvio 1, menu aperto dal campo 1887 al 2789, t circa 38-56) il peggiore con il menu aperto è -1.073 us a t = 40, cioè 3.927 us dal limite. Il margine più piccolo con il menu aperto è 3.244 us: l'aumento è lo 0,7 % (1,4 % nel quadro peggiore). Corretto; la nota in docs/gate1/risposte.md dice che cosa cambia. Fixed, not worked around.)
(2026-11-29, Gate 2 attempt 2: la versione di questa nota scritta dopo il tentativo 1 dava come lettura a menu aperto -2.375 us dell'avvio 1 di R0572, e il margine di 2.625 us: anche quella era una finestra a menu CHIUSO (t = 110). La riga della domanda qui sopra è corretta con le cifre giuste. Fixed, not worked around.)
