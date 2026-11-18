# R0564, il menu dei dischetti: foglio di lavoro della seduta sulla scheda

| kernel | nome log | esito da verificare |
|---|---|---|
| **avvio 0.** Prima di tutto **salva la flash dell'RP2040** con il picotool preparato (passi sotto, con `sudo`) e annota lo sha256 del file. **Poi** carica sull'RP2040 il nuovo firmware `aminds_kbd-r0564.uf2` e avvia `kernel8-r0559-shipped.img` (l'immagine di serie di oggi) | `r0564_s0_r0559_newfw.log` | Tastiera, mouse e joystick funzionano come prima. A ogni pressione di **F12**: `kbd_bad_frame` sale di 1 (raramente di 2) e `kbd_seq_gaps` di 1; se tenevi premuto un tasto, viene rilasciato; **nient'altro** (nessun carattere scritto da solo). |
| `kernel8-r0564-h.img` (immagine hash, con il menu) su *Workbench 1.3* | `r0564_h_wb13.log` | Per i **primi 60 secondi** (3.000 field) **non toccare F12**. Poi, **prima dei 3 minuti**: apri la Shell **solo con la tastiera** (passi sotto), scrivi, apri il menu tenendo premuta una lettera, scrivi a menu aperto, **Invio** su un dischetto: deve comparire `this image keeps its diskette`; poi **Esc**. Guarda: **nessuna lettera** scritta a menu aperto appare; nessun tasto resta bloccato; il Caps Lock è d'accordo con quello che vedi. **Non muovere il mouse.** |
| `kernel8-r0564-f-spooky.img` su *Spooky Town* | `r0564_f_spooky.log` | **Non aprire il menu.** Lascia andare fino alla **fine della demo**, circa **t=380**. Dimmi se senti rallentamenti o crepitii, e a che `t`. |
| `kernel8-r0564-p.img` (lo strumento del core 0) su *Spooky Town* | `r0564_p_spooky_menu.log` | A **t=30** premi **F12**; muoviti con le frecce e cambia pagina con Destra/Sinistra fino a **t=45**; poi **Esc**. Guarda il pannello: **si legge? si strappa?** E **dimmi a parole se approvi i caratteri** (il font disegnato da noi). Poi lascia andare fino alla fine. |
| `kernel8-r0564-f-eon.img` su *Eon* (disco A nel drive; il disco B nella cartella dei dischi) | `r0564_f_eon.log` | Quando la demo chiede il **disco 2** (l'icona sullo schermo): **F12**, scegli `Eon (The Black Lotus) B.adf`, **Invio**. Vedi `Inserting ...`, un fermo di circa un secondo, poi il menu si chiude. Dopo circa 2 secondi il disco entra e *Eon* deve arrivare al titolo finale **«EON»**. |

Scritto il 2026-11-18, a Gate 3, sulla specifica R0564 revisione 3 (ADR-0086 e il suo emendamento A1, ratificati). Le immagini vengono tutte dallo stesso commit (sezione «Le immagini»). **Tutti i passi sulla scheda e sull'RP2040 sono tuoi; io non ho collegato, caricato o avviato niente.**

## Le immagini e il firmware

Il main session le mette in `/home/francesco/aminds-target-images/`. Prima di copiare un kernel come `kernel8.img`, controllalo con `sha256sum -c SHA256SUMS`.

| file | cosa è | sha256 |
|---|---|---|
| `kernel8-r0564-h.img` | l'immagine hash con i core e il menu (l'Oracolo sulla scheda), Workbench 1.3 | `99dbd443df97e5c21c9a9aae8cfc981298b1b6c3fd4bde063b27031fc8612f2e` |
| `kernel8-r0564-f-spooky.img` | l'immagine di serie con il menu, disco di accensione `spooky_town_fixed.adf` | `357b3311471501661c41db39196e9075aea743d022f5c5d641c820b7c59b46f9` |
| `kernel8-r0564-p.img` | come sopra più lo strumento del core 0 (`core0-probe=on`), `spooky_town_fixed.adf` | `20156edc27773e000678fabd99100b9ab4316679766d648dc7df7b95d7752f88` |
| `kernel8-r0564-f-eon.img` | l'immagine di serie con il menu, disco di accensione `Eon (The Black Lotus) A.adf` | `80f5d5a080b930fb32820d21c9f1c423f1f46473dbb7b2f8792fffaa74816024` |
| `aminds_kbd-r0564.uf2` | il firmware dell'RP2040 con F12 (il pacchetto HOST) | `d9753901b13fede4865413d4d14fc3426947167b326f2834d4f245cf0adf1e89` |

Costruite dal commit **`5833160eb7502a54757f81a677a760bc079a355c`** con `releases/R0564_Disk_Menu/tests/target/build_r0564_images.sh`.

**Perché due immagini F e non una:** il nome del disco di accensione è fissato nell'immagine (`disk=` nel banner). L'avvio 2 parte da *Spooky Town*, l'avvio 5 da *Eon A*. Il codice è lo stesso.

**Il ritorno indietro:** per il Pi è `kernel8-r0559-shipped.img`, che resta nella cartella per tutta la seduta (sha256 `a0c8f9dc…`). Per l'RP2040 è **il file che salvi all'avvio 0** (sezione «Avvio 0»).

## Prima di iniziare, sulla SD

- `config.txt` di serie e il firmware di sempre (`fw-2026-10-06/`).
- In `/aminds/disks/` ci sono **copie** dei dischi. **Aggiungi**, come copie, `Eon (The Black Lotus) A.adf` e `Eon (The Black Lotus) B.adf` (da `/home/francesco/Amiga_Floppy/`), se non ci sono già: servono all'avvio 5. Gli altri dischi restano come sono.
- Per ogni riga: un **avvio a freddo** e un **file di log nuovo**, con l'UART attaccato **prima** di accendere (senza banner la cattura non decide niente).
- Il menu, all'avvio, stampa il catalogo **in ordine alfabetico**: righe `[R0564] catalogue 1: ...`. È nuovo e voluto.

## Avvio 0: salvare la flash dell'RP2040, poi il nuovo firmware

Il picotool che sa salvare è già pronto: `/home/francesco/aminds-build/picotool-usb/picotool` (v2.3.0, sha256 `772646f13e29…`). Non c'è una regola udev per lui, quindi **ogni comando picotool va con `sudo`**.

1. **Metti l'RP2040 in modalità BOOTSEL:** tieni premuto il pulsante BOOTSEL del Pico mentre colleghi il suo cavo USB al PC; poi lascia il pulsante. Compare un disco `RPI-RP2`. *(Il Pico non deve essere alimentato da un'altra parte mentre lo colleghi.)*
2. **Salva tutta la flash, con verifica:**

   ```
   mkdir -p /home/francesco/aminds-rp2040-backup
   sudo /home/francesco/aminds-build/picotool-usb/picotool save -a -v /home/francesco/aminds-rp2040-backup/rp2040_flash_prima_di_r0564.uf2
   sudo chown francesco: /home/francesco/aminds-rp2040-backup/rp2040_flash_prima_di_r0564.uf2
   sha256sum /home/francesco/aminds-rp2040-backup/rp2040_flash_prima_di_r0564.uf2
   ```

   - `-a` salva **tutta** la flash; `-v` la rilegge e la confronta (dal suo `picotool help save`: «Save all of flash memory», «Verify the data was saved correctly»).
   - **Annota lo sha256** che stampa l'ultimo comando: è il tuo ritorno indietro.
   - Se `save` non va a buon fine, **fermati qui**: non caricare il nuovo firmware senza una copia (la tua Q18 a).
3. **Carica il nuovo firmware:** sempre in BOOTSEL (se il disco `RPI-RP2` non c'è più, ripeti il punto 1), copia `aminds_kbd-r0564.uf2` sul disco `RPI-RP2`. Il Pico si riavvia da solo.
4. Rimetti il Pico al suo posto, come sempre. Avvia `kernel8-r0559-shipped.img` (log `r0564_s0_r0559_newfw.log`).
5. **Le prove:**
   - scrivi qualche riga (anche con le maiuscole), muovi il mouse, usa il joystick: tutto come prima;
   - premi **F12** tre volte, a qualche secondo l'una dall'altra, e una volta **tenendo premuto un tasto** (per esempio `a`): il tasto si rilascia, e non deve comparire nessun carattere strano;
   - aspetta una riga di stato (ogni 5 secondi) dopo l'ultima F12.

**Se l'avvio 0 va male** (un tasto che non va, un carattere fantasma), in quest'ordine:
- carica il firmware ricostruito **senza modifiche** (`f65bab8c…`, `/home/francesco/aminds-build/r0564-gate0-rp2040/aminds_kbd.uf2`) e ripeti l'avvio 0 **senza** premere F12;
- se va male anche così, la causa è il toolchain o lo SDK, non R0564;
- se invece va bene, il firmware di R0564 torna a Gate 3.

In tutti e due i casi, alla fine **rimetti sull'RP2040 il file che hai salvato al punto 2** (in BOOTSEL, copia il `.uf2` su `RPI-RP2`, oppure `sudo .../picotool load -v -x <file>`).

## Avvio 1 (immagine hash, Workbench 1.3): come aprire la Shell solo con la tastiera

Sul PC, Kickstart 1.3 l'ha fatto così (`releases/R0564_Disk_Menu/docs/gate3/host_observation.md`, sezione 2; è la fonte, per la tua decisione «A»):
- **muovere il puntatore:** tieni premuto un tasto **Amiga** (sinistro o destro) e premi una **freccia**. Il primo passo arriva dopo circa mezzo secondo (la ripetizione del tasto), poi accelera. Con **Shift** in più i passi sono grandi e immediati;
- **tasto sinistro del mouse:** **Alt sinistro + Amiga sinistro**;
- **tasto destro del mouse:** **Alt destro + Amiga sinistro**.

**Attenzione:** **non premere Ctrl** insieme a queste combinazioni:
- **Ctrl + Amiga sinistro + Alt sinistro** è il gesto che cambia dischetto;
- **Ctrl + i due Amiga** è il reset.

Sul PC **il doppio clic con la tastiera non è stato provato**. Per aprire un'icona premi due volte, rapidamente, **Alt sinistro + Amiga sinistro** con il puntatore sopra l'icona. Se non si apre, puoi:
- selezionare l'icona (una volta) e scegliere dal menu (tasto destro: Alt destro + Amiga) la voce che la apre;
- oppure, se nemmeno questo va, saltare la Shell e scrivere sullo schermo del Workbench (la tua Q16 b): il confronto sulla scheda e i contatori dimostrano lo stesso che niente di quello che scrivi a menu aperto arriva al guest.

**I passi, in ordine** (dopo i primi 60 secondi, e **finiti prima dei 3 minuti**: verso i 3,5-4 minuti la cattura può rovinarsi, R-UART-RX-DAMAGE):
1. Apri il disco **Workbench1.3** e poi la **Shell**, con la tastiera.
2. Nella Shell scrivi `dir` e Invio.
3. **Tieni premuto `a`**, premi **F12**, poi rilascia `a`. Il pannello appare; nella Shell **non** deve apparire una fila di `a`.
4. A menu aperto scrivi `ciao` e premi **Caps Lock** una volta: **niente** deve arrivare alla Shell.
5. Scegli un dischetto con le frecce e premi **Invio**: il pannello dice `this image keeps its diskette`.
6. Premi **Esc**: il pannello sparisce.
7. Nella Shell scrivi `ciao`. Deve apparire maiuscolo o minuscolo **come dice la luce del Caps Lock** sulla tastiera.
8. Premi ancora Caps Lock, se vuoi, per tornare come prima. Lascia andare ancora una ventina di secondi e spegni.

Le tue risposte per questa riga: «lettere a menu aperto: nessuna / sì», «tasti bloccati: no / sì», «Caps Lock d'accordo: sì / no», «Shell aperta con la tastiera: sì / no (Q16 b)».

## Avvio 4 (lo strumento, Spooky Town): il menu aperto mentre si misura

- La riga di stato esce ogni 5 secondi con `t=`. Premi **F12** quando leggi **t=30** (o appena dopo).
- Fino a **t=45**:
  - **Giù** e **Su** qualche volta;
  - **Destra** e **Sinistra** per cambiare pagina;
  - qualche altro tasto a caso (non deve succedere niente nella demo).
- A **t=45** premi **Esc** e lascia andare la demo fino alla fine.
- **Il font:** guarda bene le lettere del pannello, le maiuscole, le minuscole, i numeri e i trattini bassi (`_`) dei nomi. **Dimmi con parole tue se li approvi**; se qualche carattere non ti piace, dimmi quale. Lo ridisegniamo con la stessa procedura e te lo rimostro (ADR-0086 D5.3).
- Dimmi anche se il pannello **si strappa** o tremola, e se senti rallentamenti o crepitii **mentre il menu è aperto**.

Le tue risposte: «font: approvo / non approvo (quali)», «pannello: si legge sì/no, si strappa sì/no», «rallenta o crepita col menu aperto: no / sì a t≈...».

## Avvio 5 (Eon): cambiare disco con il menu

- Prima: in `/aminds/disks/` ci devono essere **tutti e due** i dischi di Eon (copie). Il catalogo stampato all'avvio li mostra.
- **Aspetta** che la demo chieda il disco 2 (l'icona del disco sullo schermo). **Non cambiare disco prima dell'icona.**
- **F12** → il pannello mostra in alto il disco nel drive: `DF0: Eon (The Black Lotus) A.adf`.
- Con le frecce scegli `Eon (The Black Lotus) B.adf` (la barra arancione) e premi **Invio**:
  1. la riga di stato del pannello dice `Inserting Eon (The Black Lotus) B.adf`;
  2. lo schermo si ferma per circa un secondo (la lettura dalla scheda);
  3. il pannello si chiude da solo;
  4. il drive resta vuoto per 2 secondi, poi il disco B entra.
- *Eon* deve continuare fino al suo titolo finale **«EON»**.

Le tue risposte: «disco B: entrato sì/no», «titolo EON: sì/no», «il fermo: accettabile sì/no».

## Cosa ferma la seduta

In questi casi **non ripetere la riga**: mandami la cattura così com'è.
- un blocco, oppure una riga `FATAL` o `WARNING`;
- `throttled` diverso da `0x00000000`;
- `flip: refused` o `flip: torn`;
- all'avvio 0, un carattere fantasma o un tasto che non va (vedi «Se l'avvio 0 va male»).

Un avvio non valido (disco sbagliato, taglio di corrente, cattura troncata, banner che non corrisponde alla riga) si ripete **una volta**; il secondo non valido è uno stop.

## Come leggo le righe (dopo la seduta, io)

- **Ogni banner dice quale immagine ha girato:** `r0564-h` con `board-hash=on id=`5833160eb7502a54757f81a677a760bc079a355c``; `r0564-f` con `disk=spooky_town_fixed.adf` o `disk=Eon (The Black Lotus) A.adf`; `r0564-p` con `core0-probe=on`. Ogni banner porta anche ` disk-menu=on`. Un banner che non corrisponde rende nulla la cattura.
- **Avvio 0:**
  - i contatori `kbd_bad_frame`, `kbd_seq_gaps` e `kbd_packets` della riga di stato, prima e dopo ogni F12 (ADR-0086 D1.6);
  - la vecchia immagine non conosce il tipo HOST, quindi non stampa `kbd_host`;
  - lo sha256 del file salvato e del firmware caricato vanno nel registro (R-DM-FWHASH).
- **Avvio 1:**
  - `tools/board_compare.sh` sulla cattura intera: deve dire **PASS** su tutti i field, prima e dopo l'apertura del menu;
  - la riga `[R0564] menu opened at field <f>` deve avere `f` > 3.000;
  - `dm_orphan` deve essere 0, a patto che `kbd_seq_gaps` e `in_refused` non siano cambiati (ADR-0086 D2.10);
  - `kbd_host` conta le F12;
  - il `[R0522] disk change NOT taken` dice il disco scelto.
- **Avvio 2: la regola L**, `lead_min_us >= -5000` e `throttled=0` in **ogni** finestra, confrontata con il peggio di F1 (-2.546 µs). Una finestra sotto -5.000 µs col menu mai aperto vuol dire che il costo sta fuori da `fb_on_line`, perché T-ID ha dimostrato `fb_on_line` identica a quella di serie: si torna a Gate 1, con il confronto di tutte le funzioni rifatto sull'immagine (ADR-0086 A1.8).
- **Avvio 4:**
  - la regola L **anche col menu aperto** (la tua «a: sì, anche aperto»): se una finestra da t=30 a t=45 va sotto -5.000 µs, si torna a Gate 1, e l'alternativa registrata è F;
  - il costo misurato del pannello: `C0P_DRAW` a menu aperto contro chiuso. Il calcolo dice +340-375 µs a field con il menu aperto, e 680-750 µs nel field in cui si apre (R-DM-COST);
  - le tue parole sul font.
- **Avvio 5:**
  - le righe `[R0479]` e `[R0529]`: la richiesta, l'espulsione, i 100 field vuoti, l'inserimento di B;
  - `dm_take_late` deve restare 0: se non è 0, il fermo ha mostrato l'ultimo quadro e non quello con `Inserting` (R-DM-STOPFRAME);
  - il titolo «EON» lo dici tu.
