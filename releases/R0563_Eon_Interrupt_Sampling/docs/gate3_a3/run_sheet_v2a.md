R0563 - foglio di lavoro dell'avvio di RICERCA V2a (un solo avvio)
=================================================================

Data: 2026-11-21. E' un'immagine di RICERCA (Roadmap §6: niente Gate, si puo' buttare). Non e' una release e non cambia nessun testo
ratificato. Serve a una cosa sola: dire se la causa trovata dall'indagine (board_investigation.md) e' quella giusta.

  kernel                                   | nome log                     | esito da verificare
  -----------------------------------------+------------------------------+----------------------------------------------------------------
  kernel8-r0563-x1-f-spooky-v2a/           | r0563_x1_f_spooky_v2a.log    | Spooky Town, immagine F (configurazione consegnata, menu
                                           |                              | attivo). NON aprire il menu (non premere F12). Fino alla FINE
                                           |                              | della demo, circa t=380. Rallentamenti o crepitii? Se si', a
                                           |                              | che t. Poi mandami il log: la regola L la leggo io.

Che cosa e'. A3 com'e' stata provata oggi, con una sola differenza: la funzione derive_ipl e' scritta come in main (prima di A2). Sul PC
l'uscita e' IDENTICA ad A3 (lo stesso flusso di barriera su tutti e cinque i titoli, Oracolo a epsilon = 0). Sulla scheda cambia solo la
forma che il compilatore da' alla funzione del colour clock: ora e' quella dell'immagine di serie.

LA LETTURA, DICHIARATA PRIMA DELL'AVVIO (dal log, con rule_l_reader.py; limite della regola L: lead_min_us >= -5.000 us):
  - CONFERMA: la regola L tiene in OGNI finestra (t=10 sopra -5.000 us, t=120 compresa). La causa e' la forma della funzione; ti
    propongo di ratificare D-A3.8 (domande_a3_8.md, Q1) e il codice della release sara' questo, byte per byte: niente altro avvio.
  - CONFUTA: t=10 sotto -20.000 us. Il costo sta nel ciclo dei passi (il poll e i timbri di A3), non nella funzione del colour clock;
    il progetto torna al Gate 1, se lo scegli tu (domande_a3_8.md, Q3).
  - INCONCLUDENTE: t=10 tra -20.000 e -5.000 us, oppure t=10 dentro e un'altra finestra sotto -5.000 us (domande_a3_8.md, Q4).
  Riferimenti di oggi: A3 t=10 -39.498 us, t=120 -10.525 us; serie (R0564) t=10 -2.258 us, t=120 -2.860 us.

L'immagine (in /home/francesco/aminds-build/r0563-v2a-images/, dal commit f03f8b28 del ramo research-r0563-v2a, un clone pulito):
  kernel8-r0563-x1-f-spooky-v2a/kernel8-r0563-x1-f-spooky-v2a.img
    sha256 3eb38e99475e4151c5eb7b6b574405db2f1ad7f96f47abdaa31c2496e6030ad1 (957.708 byte), nome nel banner r0563v2a-f
  kernel8-r0563-x1-f-spooky-v2a/config.txt
    sha256 bca1bdbf1e32d9f26457d78bba1ba45944de31abf868c1b1b57295b000b9dbd8
  Un SHA256SUMS nella cartella e uno in cima (percorsi relativi). Prima di copiare: nella cartella, sha256sum -c SHA256SUMS.

Come copiarlo sulla SD: copia TUTTI E DUE i file della cartella (il kernel e config.txt) nella partizione di boot e sostituisci il
config.txt che c'e'. Il config.txt e' quello di serie con solo la riga kernel= cambiata; la prima riga e' un commento con il nome
dell'avvio. Se il firmware non accetta il nome lungo (nessun banner sull'UART): rinomina il kernel in kernel8.img e scrivi
kernel=kernel8.img (lo sha256 non cambia). Ritorno indietro: kernel8-r0564-shipped.img (sha256 d47af45f...) con il config.txt di serie.

Tutti i passi sulla scheda sono tuoi. Io non ho collegato, caricato o avviato niente; nella cartella di consegna
(/home/francesco/aminds-target-images/) l'immagine la mette la sessione principale.
