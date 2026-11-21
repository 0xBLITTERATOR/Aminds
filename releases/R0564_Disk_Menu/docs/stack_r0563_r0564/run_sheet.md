# Seduta unica R0563 + R0564 (la pila): foglio di lavoro

| kernel | nome log | esito da verificare |
|---|---|---|
| **avvio 0.** Prima **salva la flash dell'RP2040** (passi sotto, con `sudo`) e annota lo sha256. Poi carica `aminds_kbd-r0564.uf2` e avvia `kernel8-r0559-shipped.img` (l'immagine di serie di oggi) | `stack_c0_fw_r0559.log` | Tastiera, mouse e joystick come prima. A ogni **F12**: `kbd_bad_frame` +1 (raramente +2), `kbd_seq_gaps` +1; un tasto tenuto premuto si rilascia; **nient'altro**, nessun carattere scritto da solo. |
| `kernel8-stack-c1-f-eon.img` | `stack_c1_f_eon.log` | **Eon**, disco A. **Verso 1:40-1:44:** c'è la **testa di lupo poligonale**? C'è lo **stormo di uccelli in basso**? Poi, all'**icona rossa "2"**: **F12**, scegli `Eon (The Black Lotus) B.adf`, **Invio**. Vedi `Inserting ...`, un fermo di circa un secondo, il menu si chiude; dopo circa 2 s il disco B entra. *Eon* arriva al titolo **«EON»**. Musica e immagine insieme. |
| `kernel8-stack-c2-f-spooky.img` | `stack_c2_f_spooky.log` | **Spooky Town**. **Non aprire il menu.** Fino alla **fine della demo**, circa t=380. Rallentamenti o crepitii? Se sì, a che `t`. Ascolta bene **t=152-158** e **t=207-210**. |
| `kernel8-stack-c3-p-spooky.img` | `stack_c3_p_spooky.log` | **Spooky Town** con lo strumento del core 0. A **t=30** premi **F12**; frecce e Destra/Sinistra fino a **t=45**; poi **Esc**. Il pannello **si legge? si strappa?** **Approvi i caratteri** (il font disegnato da noi)? Poi lascia andare fino alla fine. |
| `kernel8-stack-c4-h-wb13.img` | `stack_c4_h_wb13.log` | **Workbench 1.3**, immagine hash con il menu. **Primi 60 secondi: non toccare F12.** Poi, **entro i 3 minuti**: Shell **solo con la tastiera**, F12 con una lettera tenuta, scrivi a menu aperto, **Invio** su un dischetto (`this image keeps its diskette`), **Esc**, Caps Lock (passi sotto). **Non muovere il mouse.** Spegni al più tardi a **t=205**. |
| `kernel8-stack-c5-f-sota.img` | `stack_c5_f_sota.log` | **State of the Art**, fino a **t=260**: come al solito. Musica e immagine restano insieme. |
| `kernel8-stack-c6-f-capricorn.img` | `stack_c6_f_capricorn.log` | **Capricorn One**, fino a **t=250**: come al solito. **All'inizio, verso t=4-5:** un solo campo con un confine bianco/nero spostato di poco. Dimmi solo se lo vedi. |
| `kernel8-stack-c7-f-wb13.img` | `stack_c7_f_wb13.log` | **Workbench 1.3**, fino a **t=200**: come al solito. Il **puntatore del mouse** è a posto? *(Ti propongo di saltarla: vedi «Una riga che forse non serve».)* |
| `kernel8-stack-c8-h-sota.img` | `stack_c8_h_sota.log` | Non guardare niente: fino a **3.100 righe `[BH]`**. |
| `kernel8-stack-c9-h-capricorn.img` | `stack_c9_h_capricorn.log` | Non guardare niente: fino a **t=205**, con almeno **4.700 righe `[BH]`**. |

**Cosa c'è nella pila.** R0563 è la regola nuova del 68000 (CC-41, la tua ratifica del 2026-11-18): dopo la scrittura di un registro di interrupt, il 68000 se ne accorge un'istruzione dopo. Su *Eon* rimette in orario la parte del lupo. R0564 è il menu dei dischetti con F12. R0564 è sopra R0563, come hai scelto: **«a: pila unica (Recommended)»**. Così le due release si provano in **una seduta di 10 avvii**, invece di 8 + 5.

**Perché una riga basta per due release.** R0564 cambia solo il codice della scheda (il menu), non la macchina. Sul PC l'uscita della pila, a menu chiuso, è **identica byte per byte** a quella di R0563 da solo, su tutti e cinque i titoli. Quindi ogni riga legge R0563 e, sulla stessa immagine, il menu di R0564.

**Le immagini sono nella cartella di consegna** `/home/francesco/aminds-target-images/`, con `SHA256SUMS` (copiate dalla sessione principale da `/home/francesco/aminds-build/stack-r0563-r0564-images/`, sha256 controllati; della seduta precedente resta solo `kernel8-r0559-shipped.img`, che serve all'avvio 0 e come ritorno indietro). Prima di copiare un kernel come `kernel8.img`, controllalo con `sha256sum -c SHA256SUMS`. Vengono tutte da un clone pulito dello stesso commit (sezione «Le immagini»).

**Tutti i passi sulla scheda e sull'RP2040 sono tuoi.** Io non ho collegato, caricato o avviato niente.

## Prima di iniziare, sulla SD

- `config.txt` di serie e il firmware di sempre (`fw-2026-10-06/`).
- In `/aminds/disks/` ci sono **copie** dei dischi. Per *Eon* servono **tutti e due**, come copie: `Eon (The Black Lotus) A.adf` e `Eon (The Black Lotus) B.adf` (da `/home/francesco/Amiga_Floppy/`). Gli altri dischi restano come sono.
- Per ogni riga: un **avvio a freddo** e un **file di log nuovo**, con il nome della tabella. Attacca l'UART **prima** di accendere: senza banner la cattura non decide niente.
- All'avvio il menu stampa il catalogo **in ordine alfabetico** (righe `[R0564] catalogue 1: ...`). È nuovo e voluto.
- **Il ritorno indietro:** per il Pi è `kernel8-r0559-shipped.img` (sha256 `a0c8f9dc…`), che resta nella cartella per tutta la seduta. Per l'RP2040 è **il file che salvi all'avvio 0**.

## Avvio 0: salvare la flash dell'RP2040, poi il nuovo firmware

**Perché:** il menu si apre con F12, e F12 arriva al Pi solo con il nuovo firmware. Prima di cambiarlo, salviamo quello che c'è: è il tuo ritorno indietro. Questo avvio è identico a quello del foglio di R0564: il firmware è lo stesso file, byte per byte.

Il picotool che sa salvare è pronto: `/home/francesco/aminds-build/picotool-usb/picotool` (v2.3.0). Non ha una regola udev, quindi **ogni comando picotool va con `sudo`**.

1. **Modalità BOOTSEL:** tieni premuto il pulsante BOOTSEL del Pico mentre colleghi il suo cavo USB al PC; poi lascia il pulsante. Compare il disco `RPI-RP2`. Il Pico non deve essere alimentato da un'altra parte mentre lo colleghi.
2. **Salva tutta la flash, con verifica:**

   ```
   mkdir -p /home/francesco/aminds-rp2040-backup
   sudo /home/francesco/aminds-build/picotool-usb/picotool save -a -v /home/francesco/aminds-rp2040-backup/rp2040_flash_prima_di_r0564.uf2
   sudo chown francesco: /home/francesco/aminds-rp2040-backup/rp2040_flash_prima_di_r0564.uf2
   sha256sum /home/francesco/aminds-rp2040-backup/rp2040_flash_prima_di_r0564.uf2
   ```

   - `-a` salva **tutta** la flash; `-v` la rilegge e la confronta.
   - **Annota lo sha256** dell'ultimo comando.
   - Se `save` non va a buon fine, **fermati qui**: niente firmware nuovo senza una copia (la tua Q18 a).
3. **Carica il nuovo firmware:** sempre in BOOTSEL (se `RPI-RP2` non c'è più, ripeti il punto 1), copia `aminds_kbd-r0564.uf2` sul disco `RPI-RP2`. Il Pico si riavvia da solo.
4. Rimetti il Pico al suo posto. Avvia `kernel8-r0559-shipped.img` (log `stack_c0_fw_r0559.log`).
5. **Le prove:**
   - scrivi qualche riga (anche maiuscole), muovi il mouse, usa il joystick: tutto come prima;
   - premi **F12** tre volte, a qualche secondo l'una dall'altra, e una volta **tenendo premuto un tasto** (per esempio `a`): il tasto si rilascia, nessun carattere strano;
   - aspetta una riga di stato (ogni 5 secondi) dopo l'ultima F12.

**Se l'avvio 0 va male** (un tasto che non va, un carattere fantasma), in quest'ordine:
- carica il firmware ricostruito **senza modifiche** (`f65bab8c…`, `/home/francesco/aminds-build/r0564-gate0-rp2040/aminds_kbd.uf2`) e ripeti l'avvio 0 **senza** premere F12;
- se va male anche così, la causa è il toolchain o lo SDK, non R0564;
- se va bene, il firmware di R0564 torna a Gate 3.

In tutti e due i casi, alla fine **rimetti il file salvato al punto 2** (in BOOTSEL copia il `.uf2` su `RPI-RP2`, oppure `sudo .../picotool load -v -x <file>`). **La seduta si ferma qui**: le righe 1-9 hanno bisogno di F12.

## Avvio 1 (Eon): la testa di lupo, poi il disco B dal menu

**Perché:** è la riga che accetta **tutte e due** le release. Il lupo è la ragione di R0563. Il cambio di disco dal menu è la ragione di R0564.

- **Non aprire il menu prima dell'icona.** Prima guarda la parte del lupo.
- **Verso 1:40-1:44:** la **testa di lupo poligonale** e lo **stormo di uccelli in basso**. Prima di R0563 qui mancavano.
- **Aspetta l'icona rossa "2"** (la demo chiede il disco 2). **Non cambiare disco prima.**
- **F12:** in alto il pannello mostra il disco nel drive, `DF0: Eon (The Black Lotus) A.adf`.
- Con le frecce scegli `Eon (The Black Lotus) B.adf` (la barra arancione) e premi **Invio**:
  1. la riga di stato del pannello dice `Inserting Eon (The Black Lotus) B.adf`;
  2. lo schermo si ferma per circa un secondo (la lettura dalla scheda);
  3. il pannello si chiude da solo;
  4. il drive resta vuoto per 2 secondi, poi entra il disco B.
- *Eon* continua fino al titolo finale **«EON»**.
- **Non usare il gesto Ctrl + Amiga sinistro + Alt sinistro** in questa riga: il foglio di R0563 lo usava, ma qui il cambio si prova dal menu.

## Avvio 2 (Spooky Town, menu mai aperto): la regola L e le tue orecchie

**Perché:** due cose in una riga. (1) La regola L sull'immagine di serie, con il menu **dentro** ma **chiuso**: R0563 aggiunge un piccolo lavoro a ogni istruzione, e R0564 ha cambiato la disposizione del codice nell'immagine. (2) Le tue orecchie sui punti dove l'audio sul PC è cambiato.

- **Non premere F12**, per tutta la riga.
- Lascia andare fino alla **fine della demo**, circa **t=380**.
- Sul PC l'audio cambia in piccoli punti. I più lunghi sono a **t=152-158** e **t=207-210** (al massimo mezzo secondo): le note partono qualche microsecondo prima o dopo, perché il 68000 prende certi interrupt un'istruzione dopo. Se lì senti qualcosa di strano, dimmelo.
- A **t=212** cambia una sola riga di un solo campo (20 ms) al cambio di scena: non si vede.

## Avvio 3 (lo strumento del core 0, Spooky Town): il menu aperto mentre si misura

**Perché:** la regola L **anche col menu aperto** (la tua «a: sì, anche aperto»), il costo del pannello misurato (R-DM-COST), e il tuo giudizio sul font.

- La riga di stato esce ogni 5 secondi con `t=`. Premi **F12** quando leggi **t=30** (o appena dopo).
- Fino a **t=45**: **Giù** e **Su** qualche volta; **Destra** e **Sinistra** per cambiare pagina; qualche altro tasto a caso (nella demo non deve succedere niente).
- A **t=45** premi **Esc** e lascia andare la demo fino alla fine.
- **Il font:** guarda le lettere del pannello: maiuscole, minuscole, numeri, i trattini bassi (`_`) dei nomi. **Dimmi con parole tue se li approvi.** Se un carattere non ti piace, dimmi quale: lo ridisegniamo con la stessa procedura e te lo rimostro (ADR-0086 D5.3).
- Dimmi se il pannello **si strappa** o tremola, e se senti rallentamenti o crepitii **mentre il menu è aperto**.
- Una cosa nota (specifica R0564 rev. 3, sezione 14 punto 5): dopo un rifiuto, Esc e poi F12, il pannello mostra di nuovo il vecchio testo del rifiuto. È il testo letterale dell'ADR. Dimmi se ti va bene.

## Avvio 4 (immagine hash, Workbench 1.3): il menu con la tastiera e l'Oracolo sulla scheda

**Perché:** due prove in una. (1) L'Oracolo di R0563 sulla scheda: l'hash di ogni campo deve essere uguale a quello del PC. (2) La prova d'ingresso di R0564: niente di quello che scrivi a menu aperto arriva all'Amiga. Il confronto con il PC le controlla tutte e due, prima e dopo l'apertura del menu.

**Come muoversi solo con la tastiera** (Kickstart 1.3 sul PC, `releases/R0564_Disk_Menu/docs/gate3/host_observation.md`, sezione 2):
- **muovere il puntatore:** tieni premuto un tasto **Amiga** (sinistro o destro) e premi una **freccia**. Il primo passo arriva dopo circa mezzo secondo, poi accelera. Con **Shift** in più i passi sono grandi e immediati;
- **tasto sinistro del mouse:** **Alt sinistro + Amiga sinistro**;
- **tasto destro del mouse:** **Alt destro + Amiga sinistro**.

**Attenzione, non premere Ctrl** con queste combinazioni: **Ctrl + Amiga sinistro + Alt sinistro** cambia dischetto; **Ctrl + i due Amiga** è il reset.

Sul PC **il doppio clic con la tastiera non è stato provato**. Per aprire un'icona premi due volte, rapidamente, **Alt sinistro + Amiga sinistro** con il puntatore sopra. Se non si apre:
- seleziona l'icona (una volta) e scegli dal menu (tasto destro: Alt destro + Amiga) la voce che la apre;
- se nemmeno questo va, salta la Shell e scrivi sullo schermo del Workbench (la tua Q16 b): il confronto e i contatori dimostrano lo stesso che niente arriva all'Amiga.

**I passi, in ordine.** Dopo i primi 60 secondi; **finiti entro i 3 minuti**, perché verso 3,5-4 minuti la cattura può rovinarsi (R-UART-RX-DAMAGE):
1. Apri il disco **Workbench1.3** e poi la **Shell**, con la tastiera.
2. Nella Shell scrivi `dir` e Invio.
3. **Tieni premuto `a`**, premi **F12**, poi rilascia `a`. Il pannello appare; nella Shell **non** deve apparire una fila di `a`.
4. A menu aperto scrivi `ciao` e premi **Caps Lock** una volta: **niente** deve arrivare alla Shell.
5. Scegli un dischetto con le frecce e premi **Invio**: il pannello dice `this image keeps its diskette`.
6. Premi **Esc**: il pannello sparisce.
7. Nella Shell scrivi `ciao`. Deve apparire maiuscolo o minuscolo **come dice la luce del Caps Lock**.
8. Premi ancora Caps Lock, se vuoi, per tornare come prima. Lascia andare una ventina di secondi e spegni, **al più tardi a t=205**.

**Non muovere il mouse** in questa riga.

## Avvii 5-7 (le immagini di serie sui tre titoli) e 8-9 (l'Oracolo)

- **5, 6, 7:** guarda e ascolta come al solito. Il menu c'è ma **non lo apri**. Sul PC ogni titolo cambia di poco con R0563 (sezione «La tua regola»), quindi il tuo occhio serve.
- **8, 9:** non guardare niente. Servono solo le righe `[BH]` per il confronto con il PC. Non premere F12.

## La tua regola dei titoli già passati sulla scheda

La regola: «quando sul PC le immagini sono identiche saltiamo il test sulla board». Salto una riga se, sul PC, immagini e suono di quel titolo sono **uguali** a una versione già passata sulla scheda.

**Il confronto giusto è con R0559 di serie** (l'ultima passata sulla scheda), perché R0563 da solo non è mai stato provato sulla scheda. La pila sul PC è uguale a R0563 da solo; R0563 da solo è diverso da R0559. Quindi **la regola non toglie nessuna riga**:
- ***Eon*:** mai passato sulla scheda con questa regola. È il motivo di R0563, e il cambio dal menu è il motivo di R0564.
- ***Spooky Town*:** sul PC cambiano l'audio in 321 campi e un'immagine (campo 10608). E la riga serve comunque per la regola L, che si misura solo sulla scheda.
- ***State of the Art*:** cambia un campo, il 4008 (due colour clock fuori dallo schermo).
- ***Capricorn One*:** cambia un campo, il 219.
- ***Workbench 1.3*:** l'audio cambia in 68 campi (solo silenzio spostato tra campi vicini).

Il menu di R0564 non cambia niente sul PC, ma cambia il codice della scheda. Anche per questo nessuna riga F si può saltare per regola: la regola L dell'avvio 2 è l'unica prova che il codice nuovo non rallenta la scheda.

## Una riga che forse non serve: l'avvio 7 (F Workbench 1.3)

**Te lo propongo, non lo tolgo io.** Rispondi «avvio 7: salta» oppure «avvio 7: tieni».

**Perché si potrebbe saltare:**
- l'avvio 4 fa girare **lo stesso titolo** con la stessa macchina, e il confronto con il PC controlla **ogni campo**, immagine e suono, meglio dell'occhio;
- nell'avvio 4 vedi già il Workbench e il puntatore, che muovi con la tastiera;
- la presentazione di serie (il core del flip, il taglio) è la stessa in tutte le immagini F, e la provano gli avvii 1, 2, 5 e 6.

**Perché si potrebbe tenere:**
- l'immagine F di Workbench 1.3 è **quella che diventerebbe di serie** al congelamento (come `kernel8-r0559-shipped.img`). Tenerla vuol dire avere provato sulla scheda proprio il file che si consegna;
- l'avvio 4 non usa il core del flip (è l'immagine hash), e lì non muovi il mouse.

Se la salti, la seduta è di **9 avvii** (0-6, 8, 9), e la riga saltata passa al registro, come a R0557.

## Cosa ferma la seduta

**Non ripetere la riga**: mandami la cattura così com'è.
- un blocco, oppure una riga `FATAL` o `WARNING`;
- `throttled` diverso da `0x00000000`;
- `flip: refused` o `flip: torn`;
- all'avvio 0, un carattere fantasma o un tasto che non va (vedi «Se l'avvio 0 va male»).

Un avvio non valido (disco sbagliato, taglio di corrente, cattura troncata, banner che non corrisponde alla riga) si ripete **una volta**; il secondo non valido è uno stop.

## Le tue risposte, con parole tue

Scrivile dopo l'avvio 7 (o dopo il 6, se lo salti). Gli avvii 8 e 9 non chiedono niente.

0. Avvio 0: tastiera, mouse e joystick come prima? Caratteri strani con F12? Lo sha256 del file salvato.
1. *Eon*: la testa di lupo e lo stormo in basso ci sono? Il disco B è entrato dal menu? Il titolo «EON»? Il fermo di un secondo è accettabile?
2. *Spooky Town* (menu chiuso): rallentamenti o crepitii? Se sì, a che `t`. Qualcosa di strano a t=152-158 o t=207-210?
3. *Spooky Town* (menu aperto): font: approvo / non approvo (quali)? Il pannello si legge? Si strappa? Rallenta o crepita col menu aperto (a che `t`)? Il vecchio testo del rifiuto, ti va bene?
4. *Workbench 1.3* (hash): lettere a menu aperto: nessuna / sì? Tasti bloccati: no / sì? Caps Lock d'accordo: sì / no? Shell aperta con la tastiera: sì / no (Q16 b)?
5. *State of the Art*: musica e immagine insieme?
6. *Capricorn One*: vedi il campo spostato all'inizio? Il resto come al solito?
7. *Workbench 1.3* (serie): come al solito? Il puntatore? (Oppure: «avvio 7: salta».)

Se le tue parole non rientrano in un punto, ti chiedo quale intendi. Non le interpreto.

## Come leggo le righe (dopo la seduta, io)

- **Ogni banner dice quale immagine ha girato.** `stack6364-f` per le righe F, con `disk=` del titolo; `stack6364-p` con `core0-probe=on`; `stack6364-h` con `board-hash=on id=19ac53116cc0d6dbfc33d03cbad445e12ec26ab9`. Ogni banner porta ` disk-menu=on`. Un banner che non corrisponde rende nulla la cattura.
- **Righe F e P, le righe di stato:** nessun `FATAL` o `WARNING`, `throttled=0`; `fmis`, `late` (del flip), `early`, `mix`, `fskip`, `fancbad` e `fstall` a 0; `ratio=100` dopo t=30 sui tre titoli di accettazione.
- **Righe H (4, 8, 9), l'Oracolo sulla scheda:** `bash tools/board_compare_exit.sh <cattura> <ROM> "<ADF>"` con gli strumenti di `build-stack-cmp`, costruiti dallo stesso commit delle immagini (`refexport_new --version` = `19ac53116cc0d6dbfc33d03cbad445e12ec26ab9`). L'hash di ogni campo della scheda deve essere uguale a quello del PC. L'hash contiene anche i campi nuovi di R0563, e sul PC l'Oracolo è esatto.
- **Avvio 0:** i contatori `kbd_bad_frame`, `kbd_seq_gaps` e `kbd_packets` prima e dopo ogni F12 (ADR-0086 D1.6). La vecchia immagine non conosce il tipo HOST, quindi non stampa `kbd_host`. Lo sha256 del file salvato e quello del firmware vanno nel registro (R-DM-FWHASH).
- **Avvio 1 (Eon):**
  - un «sì» al lupo e allo stormo è l'accettazione di R0563 sulla scheda; un «no» torna a te con la cattura;
  - le righe `[R0479]` e `[R0529]`: la richiesta, l'espulsione, i 100 field vuoti, l'inserimento di B;
  - `dm_take_late` deve restare 0: se non è 0, il fermo ha mostrato l'ultimo quadro e non quello con `Inserting` (R-DM-STOPFRAME);
  - il titolo «EON» lo dici tu.
- **Avvio 2 (Spooky Town, menu chiuso): la regola L** (`releases/R0558_Spooky_Core0/tests/target/rule_l_reader.py`, il lettore di R0558, non cambiato): in **ogni** finestra `lead_min_us >= -5000`, `ratio=100`, `throttled=0`. Il riferimento è la lettura F1 di R0559: il peggio a -2.546 µs (t=315).
  - **Se la regola L non passa, la pila non mi dice quale delle due release è la causa.** Le due cause possibili: il costo di R0563 a ogni istruzione (sul PC circa 0 % su *Spooky Town*, G2 C-10: torna a te con i numeri) e la disposizione del codice cambiata da R0564 (T-ID prova solo `fb_on_line`, ADR-0086 A1.8: torna a Gate 1). Ti propongo allora un avvio per ciascuna, con le immagini già pronte e separate: `kernel8-r0563-f-spooky.img` e `kernel8-r0564-f-spooky.img`. È una tua decisione.
- **Avvio 3 (strumento, menu aperto):**
  - la regola L **anche col menu aperto**. Se una finestra da t=30 a t=45 va sotto -5.000 µs, e l'avvio 2 è passato, la causa è il pannello: R0564 torna a Gate 1, e l'alternativa registrata è F;
  - il costo misurato del pannello: `C0P_DRAW` a menu aperto contro chiuso. Il calcolo dice +340-375 µs a field con il menu aperto, e 680-750 µs nel field in cui si apre (R-DM-COST);
  - le tue parole sul font.
- **Avvio 4 (hash, Workbench 1.3):**
  - `tools/board_compare_exit.sh` sulla cattura intera: deve dire **PASS** su tutti i field, prima e dopo l'apertura del menu (gli ingressi `[BI]` della scheda vengono rifatti sul PC);
  - la riga `[R0564] menu opened at field <f>` deve avere `f` > 3.000;
  - `dm_orphan` deve essere 0, a patto che `kbd_seq_gaps` e `in_refused` non siano cambiati (ADR-0086 D2.10);
  - `kbd_host` conta le F12;
  - il `[R0522] disk change NOT taken` dice il disco scelto.
- **Avvii 5, 6, 7:** le righe di stato come sopra, e le tue parole.
- **Avvii 8, 9:** `tools/board_compare_exit.sh`: PASS su tutti i field (8: almeno 3.100 righe `[BH]`; 9: almeno 4.700).

## Le immagini

Costruite dal commit **`19ac53116cc0d6dbfc33d03cbad445e12ec26ab9`** del ramo `stack-r0563-r0564`, con `releases/R0564_Disk_Menu/tests/target/build_stack_r0563_r0564_images.sh`, in un clone pulito. Ogni immagine ha un solo disco di accensione, scritto nell'immagine (`disk=` nel banner): per questo ci sono cinque immagini F.

| file | avvio | cosa è | sha256 |
|---|---|---|---|
| `aminds_kbd-r0564.uf2` | 0 | il firmware dell'RP2040 con F12 (il pacchetto HOST) | `d9753901b13fede4865413d4d14fc3426947167b326f2834d4f245cf0adf1e89` |
| `kernel8-stack-c1-f-eon.img` | 1 | di serie con il menu, disco di accensione `Eon (The Black Lotus) A.adf` | `a85a97d76292faa01ce6e27629d868b263752c2d350d0520dc69a4e1df248d96` |
| `kernel8-stack-c2-f-spooky.img` | 2 | di serie con il menu, `spooky_town_fixed.adf` | `8b67cbf7dc6011acbf6131aab142cb8b58c520604dc06adcb3b796607f19ba4b` |
| `kernel8-stack-c3-p-spooky.img` | 3 | come sopra più lo strumento del core 0 (`core0-probe=on`), `spooky_town_fixed.adf` | `0b1dbea37434a5922dbac48a5add6ab67cf193636245bc74ee8aea62912b2ea8` |
| `kernel8-stack-c4-h-wb13.img` | 4 | hash con i core e il menu (l'Oracolo sulla scheda), `Wb13_1.adf` | `6f66a122d456faa989e553847b8c10486acd13e1f3da3738df604880072d37bd` |
| `kernel8-stack-c5-f-sota.img` | 5 | di serie con il menu, `State of the Art (Spaceballs).adf` | `9d5d5ce8613c417e4c2abacdf5a7175387dd649b84d47cff3c2f00f7e59cdf08` |
| `kernel8-stack-c6-f-capricorn.img` | 6 | di serie con il menu, `Capricorn One (Cydonia).adf` | `4d4b3bcb81b5cbaca975fc50441fe87bf172ea0ec7c884c63bf7fa7ee83e0ac6` |
| `kernel8-stack-c7-f-wb13.img` | 7 | di serie con il menu, `Wb13_1.adf` (sarebbe l'immagine di serie) | `1825847f9296e7cdfe916d427de965de8f7b93c2c635eeea17ea389d880bf3ad` |
| `kernel8-stack-c8-h-sota.img` | 8 | hash con i core e il menu, `State of the Art (Spaceballs).adf` | `b21f746e7bde75694a473a287aab4510741043743cd7c9937a0785ca14cc4f04` |
| `kernel8-stack-c9-h-capricorn.img` | 9 | hash con i core e il menu, `Capricorn One (Cydonia).adf` | `b94dede68573889032bda1016fb8cab77c1acb66ff12da2a96f9bfbb1616025e` |

**Il firmware dell'RP2040** è byte per byte quello del foglio di R0564 (`d9753901…`): né R0563 né la pila toccano `firmware/`. Il ritorno indietro per il Pi resta `kernel8-r0559-shipped.img` (`a0c8f9dc…`).

La validazione sulla scheda è tua soltanto. Questo foglio non dice che è stata fatta.
