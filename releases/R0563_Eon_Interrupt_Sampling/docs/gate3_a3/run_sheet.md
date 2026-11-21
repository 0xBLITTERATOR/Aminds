# R0563 (ADR-0023 Amendment A3): foglio di lavoro della seduta

> **Sua decisione, 2026-11-21, come ricevuta: «2-4: salta».** La sessione, consegnando la seduta, gli ha proposto di saltare le righe F degli avvii 2, 3 e 4 (State of the Art, Capricorn One, Workbench 1.3): R0563 cambia sul PC un campo di *State of the Art*, uno di *Capricorn One* e l'audio di 68 campi di *Workbench 1.3*, cose che l'occhio non vede e che le righe H 5-7 controllano campo per campo; il costo lo misura l'avvio 1. L'argomento contrario (sono le immagini che diventerebbero di serie, mai girate sulla scheda con R0563) gli è stato detto. **La seduta è quindi: avvii 1, 5, 6, 7.** Le cartelle `c2`, `c3`, `c4` restano in `/home/francesco/aminds-build/r0563-a3-images/` e non sono consegnate.

| kernel | nome log | esito da verificare |
|---|---|---|
| `kernel8-r0563-c1-f-spooky/` | `r0563_c1_f_spooky.log` | **Spooky Town**, immagine di serie. **Non aprire il menu.** Fino alla **fine della demo**, circa t=380. Rallentamenti o crepitii? Se sì, a che `t`. Poi mandami il log: la **regola L** (la leggo io) deve tenere in ogni finestra, soprattutto **t=10** e **t=120**, dove A2 era caduta. |
| `kernel8-r0563-c2-f-sota/` | `r0563_c2_f_sota.log` | **State of the Art**, fino a **t=260**: come al solito. Musica e immagine restano insieme. |
| `kernel8-r0563-c3-f-capricorn/` | `r0563_c3_f_capricorn.log` | **Capricorn One**, fino a **t=250**: come al solito. **Verso t=4-5:** un solo campo con un confine bianco/nero spostato di poco. Dimmi solo se lo vedi. |
| `kernel8-r0563-c4-f-wb13/` | `r0563_c4_f_wb13.log` | **Workbench 1.3**, fino a **t=200**: come al solito. Il **puntatore del mouse** è a posto? *(Te la propongo come riga da saltare: vedi «Una riga che forse non serve».)* |
| `kernel8-r0563-c5-h-sota/` | `r0563_c5_h_sota.log` | Non guardare niente: fino a **3.100 righe `[BH]`**. Non premere F12. |
| `kernel8-r0563-c6-h-capricorn/` | `r0563_c6_h_capricorn.log` | Non guardare niente: fino a **t=205**, con almeno **4.700 righe `[BH]`**. Non premere F12. |
| `kernel8-r0563-c7-h-wb13/` | `r0563_c7_h_wb13.log` | Non guardare niente: fino a **3.100 righe `[BH]`** oppure **t=205**. Non premere F12. |

**Cosa provi.** La regola CC-41 è la stessa che hai ratificato in A2: dopo la scrittura di un registro di interrupt, il 68000 se ne accorge un'istruzione dopo. A3 cambia solo **come** la macchina la tiene in memoria. Così una finestra chiusa non costa niente, né a ogni passo né a ogni colour clock. Sul PC l'uscita è **identica** ad A2: immagini, suono, righe F, END, su tutti e cinque i titoli.

**Perché la riga di Spooky Town c'è sempre.** È la regola L (R0558), e si misura solo sulla scheda. A2 l'aveva fatta cadere a t=10 (-46.940 us) e t=120 (-8.872 us). È la riga che decide A3.

**Le immagini e i loro sha256** (in `/home/francesco/aminds-build/r0563-a3-images/`, dal commit `baa3af27`, un clone pulito; `SHA256SUMS` in cima alla cartella e uno in ogni sottocartella):

| avvio | cartella (= nome del kernel senza `.img`) | sha256 del kernel |
|---|---|---|
| 1 | `kernel8-r0563-c1-f-spooky/` | `cc4d656a24f738d095bb11445b8bf4fb5d268f3d2a0cf9251e1f5b5065fc6b1a` |
| 2 | `kernel8-r0563-c2-f-sota/` | `e5d493823f3c9143c320598e4a1b9107d6bc6b493498f81fbb2abac59fa4815e` |
| 3 | `kernel8-r0563-c3-f-capricorn/` | `ed67b9e68f8c62982a939a6bb029a4c75ae1fafa1c45649acd11d6e8d0f5b683` |
| 4 | `kernel8-r0563-c4-f-wb13/` | `140034eb154469f8af3c71f84526573f79f86266bcd9248c9bf5f6174b7d0c1e` |
| 5 | `kernel8-r0563-c5-h-sota/` | `e2b12f403512d514c7a6330f7c69bfc14b684ecca4ef44b5ef10e185634d2bd9` |
| 6 | `kernel8-r0563-c6-h-capricorn/` | `d80fabec74d02a5e890a45b4e5dd612a31705f2818c894a229e57a5a6cad9cde` |
| 7 | `kernel8-r0563-c7-h-wb13/` | `0377a49fdc8beadaa49bb9ec22708514830fe5abe996d919390042295d72edab` |

**Tutti i passi sulla scheda sono tuoi.** Io non ho collegato, caricato o avviato niente. Le immagini sono in `/home/francesco/aminds-build/r0563-a3-images/`; nella cartella di consegna le mette la sessione principale.

## Come copiare un avvio sulla SD

- Ogni avvio è **una cartella**, con il nome del suo kernel: dentro ci sono il kernel (`kernel8-r0563-c<N>-....img`), il suo `config.txt` e un `SHA256SUMS`.
- Il `config.txt` è quello di serie (`src/hal/rpi4/config.txt`). Cambia solo la riga `kernel=`, che punta al file di quella cartella. La prima riga è un commento con il nome dell'avvio.
- **Per ogni avvio:** copia **tutti e due i file** della cartella (il kernel e `config.txt`) nella partizione di boot della SD. Sostituisci il `config.txt` che c'è.
- **Se il firmware non accetta il nome lungo** (nessun banner sull'UART): rinomina il kernel in `kernel8.img` e nel `config.txt` scrivi `kernel=kernel8.img`. Il kernel è lo stesso file; lo sha256 non cambia.
- Prima di copiare puoi controllare: nella cartella, `sha256sum -c SHA256SUMS`.
- **Il ritorno indietro:** `kernel8-r0564-shipped.img` (l'immagine di serie di oggi, sha256 `d47af45f…`) con il `config.txt` di serie.

## Prima di iniziare

- Firmware del Pi di sempre (`fw-2026-10-06/`). Firmware dell'RP2040: quello che hai già (`aminds_kbd-r0564.uf2`). Niente da caricare sul Pico.
- Per ogni riga: un **avvio a freddo** e un **file di log nuovo**, con il nome della tabella. Attacca l'UART **prima** di accendere: senza banner la cattura non decide niente.
- Il banner dice `r0563a3-f` (righe F) oppure `r0563a3-h ... board-hash=on id=baa3af2756d532822b9a12ce2a6c52f675cce6ba` (righe H), con ` disk-menu=on` e il `disk=` del titolo.

## Avvio 1 (Spooky Town, menu mai aperto): la regola L

**Perché:** è la riga che A2 aveva fatto cadere. Con A3, nei campi dove il 68000 è fermo, il passo torna al costo della macchina di serie.

- **Non premere F12**, per tutta la riga.
- Lascia andare fino alla **fine della demo**, circa **t=380**.
- Sul PC A3 è identico ad A2: l'audio cambia, rispetto a R0559/R0564, negli stessi piccoli punti (t=152-158 e t=207-210, note spostate di microsecondi). Se lì senti qualcosa di strano, dimmelo.

**Cosa dice il PC (non è la scheda):** il conteggio statico delle istruzioni sull'immagine della scheda. Nel poll a CPU ferma: 3 istruzioni, come la macchina di serie. In `enter_one_cck`: 2.796, come la macchina di serie. Nessuna scrittura per colour clock.

## Avvii 2-4 (le immagini di serie) e 5-7 (l'Oracolo)

- **2, 3, 4:** guarda e ascolta come al solito. Il menu c'è ma **non lo apri**. Sul PC ogni titolo cambia di poco con R0563 rispetto a quello che hai già visto sulla scheda (sezione «La tua regola»), quindi il tuo occhio serve.
- **5, 6, 7:** non guardare niente. Servono solo le righe `[BH]` per il confronto con il PC. Non premere F12.

## La tua regola dei titoli già passati sulla scheda

La regola: «quando sul PC le immagini sono identiche saltiamo il test sulla board». Salto una riga se, sul PC, immagini e suono di quel titolo sono **uguali** a una versione già passata sulla scheda.

- ***Eon*: la riga SI SALTA.** Hai promosso *Eon* all'avvio 1 della seduta del 2026-11-21 (immagine della pila, macchina di R0563 A2): «usccelli, lupo e cambio disco ok», «titolo EON sì, musica e immagine insieme». Sul PC A3 è **identico** a quella macchina: tutte le 5.700 righe F (l'hash dell'immagine e del suono di ogni campo) e END `51e1dc48…`; l'Oracolo frame per frame passa; il cambio di scena del lupo è al campo 4913, in orario. L'immagine *Eon* è costruita ma non te la consegno.
- ***Spooky Town*: la riga resta** (regola L, sempre).
- ***State of the Art*, *Capricorn One*, *Workbench 1.3*: le righe restano.** Sulla scheda sono passati solo con macchine senza R0563 (R0559, R0564). R0563 cambia sul PC un campo di *State of the Art* (4008), uno di *Capricorn One* (219) e l'audio di 68 campi di *Workbench 1.3*. La macchina A2, uguale ad A3 sul PC, su questi titoli non è mai girata sulla scheda: le righe H della seduta del 2026-11-21 non sono state fatte.

## Una riga che forse non serve: l'avvio 4 (F Workbench 1.3)

**Te lo propongo, non lo tolgo io.** Rispondi «avvio 4: salta» oppure «avvio 4: tieni».

- **Per saltarla:** l'avvio 7 fa girare lo stesso titolo con la stessa macchina, e il confronto con il PC controlla ogni campo, immagine e suono.
- **Per tenerla:** l'immagine F di *Workbench 1.3* è quella che diventerebbe di serie; l'avvio 7 non usa il core del flip.

## Regole di arresto

- **Dopo l'avvio 1, mandami il log prima di andare avanti.** La regola L la leggo io dal log. Se non tiene, il resto della seduta non serve finché la causa non è chiara. *(In questa seduta non c'è un'immagine sonda: la regola L si legge solo sull'immagine F.)*
- Un `FATAL` o un `WARNING` su qualunque riga: fermati e mandami il log.
- Disco sbagliato all'avvio (catalogo senza il titolo, `load refused`): ripeti una volta con la SD giusta.

## Come leggo le righe (dopo la seduta, io)

- **Ogni banner dice quale immagine ha girato.** Un banner che non corrisponde rende nulla la riga.
- **Avvio 1:** `rule_l_reader.py` di R0558 sulla cattura intera: `lead_min_us >= -5000` in ogni finestra e `throttled=0`. Per confronto: t=10 era -1.810 us su R0559 F1, -46.940 us su A2. Per il registro (stima, non criterio): il delta di istruzioni PMU per passo contro F1 a t=10 e t=120; atteso circa 0,5-0,8, contro 11,5 di A2.
- **Avvii 2, 3, 4:** nessun `FATAL` o `WARNING`, `throttled=0`; i contatori del flip a 0; `ratio=100` dopo t=30; e le tue parole.
- **Avvii 5, 6, 7:** `bash tools/board_compare_exit.sh <cattura> <ROM> "<ADF>"` con gli strumenti di `build-r0563a3-cmp` (`refexport_new --version` = `baa3af2756d532822b9a12ce2a6c52f675cce6ba`): PASS su tutti i field (5: almeno 3.100 righe `[BH]`; 6: almeno 4.700; 7: almeno 3.100).

## Le tue risposte, per riga

- Avvio 1: «regola L: ...; rallentamenti/crepitii: ...»
- Avvii 2, 3, 4: «come al solito: sì/no» (3: il campo a t=4-5 «visto/non visto»)
- Avvio 4: «salta / tieni»
- Avvii 5, 6, 7: niente da dire; leggo io i log.
