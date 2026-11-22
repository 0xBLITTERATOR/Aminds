R0565 - FOGLIO DI LAVORO DELLA SEDUTA (Gate 4, solo Francesco)
================================================================

Data: 2026-11-22. Proposta del Gate 3: DUE avvii invece di tre, con le prove sotto. Le tre righe della tua Q9 a restano tutte;
nessuna riga che il PC non puo' decidere e' tolta. Decidi tu se accettare l'unione (la sessione principale te lo chiede).

  kernel                                         | nome log               | esito da verificare
  -----------------------------------------------+------------------------+---------------------------------------------------------------
  kernel8-r0565-c1-f-spooky/                     | r0565_c1_f_spooky.log  | PARTE 1 (riga 1, Spooky Town, regola L): NON aprire il menu
  (immagine F: configurazione consegnata,        |                        | fino alla FINE della demo (circa t=380). Rallentamenti o
   menu attivo, Spooky Town nel drive)           |                        | crepitii? Se si', a che t. La regola L la leggo io dal log
                                                 |                        | (lead_min_us >= -5.000 us in ogni finestra fino a F12,
                                                 |                        | ratio 100, throttled 0). Dopo t=5: "aw: fields=" 249 o 250.
                                                 |                        | PARTE 2 (riga 3, Shinobi): F12, scegli l'ADF di Shinobi
                                                 |                        | (deve essere sulla scheda SD), chiudi il menu, poi
                                                 |                        | Ctrl + Amiga sinistro + Amiga destro (sulla tua tastiera
                                                 |                        | l'Amiga destro e' il tasto Menu) per il reset. Con la
                                                 |                        | TASTIERA: un tasto dopo il titolo, il gioco non si blocca.
                                                 |                        | Con il JOYSTICK (porta 2): fuoco sul titolo, "MISSION ONE",
                                                 |                        | il ninja va a destra e a sinistra, il tempo scende.
  kernel8-r0565-c2-h-wb13/                       | r0565_c2_h_wb13.log    | (riga 2, Oracolo sulla scheda): Workbench 1.3, immagine H
  (immagine H: hash della scheda, menu attivo,   |                        | (hash). Lascialo andare almeno fino a t=200; non aprire il
   Workbench 1.3 nel drive)                      |                        | menu. board_compare lo faccio io sul log: PASS su tutti i
                                                 |                        | field. Dopo t=5: "aw: fields=" 249 o 250. Immagine stabile,
                                                 |                        | suono continuo.

PERCHE' DUE AVVII (le prove sono nel codice e nelle sedute di R0563/R0564)
- Regola L e Oracolo NON possono stare nello stesso avvio. L'Oracolo legge la cattura dell'immagine H (AMINDS_BOARD_HASH,
  src/hal/rpi4/CMakeLists.txt:643): solo lei scrive gli hash che board_compare confronta. La regola L va letta sull'immagine F,
  il codice che si consegna: l'immagine H spegne il core del flip (la ricetta di R0556) e aggiunge l'hashing di ogni barriera,
  quindi la forma del codice e il carico per riga sono diversi, e D-A3.8 chiede la riga di Spooky Town proprio per la forma del
  codice consegnato (check_cck_structure.sh legge DIFFERS, sotto).
- Shinobi PUO' stare nell'avvio 1. L'immagine F ha il menu F12 e accetta il cambio di disco (R0564: con il menu Eon e' passato dal
  disco A al disco B, avvio congiunto 1). Il reset da tastiera esiste: Ctrl + Amiga + Amiga manda il pacchetto RESET dal firmware
  RP2040 (firmware/rp2040/src/am_keymap.c; il suo test: "exactly one RESET"), e la scheda lo prende (/KBRST, main.c ks_kbrst_prime).
  Il codice dell'immagine F di Spooky Town e' quello dell'immagine consegnata: cambia solo il disco d'accensione (misurato su queste
  immagini: 1.363 funzioni su 1.370 identiche; le altre 7 differiscono solo per piccoli spostamenti di dati, il nome del disco).
- Shinobi NON puo' stare nell'avvio 2: l'immagine H rifiuta il cambio di disco ("[R0522] disk change NOT taken - the hash image keeps
  the power-on diskette (ADR-0070 D1)", main.c), e una cattura hash con il disco cambiato non si confronterebbe.
- Il segno dei campi da 313 righe ("aw: fields=249/250") si legge in tutti e due gli avvii: la riga di stato e' stampata da tutte le
  immagini (main.c, " aw: fields=", fuori da ogni #ifdef).
- I rischi dell'unione, detti: (a) le finestre della regola L dopo F12 e dopo il reset sono di Shinobi, non di Spooky Town; le leggo fino
  all'apertura del menu e le altre le riporto senza giudicarle; (b) Shinobi parte da un reset a caldo (Ctrl-Amiga-Amiga), non
  dall'accensione con Shinobi nel drive come diceva la riga 3 della specifica: se Shinobi va male solo dopo il reset a caldo, quella riga
  si rifa' con un avvio suo.
- La specifica metteva l'Oracolo (riga 2) sull'immagine consegnata; l'Oracolo ha bisogno dell'immagine H (sopra), come nelle sedute di
  R0563 e R0564. L'immagine consegnata e' costruita e tenuta per il congelamento, non si avvia.

LE IMMAGINI (in /home/francesco/aminds-build/r0565-images/, dal commit e13c1f39; la consegna la fa la sessione principale):
  kernel8-r0565-c1-f-spooky.img  eb4cfcf46d3fb0e70bc9a95151436349eed71ab2685ff4fb758cf14dcb5c4de7  (config.txt 293a089b...)
  kernel8-r0565-c2-h-wb13.img    950a944db1882691b563b94b4d67a752c14dc7e6f4b3a8707c6b835ca0cc9cac  (config.txt 8b65111d...)
  kernel8-r0565-shipped.img      62080c2b2f6f235ec114714e42d8bf708df23f51cac003711f53e6e19f308208  (non si avvia in questa seduta)
check_cck_structure.sh sull'immagine consegnata (e sulla F di Spooky Town, stesso codice): DIFFERS, quindi la riga della regola L su
Spooky Town e' obbligatoria (D-A3.8). Dettagli nel record (docs/gate3_record.md, sezioni 10 e 12).
Rientro: kernel8-r0563-shipped.img con il config.txt di serie.

Tutti i passi sulla scheda sono tuoi. Io non ho collegato, caricato o avviato niente.
