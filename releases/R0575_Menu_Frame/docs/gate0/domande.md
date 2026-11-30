R0575 (External Drives P4, R-XD-FRAME) - Gate 0: le domande per Francesco
==========================================================================

Contesto in breve. Il pannello del menu F12 è un rettangolo di 640 x 256 pixel tutto pieno di testo (80 colonne x 16 righe), senza bordo e
senza margine; i suoi colori sono quelli di Workbench 1.3, quindi su Workbench il pannello e lo sfondo hanno lo stesso blu. Ti ho preparato sul
PC le immagini di tre varianti, fatte con il codice vero del menu e il suo font (solo la cornice è disegnata a parte, perché nel codice non esiste
ancora). Lo sfondo delle immagini è finto (blu di Workbench con due finestre disegnate). Cartella:
releases/R0575_Menu_Frame/docs/gate0/previews/ ; il file da aprire per primo è overview_s1.png (oggi e le tre varianti insieme).
Il bordo è sempre alto 2 pixel (il pannello memorizza ogni riga una volta e la disegna su due righe: un pixel solo non è possibile senza
cambiare questo). Già deciso da te e non richiesto di nuovo: bordo e margine interno; una release a parte; modifica all'ADR-0086 che ratifichi tu;
seduta breve. R0573 non cambia: si unisce prima, R0575 riparte sopra.

Domanda 1. Quale cornice per il menu F12?
- "a: bordo e margine, 78 colonne (Recommended)": variante 1 (var1_s1.png). Bordo di 2 pixel e margine interno di 6 pixel; il pannello
  cresce in altezza da 256 a 272 pixel (lo spazio c è: lo schermo ha 512 righe) e resta largo 640; il testo passa da 80 a 78 colonne, sempre 16 righe e 10 nomi per
  pagina. Costo: un nome entra intero fino a 76 caratteri invece di 78 (66 invece di 68 con il segno "(in DFn)"); il nome più lungo
  misurato sulla tua scheda a R0569 era 71, e ci sta. Funziona anche se il firmware desse solo 640 pixel di larghezza. Memoria: +10.240 byte.
- "b: pannello più grande, testo invariato": variante 2 (var2_s1.png). Bordo di 2 pixel e margine di 6 intorno al testo di oggi, che resta
  identico (80 colonne, nomi interi fino a 78). Il pannello diventa 656 x 272 pixel. Costo: ci sta solo se il firmware concede la larghezza
  piena di 672 pixel (è quella letta sulla scheda nell'ultima seduta, r0572_c3b); con 640 bisognerebbe decidere come ripiegare; più codice
  nel disegno del pannello; memoria +14.592 byte.
- "c: solo bordo sottile": variante 3 (var3_s1.png). Bordo di 2 pixel sui pixel esterni del pannello, nessun margine, nessuna colonna persa.
  Costo: il bordo copre il testo che arriva ai margini: la riga più alta delle lettere della riga delle schede (F1 DF0 ... ), il lato
  sinistro della prima lettera di "DF0:" e di "F1-F4 drive", le code di g, j, p, q, y nella riga di aiuto. Non è il margine che chiedevi.

Domanda 2. Di che colore è il bordo? (colours_V1_s1.png li mostra su blu Workbench, nero e chiaro)
- "a: bianco (Recommended)": il colore del testo, nessun colore nuovo. Si vede bene su blu e nero; su uno sfondo molto chiaro si vede poco.
- "b: arancione": il colore della barra del cursore e della scrittura sul drive. Si vede bene su blu e nero, ma è lo stesso colore che
  segnala selezione e scrittura: può confondere.
- "c: blu scuro dei separatori": quasi nero. Si vede su sfondo chiaro, poco su Workbench, per nulla su nero.
Se vuoi un altro colore, scrivilo: costerebbe un colore in più nella tavolozza del pannello (oggi quattro).

Domanda 3. Quanto margine interno? (conta per le varianti 1 e 2; margins_V1_s1.png)
- "a: 6 pixel (Recommended)": bordo più margine = 8 pixel per lato, cioè una casella di testo. Variante 1: 78 colonne; variante 2: nessuna
  colonna persa.
- "b: 2 pixel": più stretto. Variante 1: 79 colonne (nomi interi fino a 77).
- "c: 10 pixel": più largo. Variante 1: 77 colonne (nomi interi fino a 75).
Se scegli la variante 3 questa domanda non conta.
