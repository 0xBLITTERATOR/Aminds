# La scheda dal 2026-12-16 (R0592, Kickstart dalla SD): vale per OGNI immagine, di serie, bench o di ricerca

Nessuna immagine contiene più la ROM: la macchina la legge dalla scheda. **Preparazione della scheda (O4 del Gate 4 di R0592):** metti la Kickstart 1.3 (262.144 byte, la tua `Kickstart_v1.3_Rev_34.005_A500.rom`) come **`/aminds/ROM/Kickstart_A500.ROM`** (la cartella `/aminds/ROM/`, il nome esatto, le maiuscole come scritte), accanto a `/aminds/disks`. Senza quel file la macchina mostra il logo e "Kickstart ROM not found" e si ferma (anche questa è una prova valida: la riga 2 della seduta di R0592). La ROM resta tua e non entra mai nel repository né in un'immagine.

**Le righe nuove del log**, tutte con il prefisso `[KSROM] ` (prima del banner `=== Aminds ... Kickstart 1.3 cold start ===`, che non cambia): `[KSROM] path=/aminds/ROM/Kickstart_A500.ROM`, poi **`[KSROM] ok size=262144 sha256=<64 hex> rom="..." read_us=<n> hash_us=<n>`** se va bene (misurati: circa 206.000 e 3.405 us, circa 0,21 s in più all'accensione), oppure **una sola** riga `[KSROM] REFUSED card <init|mount|not-fat32> detail=...`, `REFUSED absent fr=...` (il file manca), `REFUSED size=<n> want=262144`, `REFUSED unknown size=262144 sha256=<64 hex>` (una ROM che non è nell'elenco) o `REFUSED read code=... lba=...`, seguita da **`[KSROM] STOPPED: no Kickstart ROM - the machine is not started. Halting.`**; dopo un rifiuto non esce né il banner né `[XD]`. Il lettore delle righe è `releases/R0592_Kickstart_From_SD/tests/target/read_rows_r0592.sh` (specifica KS-9, `specs/kickstart_from_sd.txt`); `tools/board_compare.sh` confronta il `sha256` intero con quello della ROM sul PC.


# Cosa serve da Francesco — 2026-12-02: nessuna seduta in attesa

**R0577 (P6, l'immagine di serie passa all'USB del Pi) è congelata e unita a `main` il 2026-12-02**, con la tua risposta: "a: congela e unisci (Recommended)". Sulle due decisioni che il congelamento ti chiedeva hai risposto: R-USB-PAD-REAL (joystick di altre marche) "a: basta, resta annotato (Recommended)" e R-USB-PAD-IDENT (un joystick sconosciuto che cambia identità) "a: resta annotato (Recommended)": restano nel registro come rischi aperti.

**L'immagine di serie è ora `kernel8-r0577-shipped.img`** (cartella `/home/francesco/aminds-target-images/kernel8-r0577-shipped/`, sha256 `9fb6c822…`, gli stessi byte dell'avvio 1 della seduta; tastiera, mouse e joystick sulle prese USB del Pi, più i drive esterni, più il menu con la cornice). L'immagine con il Pico resta `kernel8-r0575-shipped/` (sha256 `854bb47b…`). I rientri, in ordine: `kernel8-r0575-shipped/`, poi `kernel8-r0572-shipped/`. Le cartelle della seduta (`kernel8-r0577-f/` e `-h/`) restano sul disco. Nessuna seduta alla scheda è in attesa; la prossima ne indicherà una qui.


## (storia) R0577 S3 — l'immagine di serie passa all'USB, DUE AVVII — FATTA il 2026-12-02, PASS, congelata

**FATTA il 2026-12-02:** PASS. Avvio 2 (l'Oracolo, `kernel8-r0577-h`): il confronto con il PC dà 15.962 quadri uguali, le tue otto risposte sì. Avvio 1 (`kernel8-r0577-f`, e la ripetizione `r0577_s3_f2.log`): PASS con la tua regola "b: valgono i due log insieme"; resta non provato, in sequenza, il cambio di DF1 seguito da XENON, lo stacco del joystick e l'attesa finale. La lettura: `releases/R0577_USB_Default_Switch/docs/gate4/gate4_record.md`; il record: `releases/R0577_USB_Default_Switch/docs/gate5_freeze.txt`. Quello che segue è il foglio com'era (la prima riga dice "ratificata e il Gate 3 sul PC è finito": era vero allora).

R0577 (P6, l'ultima fase della milestone USB) è ratificata e il Gate 3 sul PC è finito: verify su clone pulito VERIFY_EXIT=0 (36.201 [PASS]); l'immagine RP2040 è identica byte per byte a `kernel8-r0575-shipped.img`; il lettore `read_s3.py` è passato da due riletture cieche. **Tocca alla scheda: una visita, due avvii.** L'immagine di serie cambia SOLO al congelamento di P6; fino ad allora resta `kernel8-r0575-shipped.img`, il rientro `kernel8-r0572-shipped/`.

**Il foglio completo** è `releases/R0577_USB_Default_Switch/docs/gate3/run_sheet.txt`, sul ramo `r0577-gate0` (worktree `/home/francesco/aminds-build/r0577-gate0-wt`). Le cartelle sono in `/home/francesco/aminds-target-images/`: `kernel8-r0577-f/` (avvio 1, `kernel8-r0577-f.img` sha256 `9fb6c822…`) e `kernel8-r0577-h/` (avvio 2, l'Oracolo, `kernel8-r0577-h.img` sha256 `79b54324…`); `sha256sum -c SHA256SUMS` dentro ciascuna dà 2 OK.

**Sulla scheda** (`/aminds/disks`): `Wb13_1.adf` = una COPIA di `spooky_town_fixed.adf`; il tuo Workbench rinominato `Wb13_mio.adf`; `Wb13_Shell_R0573.adf`; `Bubble Bobble.adf`; `ARKANOID.ADF`; `prova_r0572.adf`. `/aminds/drives.txt` con due righe: `external 1` e `df1 ARKANOID.ADF`. Prese come a S4 (in basso BLU libera); i tre dispositivi collegati PRIMA di dare corrente; la cattura parte PRIMA di dare corrente.

| # | kernel (cartella) | nome log | esito da verificare |
|---|---|---|---|
| 1 | `kernel8-r0577-f/` | `r0577_s3_f2.log` (la ripetizione: il primo `r0577_s3_f.log` resta com'è) | a demo ALMENO 30 s senza toccare (guarda l'orologio); b F12, F2, F1, la Shell + Ctrl-Amiga-Amiga; c cinque righe, Caps Lock; d F12, F2, `prova_r0572.adf`, `dir df1:`; e F12, F1, `Wb13_mio.adf` + Ctrl-Amiga-Amiga, il mouse; f F12, F1, XENON.ADF + Ctrl-Amiga-Amiga, un minuto di gioco; g direzione tenuta, stacca il Competition Pro, ricollegalo in basso BLU; h **ALMENO DUE MINUTI senza toccare niente**, poi spegni. Sedici risposte sì/no (q1-q16) |
| 2 | `kernel8-r0577-h/` | `r0577_s3_h.log` | NIENTE F12, NIENTE Ctrl-Amiga-Amiga. a alla Shell ALMENO UN MINUTO senza toccare niente (se urti il tavolo, non fermarti); b cinque righe, Caps Lock; c il mouse, un clic sinistro e uno destro; d il joystick quattro direzioni, fuoco tre volte; e **ALMENO DUE MINUTI senza toccare niente**, poi spegni. Otto risposte sì/no (h1-h8) |

Dopo la seduta: i due log in `logs/` con questi nomi, le tue 24 risposte, e una copia di `Wb13_Shell_R0573.adf` e `ARKANOID.ADF` presi dalla scheda in `/home/francesco/Amiga_Floppy/r0577/` (la cartella c'è già, vuota). Leggo io con `read_s3.py`.

*Le sezioni qui sotto sono la storia delle sedute passate.*

## (storia) R0576 — congelata il 2026-12-01

R0576 (gli altri joystick USB standard) è congelata e unita a `main` (la tua risposta: "a: congela e unisci (Recommended)"): la seduta S4 è PASS. Restano aperti, per una tua decisione alla chiusura della milestone, R-USB-PAD-REAL e R-USB-PAD-IDENT.

## (storia) R0576 S4 — gli altri joystick USB, UN SOLO AVVIO con il Competition Pro — FATTA il 2026-12-01, PASS, congelata

**FATTA il 2026-12-01:** PASS (le tue nove risposte sì; la q7, scritta "NO" in una domanda in forma negativa, l'hai corretta tu: "ho sbagliato a scrivere, la direzione non è cambiata"; la regola L regge: 14 finestre fino al menu, nessuna oltre -5.000 us); la tua risposta al congelamento: "a: congela e unisci (Recommended)". La lettura: `releases/R0576_USB_Other_Pads/docs/gate4/gate4_record.txt`; il record: `releases/R0576_USB_Other_Pads/docs/gate5_freeze.txt`. Quello che segue è il foglio com'era.

**Il foglio completo** è `releases/R0576_USB_Other_Pads/docs/gate3/run_sheet.txt`, sul ramo `r0576-gate0` (worktree `/home/francesco/aminds-build/r0576-gate0-wt`). La cartella è `/home/francesco/aminds-target-images/kernel8-r0576-f/` (`kernel8-r0576-f.img` sha256 `08a70c44…`, con il suo `config.txt`; `sha256sum -c SHA256SUMS` nella cartella dà 2 OK). **L'immagine di serie NON cambia: resta `kernel8-r0575-shipped.img`; il rientro è `kernel8-r0572-shipped/`.**

**Sulla scheda:** in `/aminds/disks` una COPIA di `spooky_town_fixed.adf` (in DF0), `Wb13_1.adf` e `Bubble Bobble.adf` (gli stessi di S3b). Prese del Pi come a S3b: in alto BLU il mouse; in alto NERA il ricevitore; in basso NERA il Competition Pro, **collegato PRIMA di dare corrente**; in basso BLU libera (serve al passo e). Il Pico collegato e alimentato, senza niente attaccato.

| # | kernel (cartella) | nome log | esito da verificare |
|---|---|---|---|
| 1 | `kernel8-r0576-f/` | `r0576_s4_f.log` | a demo 30 s senza toccare; b F12 Workbench + Ctrl-Amiga-Amiga, mouse quattro direzioni, tasto sinistro e destro; c F12 Bubble Bobble + Ctrl-Amiga-Amiga, un minuto di gioco; d direzione tenuta e scrivi 5-6 tasti: la direzione non cambia; e direzione tenuta, stacca il Competition Pro, ricollegalo in basso BLU; f stacca e ricollega il ricevitore, Ctrl-Amiga-Amiga, poi **DUE MINUTI senza toccare niente**, poi spegni. Nove risposte sì/no |

Dopo la seduta: il log in `logs/` con questo nome e le tue nove risposte; lo leggo io con `read_s4.py`.

*Le sezioni qui sotto sono la storia delle sedute passate.*

## (storia) R0574 S3b — il mouse e il joystick USB, due avvii — FATTA il 2026-11-30 / 2026-12-01, PASS, congelata

**FATTA:** entrambi gli avvii PASS (avvio 1: le tue risposte 1-7 e 9-12 sì, la 8 "N/A", velocità "giusta"; avvio 2: la demo fino in fondo; la regola L regge: fino all'apertura del menu nessuna finestra oltre -5.000 us); la tua risposta al congelamento: "a: congela e unisci (Recommended)". La lettura: `releases/R0574_USB_Mouse_Joystick/docs/gate4/gate4_record.txt` e `reading_n5.txt`; il record: `releases/R0574_USB_Mouse_Joystick/docs/gate5_freeze.txt`. **L'immagine di serie resta `kernel8-r0575-shipped.img`; il rientro è `kernel8-r0572-shipped.img`.** Quello che segue è il foglio com'era.

**Immagini aggiornate 2026-11-30** (la nota N-4 di R0574, R-USB-EPRESET-IDX, e R0575 portata dentro R0574: il menu F12 ha la cornice anche qui). Le cartelle consegnate prima sono sostituite; la procedura non cambia.

**Il foglio completo** è `releases/R0574_USB_Mouse_Joystick/docs/gate3/run_sheet_s3b.txt`, sul ramo `r0574-gate0` (worktree `/home/francesco/aminds-build/r0574-gate0-wt`). Le cartelle sono in `/home/francesco/aminds-target-images/` (`sha256sum -c SHA256SUMS` dà 20 OK).

**Sulla scheda:** in `/aminds/disks` una COPIA di `spooky_town_fixed.adf` (in DF0), il tuo Workbench 1.3 e Shinobi (o Bubble Bobble); mi servono i nomi esatti dei due file. Prese del Pi: in alto BLU il mouse; in alto NERA il ricevitore della tastiera; in basso NERA il Competition Pro, **collegato PRIMA di dare corrente**; in basso BLU libera (serve al passo e). Il Pico collegato e alimentato, senza niente attaccato.

| # | kernel (cartella) | nome log | esito da verificare |
|---|---|---|---|
| 1 | `kernel8-r0574-s3b-f/` (sha256 `f51bade9…`) | `r0574_s3b_f.log` | demo 30 s; F12 Workbench + Ctrl-Amiga-Amiga; il mouse nelle quattro direzioni, tasto sinistro e destro; F12 il gioco + Ctrl-Amiga-Amiga, il joystick muove e spara; il joystick staccato e ricollegato nella presa in basso BLU, poi staccato con una direzione premuta; il mouse staccato con un tasto premuto e ricollegato. Dodici risposte sì/no e la velocità del puntatore |
| 2 | `kernel8-r0574-s3b-p/` (sha256 `0069c55c…`) | `r0574_s3b_p.log` | prese come l'avvio 1; solo la demo fino in fondo (circa 3 minuti), senza toccare niente |


## (storia) R0575 — la cornice del menu F12, due avvii, una sola immagine — FATTA il 2026-11-30, PASS, congelata

**FATTA il 2026-11-30:** entrambi gli avvii PASS (avvio 1 "tutti e 6 Si!", avvio 2 "tutti e 3 sì"; la regola L regge: il peggiore con il menu aperto +58 us, il peggiore della corsa -1.898 us, il limite -5.000 us); la tua risposta al congelamento: "a: congela e unisci (Recommended)". La lettura: `releases/R0575_Menu_Frame/docs/gate4/sitting_reading.txt`; il record: `releases/R0575_Menu_Frame/docs/gate5_freeze.txt`. **L'immagine di serie è ora `kernel8-r0575-shipped.img`; il rientro è `kernel8-r0572-shipped.img`.** Quello che segue è il foglio com'era.

**Il foglio completo** è `releases/R0575_Menu_Frame/docs/gate3/run_sheet_r0575_it.txt`, sul ramo `r0575-gate0` (worktree `/home/francesco/aminds-build/r0575-gate0-wt`). La cartella è `/home/francesco/aminds-target-images/kernel8-r0575-f/` (`kernel8-r0575-f.img` sha256 `854bb47b…`, con il suo `config.txt`; `sha256sum -c SHA256SUMS` nella cartella madre dà tutti OK). Il disegno atteso, fatto dal PC con il codice vero: `/home/francesco/aminds-build/r0575-images/previews/real_panel_s1.png`.

**Sulla scheda:** niente `drives.txt`. Il dischetto di DF0 si chiama sempre `Wb13_1.adf` (come alla seduta di R0572): per l'avvio 1 la COPIA di Workbench 1.3, per l'avvio 2 la COPIA di Spooky Town.

| # | kernel (cartella) | nome log | esito da verificare |
|---|---|---|---|
| 1 | `kernel8-r0575-f/` | `r0575_c1_f_wb13.log` | Workbench caricato, F12: bordo bianco e margine blu sui quattro lati; il bordo si stacca dal blu di Workbench; il testo non tocca il bordo; leggibile come prima; F2-F4 "not connected", F1 torna a DF0, la barra resta dentro il margine; F12 chiude. Sei risposte sì/no |
| 2 | `kernel8-r0575-f/` | `r0575_c2_f_spooky.log` | verso t=30 F12; F2, F3, F4, F1 un tasto al secondo; F12 chiude; demo fino in fondo. Tre risposte: demo come sempre, bordo visibile sopra il gioco, menu aperto e chiuso |

**Rientro:** `kernel8-r0572-shipped/`. Dopo la seduta: i due log in `logs/` con questi nomi e le tue risposte; li leggo io.

*Le sezioni qui sotto sono la storia delle sedute passate.*

## (storia) Cosa serve da Francesco — 2026-11-29: nessuna seduta in attesa

R0573 (la tastiera USB) è congelata e unita a `main`: la seduta S3a ripetuta è PASS (entrambi gli avvii). **L'immagine di serie NON cambia: resta `kernel8-r0572-shipped.img`** (la tastiera USB sta dietro la sua opzione, spenta, fino a P6); il rientro resta quella cartella. Il blocco della Shell con un tasto tenuto a lungo è registrato come R-MACH-SHELLFLOOD (limite del software dell'Amiga, fuori da R0573; da confermare da te).

Nessun avvio da fare ora. Prossimi passi, senza di te: il Gate 3 di R0574 (mouse e joystick) e quello di R0575 (la cornice del menu F12).

*Le sezioni qui sotto sono la storia delle sedute passate.*

## (storia) Cosa serve da Francesco — 2026-11-29: la seduta S3a di R0573 RIPETUTA (la tastiera USB), due avvii

La prima seduta S3a non è passata per due difetti di R0573, ora corretti (Gate 3b): il core 0 leggeva il filo della tastiera prima di `kbd_input_init` (la tastiera risultava "non presente"), e il lettore non seguiva il riavvio Ctrl-Amiga-Amiga. **La procedura è identica; cambiano le due immagini e i nomi dei log**, e c'è una risposta in più (la 8).

**Il foglio completo** è `releases/R0573_USB_Keyboard/docs/gate3/run_sheet_s3a.txt`, sul ramo `r0573-gate0` (worktree `/home/francesco/aminds-build/r0573-gate0-wt`). Le cartelle sono in `/home/francesco/aminds-target-images/` (`sha256sum -c SHA256SUMS` dà tutti OK).

**Sulla scheda:** in `/aminds/disks` una COPIA di `spooky_town_fixed.adf` e il dischetto con la Shell `Wb13_Shell_R0573.adf` (invariato, cartella `r0573-s3a-dischetto/`, sha256 `ff2ad815…`). Sul Pi SOLO la tastiera USB (la presa nera in alto); il Pico collegato e alimentato come oggi, senza niente attaccato.

| # | kernel (cartella) | nome log | esito da verificare |
|---|---|---|---|
| 1 | `kernel8-r0573-s3a-f/` (sha256 `97211cda…`) | `r0573_s3a_f2.log` | demo con qualche tasto; F12, scegli `Wb13_Shell_R0573.adf`; Ctrl-Amiga-Amiga; nella Shell scrivi, Caps Lock due volte; il combo ancora; stacca con un tasto premuto e ricollega. Le tue 7 risposte sì/no del foglio, la 8 (la spia del Caps Lock dopo il riavvio: accesa o spenta) e ISO/ANSI |
| 2 | `kernel8-r0573-s3a-p/` (sha256 `9a90266a…`) | `r0573_s3a_p2.log` | solo la demo con qualche tasto, poi fino in fondo (circa 6 minuti e mezzo); niente menu, niente Shell |

**Rientro:** `kernel8-r0572-shipped/` (l'immagine di serie). Dopo la seduta: i due log in `logs/` con questi nomi e le tue risposte; li leggo io con `read_s3a.py`.

*Le sezioni qui sotto sono la storia delle sedute passate.*

## (storia) Cosa serve da Francesco — 2026-11-29: la prima seduta S3a di R0573 (la tastiera USB), due avvii

**Il foglio completo** è `releases/R0573_USB_Keyboard/docs/gate3/run_sheet_s3a.txt`, sul ramo `r0573-gate0` (worktree `/home/francesco/aminds-build/r0573-gate0-wt`). Le cartelle sono in `/home/francesco/aminds-target-images/` (`SHA256SUMS`: `sha256sum -c` dà 10 OK).

**Sulla scheda:** in `/aminds/disks` una COPIA di `spooky_town_fixed.adf` e il dischetto con la Shell `Wb13_Shell_R0573.adf` (cartella `r0573-s3a-dischetto/`, sha256 `ff2ad815…`). Sul Pi SOLO la tastiera USB (la presa nera in alto); il Pico collegato e alimentato come oggi, senza niente attaccato.

| # | kernel (cartella) | nome log | esito da verificare |
|---|---|---|---|
| 1 | `kernel8-r0573-s3a-f/` (sha256 `1b7a7c53…`) | `r0573_s3a_f.log` | demo con qualche tasto; F12, scegli `Wb13_Shell_R0573.adf`; Ctrl-Amiga-Amiga; nella Shell scrivi, Caps Lock due volte; il combo ancora; stacca con un tasto premuto e ricollega. Le tue 7 risposte sì/no del foglio, più ISO/ANSI e la spia dopo il riavvio |
| 2 | `kernel8-r0573-s3a-p/` (sha256 `2d05a5c3…`) | `r0573_s3a_p.log` | solo la demo con qualche tasto, poi fino in fondo (circa 6 minuti e mezzo); niente menu, niente Shell |

**Rientro:** `kernel8-r0572-shipped/` (l'immagine di serie). Dopo la seduta: i due log in `logs/` con questi nomi e le tue risposte; li leggo io con `read_s3a.py`.

*Le sezioni qui sotto sono la storia delle sedute passate.*

## (storia) Cosa serve da Francesco — 2026-11-28: nessuna seduta in attesa

R0572 (i drive esterni e le schede F1-F4 del menu F12) è congelata e unita a `main`: i quattro avvii sono PASS (1 Spooky Town con la regola L in tutte le finestre; 2 e 4 uguali al PC quadro per quadro; 3 con le tue sei righe sì e il dischetto scritto correttamente).

**L'immagine di serie ora è `kernel8-r0572-shipped.img`** (cartella `/home/francesco/aminds-target-images/kernel8-r0572-shipped/`, con il suo `config.txt` e `SHA256SUMS`): i drive esterni sono accesi, si collegano con `/aminds/drives.txt` sulla scheda (senza quel file la macchina ha il solo DF0, come prima). **Il rientro è `kernel8-r0569-shipped/`**: se qualcosa non va, rimetti quella cartella sulla scheda; ignora `drives.txt`.

Nessun avvio da fare ora. Prossimi passi, senza di te: il Gate 3 di R0573 (tastiera USB). A parte, se confermi la quarta fase, la release R-XD-FRAME (margine e bordo del menu F12): ti mostrerò prima le varianti sul PC.

*Le sezioni qui sotto sono la storia delle sedute passate.*

## (storia) Cosa serve da Francesco — 2026-11-08: nessuna seduta in attesa

La seduta di ricerca di R0555 è fatta e letta (le tue parole: «1. Si; 2.SI.»). Il prototipo "per campo" sposta l'attesa di core 0 a fine campo ma non la toglie: il limite è quanto lavora Denise per riga. Il dettaglio è in `docs/research/r0555_spooky_rt/gate0_findings.md` F6, sul ramo `r0555-gate0`. Le immagini di ricerca sono state tolte dalla cartella di consegna.

*Le sezioni qui sotto sono la storia delle sedute passate: i percorsi che nominano non esistono più.*

## (storia) Cosa serve da Francesco — 2026-11-08: la seduta di ricerca di R0555 (Denise "per campo", prototipo)

**Due immagini di ricerca** (non sono di serie), costruite dal prototipo di R0555. Sul computer il prototipo è esatto, e core 0 non aspetta più Denise a ogni riga. Sulla SD: `config.txt` = quello della cartella di consegna (1080p50, lo stesso di oggi). Dischi sempre copie, un avvio a freddo per riga.

| # | kernel | disco | nome log | esito da verificare |
|---|---|---|---|---|
| 1 | `kernel8-r0555-flazy-spooky.img` | `spooky_town_fixed.adf` | `r0555_f_spooky.log` | fino a **t=380**: **ascolta la musica**. Crepitii e disturbi ci sono ancora? Immagine come al solito? Nessun FATAL/WARNING |
| 2 | `kernel8-r0555-klazy-spooky.img` | `spooky_town_fixed.adf` | `r0555_k_spooky.log` | banner `r0555-klazy-s` con `cores-k=on`; fino a **t=380**; nessun FATAL. Musica peggiore del solito: **prevista** (metà dei campi senza il secondo core). Lo schermo non serve |

**Dopo, le tue parole:** firmware ancora quello del 6 ottobre? Con la riga 1, i crepitii ci sono ancora?

*Le sezioni qui sotto sono la storia delle sedute passate: i percorsi che nominano non esistono più.*

## (storia) Cosa serve da Francesco — 2026-11-08: la seduta unica di R0553 + R0554

**Il foglio completo** è `releases/R0553_Denise_Replay/tests/target/run_sheet_r0553_r0554_it.md`, sul ramo `r0553-gate3` (worktree `/home/francesco/aminds-build/r0553-gate3-wt`). Le immagini e `config-r0554.txt` sono in `/home/francesco/aminds-target-images/` (`SHA256SUMS`). **Sulla SD:** `config.txt` = `config-r0554.txt`.

| # | kernel | nome log | esito da verificare |
|---|---|---|---|
| 1 | `kernel8-r0554-p.img` (sonda) | `r0554_p_probe.log` | arriva a `[SUBSTRATE] done`, nessun blocco |
| 2 | `kernel8-r0553-k-spooky.img` | `r0553_k_spooky.log` | `cores-k=on`, fino a t=380, nessun FATAL; musica peggiore prevista |
| 3 | `kernel8-r0553-k-capricorn.img` | `r0553_k_capricorn.log` | come la 2, fino a t=260 |
| 4 | `kernel8-r0553-f-sota.img` | `r0553_f_sota.log` | fino a t=260: come al solito, tearing assente |
| 5 | `kernel8-r0553-f-capricorn.img` | `r0553_f_capricorn.log` | fino a t=250: come la 4 |
| 6 | `kernel8-r0553-f-wb13.img` | `r0553_f_wb13.log` | fino a t=200: come la 4 |
| 7 | `kernel8-r0553-f-spooky.img` | `r0553_f_spooky.log` | fino a t=380: musica regolare? crepitii? |
| 8 | `kernel8-r0553-h-capricorn.img` | `r0553_h_capricorn.log` | fino a t=205, almeno 4.700 righe `[BH]` |
| 9 | `kernel8-r0553-h-wb13.img` | `r0553_h_wb13.log` | 3.100 righe `[BH]` oppure t=205 |
| 10 | `kernel8-r0553-h-spooky.img` | `r0553_h_spooky.log` | fino a t=380 |

*Le sezioni qui sotto sono la storia delle sedute passate: i percorsi che nominano non esistono più.*

## (storia) Cosa serve da Francesco — 2026-11-07: nessuna seduta in attesa

**K1 è fatto e letto** (le tue parole: «fatto k1»). Su *Spooky Town* arriva tardi core 1 (Denise), fino al 114 % di una riga; core 0 no, al massimo all'87,5 %. Il dettaglio è in `releases/R0552_SIMD_Paths_Gate0/docs/gate0_research.md` §6.

- **K2 non serve:** il risultato è netto. Il kernel K è stato tolto dalla cartella di consegna (si può ricompilare con `tests/target/build_k_spooky.sh`).
- **R0552 è congelata** con le tue risposte (Q3 parcheggiare). La prossima seduta sarà quella di R0553, SIMD su Denise, dopo la sua ADR.
- **L'immagine di serie non cambia:** `kernel8-r0551-shipped.img`.

*Le sezioni qui sotto sono la storia delle sedute passate: i percorsi che nominano non esistono più.*

## (storia) Cosa serve da Francesco — 2026-11-07: la seduta K di R0552 (Spooky Town, quale core arriva tardi)

**Una seduta di misura per il Gate 0 di R0552** (*SIMD Paths*). Il foglio completo è `releases/R0552_SIMD_Paths_Gate0/tests/target/run_sheet_k_it.md`.

| kernel | nome log | esito da verificare |
|---|---|---|
| `kernel8-r0552-k-spooky.img` (sha256 `cd1a624f…`): **K1**, obbligatorio | `logs/r0552_k1_spooky.log` | il banner dice `spooky-k` con `cores-k=on` e `disk=spooky_town_fixed.adf`; la demo arriva almeno a **t=380**; nessuna scritta `FATAL`; nessun blocco. Musica peggiore che in S1: prevista, non è un difetto. Lo schermo non serve guardarlo |
| lo stesso: **K2**, facoltativo (ripetizione) | `logs/r0552_k2_spooky.log` | come K1 |

Disco: una **copia** di `spooky_town_fixed.adf` in `/aminds/disks/`; un avvio a freddo per ogni boot.

- **Lo schermo non serve guardarlo.** Questa immagine fa metà dei campi senza il secondo core, apposta: la musica sarà peggio che in S1, ed è previsto.
- **Regole di sempre:** firmware `fw-2026-10-06/`, `config.txt` da `main`, nessun `armstub*.bin`, dischi sempre **copie**.
- **Le tue parole, dopo:** firmware uguale? qualcosa di strano (una scritta FATAL, un blocco)? hai fatto K2?
- **L'immagine di serie non cambia:** `kernel8-r0551-shipped.img`.

## (storia) Cosa serve da Francesco — 2026-11-07: nessuna seduta in attesa

**Components on Cores è chiuso** (le tue parole: «Chiudo Components on Cores. Q1 sì; Q2 a; Q3 a; Q4 a; Q5 a; Q6 a; Q7 a; Q8 sì in blocco.»). Si apre *SIMD Paths* al Gate 0 (R0552).

- **La prossima seduta** sarà la misura con l'immagine K su *Spooky Town*: quale core arriva tardi, e di quanto. La preparo nel Gate 0 di R0552, con il suo foglio di istruzioni.
- **La prova facoltativa di Spooky Town è conclusa** (S1 e S2 letti: `docs/research/spooky_town/findings.md`). I suoi due kernel sono stati tolti dalla cartella di consegna; si possono ricompilare.
- **L'immagine di serie non cambia:** `kernel8-r0551-shipped.img` (sha256 `45d86e42496df645…`).

*Le sezioni qui sotto sono la storia delle sedute passate: i percorsi che nominano non esistono più.*

## (storia) 2026-11-07: una prova facoltativa, Spooky Town

**Una prova facoltativa (Research, Roadmap §6: niente Gate, niente release): la demo nuova che mi hai proposto, *Spooky Town*** (`spooky_town_fixed.adf`; le tue parole: «1.Si, 2 una versione fixata suppongo, 3. su A500 OCS»). **Sul computer è già pulita:** la macchina e il Frozen Reference uguali su 15.000 quadri (immagine e suono, ε = 0); la demo va dall'inizio alla fine, che arriva verso **t ≈ 365 s** (il quadro finale «The end of Spooky Town», poi fermo).

**Sulla scheda di serie non cambia niente:** l'immagine di serie resta `kernel8-r0551-shipped.img` (sha256 `45d86e42496df645…`).

| boot | kernel | disco (una **copia** in `/aminds/disks/`) | log | fino a | cosa guardare |
|---|---|---|---|---|---|
| S1 | `kernel8-spooky-f.img` (sha256 `ad147c82…`) | `spooky_town_fixed.adf` | `spooky_f.log` | **t=390** (la fine della demo più un po') | banner `spooky-town-f` con `flip-core=on flip-cut=on`; nessuna `FATAL`/`WARNING`; `throttled=0x00000000`; a occhio e a orecchio: immagine, suono, tearing, scatti o lampi, ritardo; **in particolare i titoli di coda (t ≈ 300-350 s)**, che sul computer hanno strisce nere verticali sullo sfondo a scacchi: dimmi se sulla scheda le vedi e se ti sembrano volute |
| S2 | `kernel8-spooky-h.img` (sha256 `9fcf51fb…`) | lo stesso | `spooky_h.log` | **t=390** | banner `spooky-town-h` con `board-hash=on`; non serve guardare lo schermo: confronto la scheda col computer quadro per quadro |

Firmware `fw-2026-10-06/`, `config.txt` da `main`, nessun `armstub*.bin`, dischi sempre **copie**. Le tue parole (blocco unico, dopo S1): la demo parte e arriva alla fine? immagine e suono come ti aspetti? tearing? scatti o lampi? immagine in ritardo? i titoli di coda con le strisce? firmware del 6 ottobre?

*Le sezioni qui sotto sono la storia delle sedute passate: i percorsi che nominano non esistono più.*

## R0550 e R0551 congelate il 2026-11-07 (nessuna seduta in attesa allora)

**Nessuna seduta in attesa.** La visita unica di R0551 e R0550 è fatta e letta (2026-11-05 – 2026-11-07): insieme 1 **PASS** (l'Oracolo sulla scheda uguale su *Capricorn One*, 11.028 campi, e *Workbench 1.3*, 11.185; «r2: non lineetta»), insieme 2 **PASS** (672 x 512; la «p» intera; le fasce blu uguali su Workbench; il bordo di State of the Art «non si distingue», contato per la tua decisione R0550 Q-BORDO; nessuna perdita col mouse in movimento). R0550 e R0551 sono congelate.

**L'immagine di serie** è `/home/francesco/aminds-target-images/kernel8-r0551-shipped.img` (937.692 byte, sha256 `45d86e42496df645…`, controllo con `SHA256SUMS`). È il kernel P3 di *Workbench 1.3* che hai provato, con il nome cambiato. I kernel della visita sono stati tolti.


## Visita unica R0551 + R0550 — FATTA il 2026-11-05 – 2026-11-07


**(Era) Una seduta in attesa: la visita unica** (tua R0551 Q7 a: una visita, due insiemi di immagini). **Il foglio completo** è `releases/R0551_Scroll_Delayed_Load/tests/target/run_sheet_visita_unica.md` sul ramo `r0550-r0551-int` (worktree `/home/francesco/projects/r0550-r0551-int-wt`). Circa 80 minuti, dieci avvii:

- **Insieme 1, R0551 da sola (la lineetta di *Capricorn One*):** R1-R3 (i tre titoli, immagine F), poi il **blocco A** delle tue risposte, poi R4-R5 (immagini H dell'Oracolo; **R4 fino a `t=205`, almeno 4.700 righe `[BH]`**).
- **Insieme 2, immagine integrata R0550 + R0551 (l'area mostrata più larga):** P1-P3 (i tre titoli), poi il **blocco B**, poi P4 (tastiera, immagine integrata) e P5 (tastiera, l'immagine di serie `kernel8-r0549-shipped.img` come riferimento), con l'RP2040 collegato.

**Gli avvii, in ordine** (kernel in `/home/francesco/aminds-target-images/`, da copiare come `kernel8.img`; catture in `logs/`):

| avvio | kernel | titolo | file di log | fermati a | verifiche da fare |
|---|---|---|---|---|---|
| R1 | `kernel8-r0551-r1-f-sota.img` | State of the Art | `r0551_r1_sota.log` | `t=260` | banner `r0551-bench-f`; nessuna `FATAL`/`WARNING`; `throttled` 0; `ratio=100` dopo `t=30`; ultima riga di stato con `fmis fskip late early mix fancbad fstall` a 0; come al solito; tearing, scatti, ritardo |
| R2 | `kernel8-r0551-r2-f-capricorn.img` | Capricorn One | `r0551_r2_capricorn.log` | `t=250` | come R1, più: **tra 73 e 94 s nessuna lineetta a destra del nastro**; l'arancione resta tagliato (qui area di oggi) |
| R3 | `kernel8-r0551-r3-f-wb13.img` | Workbench 1.3 | `r0551_r3_wb13.log` | `t=200` | come R1; Workbench come al solito |
| — | **scrivi il blocco A** delle risposte | | | | |
| R4 | `kernel8-r0551-r4-h-capricorn.img` | Capricorn One (H) | `r0551_r4_h_capricorn.log` | `t=205` | banner `r0551-bench-h`; nessuna `FATAL`/`WARNING`; **almeno 4.700 righe `[BH]`**; non guardi lo schermo |
| R5 | `kernel8-r0551-r5-h-wb13.img` | Workbench 1.3 (H) | `r0551_r5_h_wb13.log` | 3.100 `[BH]` o `t=205` | banner `r0551-bench-h`; nessuna `FATAL`/`WARNING`; non guardi lo schermo |
| P1 | `kernel8-int-p1-sota.img` | State of the Art | `int_p1_sota.log` | `t=260` | banner `r0551-bench-i`; **primo minuto: `[R0550] presented area: 672 x 512` e `flip: on n=5`**; nessuna `FATAL`/`WARNING`; `throttled` 0; `ratio=100`; `fstall fmis mix` a 0; **8 punti di bordo in più a sinistra e a destra**; striscia nera sottile a destra prevista |
| P2 | `kernel8-int-p2-capricorn.img` | Capricorn One | `int_p2_capricorn.log` | `t=250` | come P1, più: **verso `t=225-235` la «p» intera**; **tra 73 e 94 s nessuna lineetta** |
| P3 | `kernel8-int-p3-wb13.img` | Workbench 1.3 | `int_p3_wb13.log` | `t=200` | come P1, più: **schermata centrata, blu intorno** |
| — | **scrivi il blocco B** delle risposte | | | | |
| P4 | `kernel8-int-p1-sota.img` (stesso di P1), **RP2040 collegato** | State of the Art | `int_p4_kbd_sota.log` | `t=180` | banner `r0551-bench-i`; nessuna `FATAL`/`WARNING`; da `t=20` mouse 10 s / fermo 10 s fino a `t=170`, ogni tanto un tasto |
| P5 | `kernel8-r0549-p5-f-sota.img` (corretto il 2026-11-07: l'immagine di serie ha Workbench), **solo il mouse** | State of the Art | `int_p5b_kbd_sota_ref.log` | `t=180` | banner `r0549-bench-f`; nessuna `FATAL`/`WARNING`; **stesso copione di P4** |

**I kernel stanno in `/home/francesco/aminds-target-images/`** (controllo: `cd /home/francesco/aminds-target-images && sha256sum -c SHA256SUMS`): `kernel8-r0551-r{1,2,3}-f-*.img`, `kernel8-r0551-r{4,5}-h-*.img`, `kernel8-int-p{1,2,3}-*.img`, `kernel8-r0549-shipped.img`. Firmware `fw-2026-10-06/` come sempre, dischi in `/aminds/disks/` solo **copie**, nessun test di scrittura.

**Se qualcosa si ferma come dice il foglio, non ripetere: mandami la cattura così com'è.** Se si ferma nell'insieme 1, fermati lì (proposta della bozza).

*Le sezioni qui sotto sono la storia delle sedute passate: i percorsi che nominano possono non esistere più.*

## Prima della visita unica (2026-11-01): nessuna seduta in attesa

**Nessuna seduta in attesa.** La seduta di R0549 è fatta e letta il 2026-11-01: catture pulite, `throttled` sempre 0, l'Oracolo sulla scheda dà PASS (*Capricorn One* 12.164 campi uguali, *Workbench 1.3* 3.407). Le tue parole: «fantasmi: no», «la musica finisce insieme alla ballerina- >SI», «free memory 887200», «scatti o lampi no, immagine in ritardo no, firmware del 6 ottobre sì.». Il test di scrittura non è stato fatto («test scrittura no»; il kernel per farlo non l'avevo preparato: un mio errore nel piano). **R0549 è congelata e unita a `main`.** Resoconto: `releases/R0549_Blitter_Idle_Correction/docs/gate4_board_sitting.md`.

**L'immagine di serie** è `/home/francesco/aminds-target-images/kernel8-r0549-shipped.img` (933.028 byte, sha256 `2390fd8dd6268cc6…`, controllo con `SHA256SUMS`). È il kernel F di *Workbench 1.3* che hai provato, con il nome cambiato. I cinque kernel della seduta sono stati tolti.

**Alla prossima seduta, in più (tua decisione del 2026-11-01: «boot tastiera alla prossima seduta sì»):** una boot dell'immagine di serie su *State of the Art* con l'RP2040 collegato e il mouse mosso durante la musica, per misurare se si perdono byte di tastiera o mouse (riga R-KBD-SOTA). Il foglio con i passi lo preparo insieme a quello della prossima seduta.


## R0549 — FATTA il 2026-11-01

**(Era) Una seduta in attesa: R0549, il blitter che lascia libero il bus** (la correzione del Frozen Reference che hai deciso: «R0549: D1 a, D2 sì, D3 a, D4 sì, D5 sì, D6 sì», e dopo la revisione indipendente «R0549: B2 i; B3 sì; B4 ristretta; C5 sì»). Circa 30 minuti, quando vuoi. Il foglio completo, con che cosa guardare e le risposte da darmi, è `releases/R0549_Blitter_Idle_Correction/docs/run_sheet.md` sul ramo `r0549-gate0`.

**I kernel stanno in `/home/francesco/aminds-target-images/`** (controllo: `cd /home/francesco/aminds-target-images && sha256sum -c SHA256SUMS`). Firmware `fw-2026-10-06/` come sempre, `config.txt` da `main`, nessun `armstub*.bin`, dischi in `/aminds/disks/` sempre **copie**.

| avvio | kernel (da copiare come `kernel8.img`) | titolo | cattura in `logs/` | fermati a |
|---|---|---|---|---|
| 1 | `/home/francesco/aminds-target-images/kernel8-r0549-c1-f-sota.img` | State of the Art | `r0549_c1_f_sota.log` | `t=260` |
| 2 | `/home/francesco/aminds-target-images/kernel8-r0549-c2-f-capricorn.img` | Capricorn One | `r0549_c2_f_capricorn.log` | `t=250` |
| 3 | `/home/francesco/aminds-target-images/kernel8-r0549-c3-f-wb13.img` | Workbench 1.3 | `r0549_c3_f_wb13.log` | `t=200` (dopo il test di scrittura) |
| | **qui le tue risposte** | | | |
| 4 | `/home/francesco/aminds-target-images/kernel8-r0549-c4-h-capricorn.img` | Capricorn One | `r0549_c4_h_capricorn.log` | 3.100 righe `[BH]` o `t=205` |
| 5 | `/home/francesco/aminds-target-images/kernel8-r0549-c5-h-wb13.img` | Workbench 1.3 | `r0549_c5_h_wb13.log` | 3.100 righe `[BH]` o `t=205` |

**Che cosa guardare:** *State of the Art*: i fantasmi delle mani nei primi 15-20 s (dovrebbero mancare) e la musica che finisce con la ballerina. *Capricorn One*: come al solito (la lineetta resta, è un altro difetto). *Workbench 1.3*: il numero della memoria libera nella barra del titolo (atteso 887200) e il test di scrittura. Per tutti: scatti o lampi, immagine in ritardo, firmware del 6 ottobre. Gli avvii 4 e 5 non chiedono di guardare niente.

---

*Le sezioni qui sotto sono la storia delle sedute passate: i percorsi che nominano non esistono più.*

## R0546, dopo il congelamento — 2026-10-31 (nessuna seduta)

L'immagine di serie `kernel8-r0546-shipped.img` (sha256 `0e0e8523…`) è stata tolta dalla cartella il 2026-11-01 per far posto ai kernel di R0549; si ricostruisce dal commit di congelamento di R0546.

## R0546, seduta (b) rifatta — FATTA il 2026-10-31 (riga 10, PASS)

**Che cos'è.** È la seduta (b) di R0546, **rifatta da capo con un kernel nuovo**. La prima volta (il 2026-10-16) il kernel nuovo si è **bloccato a `t=75`** al primo avvio, e la seduta si è fermata lì (un blocco è uno STOP e non si ripete: per questo oggi non si ripete quell'avvio, si prova un kernel diverso, quello corretto, come hai deciso tu). Abbiamo trovato **dove** si blocca: nel momento in cui il core 0 pulisce dalla cache il quadro appena finito, chiama anche la routine dell'audio, e lì, solo con il taglio acceso, si ferma. Hai deciso tu, il 2026-10-31: **«R0546: correzione D9; poi release per il livello 2»**. Quindi:
- in questo kernel quella pulizia **non chiama più** la routine dell'audio (la "correzione D9", la stessa del kernel D9 e degli otto kernel X della lotteria, che sono arrivati in fondo senza bloccarsi); tutte le altre attese continuano a chiamarla come prima;
- **che cosa esattamente si inceppi dentro la routine dell'audio non l'abbiamo ancora trovato**: lo cercherà la release successiva ("livello 2"), che toglierà la routine da tutte le pulizie, in tutte le immagini, con una seduta di misura dell'audio.

**Questa volta si giudica:** decidi tu, con le tue parole, se il tearing è sparito.

**È anche l'accettazione del milestone *Components on Cores* sull'immagine finale** (la tua risposta «A4 b» di R0544): i tre avvii del kernel nuovo servono anche per la lettura della velocità, i tre avvii di controllo sono il confronto dello stesso giorno, e i due avvii "H" sono l'Oracolo sulla scheda su *Capricorn One* e *Workbench 1.3*.

**La seduta è tua e solo tua** (è la prova sulla scheda vera: io non la faccio e non la simulo). Io ho preparato i kernel, gli script che leggeranno le catture e questo foglio. **Se qualcosa si ferma come descritto sotto, non ripetere: mandami la cattura.**

**Che cosa è cambiato rispetto al foglio (b) del 15 ottobre:**
1. **la correzione D9** (sopra);
2. **il firmware è quello nuovo**, già sulla scheda: `start4.elf` del 6 ottobre (sha256 `560ead37…`), `fixup4.dat` dello stesso pacchetto, **nessun `armstub*.bin`**, `config.txt` copiato da `main` senza modifiche. È lo stesso della calibrazione ripetuta del 17 ottobre e dei kernel della lotteria;
3. **i numeri fissati dalla calibrazione ripetuta** (il riquadro qui sotto): cambia solo il "momento del cambio";
4. **i kernel sono nuovi e stanno nella cartella unica dei kernel**, `/home/francesco/aminds-target-images/` (dal 2026-10-31 tutti i kernel per la scheda stanno lì e solo lì; le build vecchie, compresi i kernel del 15 ottobre che si bloccano, sono state cancellate). Lì trovi anche il file `SHA256SUMS`: `cd /home/francesco/aminds-target-images && sha256sum -c SHA256SUMS` li controlla tutti in un colpo.

---

## Prima di accendere: i numeri fissati dalla calibrazione ripetuta — puoi porre il veto

> **Valori fissati dalla calibrazione del 2026-10-17 sul firmware nuovo (annotazione A-2) — può porre il veto prima di accendere.**
> Li ho fissati io con le regole che hai approvato (ADR-0084 D11, la tua «Q7 a»), dalla calibrazione che hai ripetuto il 2026-10-17 dopo il cambio della scheda SD e del firmware (esito di nuovo **O2**: il firmware applica il cambio d'immagine **all'inizio del quadro successivo**, mai a metà; nessuna condizione di arresto; il passo 0, parole tue: «ho visto Mi aspetto A, B, 2, 3, 4, senza il 5.»). Sono scritti nell'ADR come "annotazione A-2" e dentro il kernel. **Rispetto al 15 ottobre cambia solo il momento del cambio** (da 4.907 a 6.112 µs prima), perché il firmware nuovo ha risposto, nel caso peggiore misurato, più lentamente (3.112 µs invece di 1.907).
>
> | numero | valore | la regola, in parole semplici |
> |---|---|---|
> | **quanti quadri in memoria** (N) | **5** (come prima) | il firmware ne concede 5 (il sesto, al passo 0, è stato rifiutato: hai visto la "4" al posto della "5"). La regola: il numero più grande che il firmware concede e mostra davvero, fra 5 e 6. |
> | **il momento del cambio** (phi) | **6.112 µs prima** del momento di riferimento (prima: 4.907) | dove la calibrazione ha visto apparire la "A" (passi 8 e 9, come la prima volta), meno il ritardo massimo misurato della chiamata al firmware (3.112 µs). Con l'esito O2 questo numero sposta solo il ritardo dell'immagine, mai un tearing. |
> | **ogni quanto si rimette in passo con lo schermo** (n_1) | **dopo 100 quadri**, poi 400, 1.200 e ogni 1.200 (come prima) | con O2 è fisso a 100; costa un quadro su 1.200 (0,08 %). |
> | **la zona di rispetto per la lettura di temperatura** (H_guard) | **1 ms** (come prima) | il doppio della lettura più lunga misurata (14 µs), arrotondato al millisecondo. |
> | **quando un cambio è "in ritardo"** (L_late) | **10 ms** (mezzo quadro, come prima) | con O2 è mezzo quadro: il contatore `late` deve restare 0. |
> | **l'errore di passo** (`fanc`) | **stampato, non giudicato** | con O2 non ha soglia. |
> | **per quanto si tiene il quadro uscito dallo schermo** | **41 ms dopo la risposta del firmware** (due quadri più 1 ms) | non lo fisso io: è la regola ratificata (A-Q6 b). |
> | (solo per la lettura) J, s_max, L_max | 3.112 µs, 3.112 µs, 7 | servono a classificare la calibrazione (O2) e a calcolare il momento del cambio; nel kernel non c'è nessun altro numero che dipenda da loro. |
>
> **Se vuoi porre il veto su uno di questi numeri, dimmelo prima di accendere:** non si accende niente finché non me lo dici, e la release torna a te. Un numero cambiato dopo che esiste una cattura di questa seduta non è una correzione: è un risultato da riportare.

## Prima di accendere: quante volte un quadro si ripete o salta (misurato sul firmware nuovo, con il taglio acceso)

> **Attenzione: queste cifre NON sono misurate con i numeri di oggi (A-2).** Nessun kernel con il momento del cambio a 6.112 µs è mai stato acceso. Sono misurate **sul firmware nuovo, con il taglio acceso e con la correzione D9**, ma con altri numeri:
> - **il kernel D9** (17 ottobre, *State of the Art* fino a `t=255`, momento del cambio **0** e zona di rispetto 12 ms, i numeri di D2): **su tutto l'avvio 957 quadri ripetuti o saltati su 12.770, cioè il 7,49 %; nel finale con i ballerini (da `t=220` a `t=255`) 135 su 1.753, cioè il 7,70 %**; fino a `t=100`, 310 su 5.008 (6,19 %);
> - **gli otto kernel X della lotteria** (31 ottobre, momento del cambio **4.907 µs**, i numeri del 15 ottobre), **solo fino a `t=100`**: fra il **6,13 %** e il **7,84 %**, tutti insieme **2.871 su 40.314, cioè il 7,12 %**. **Il finale non c'è** (gli avvii si fermavano a `t=100`).
>
> Le ho calcolate con lo stesso programma della seduta (a) e con il suo secondo lettore indipendente (in Perl): danno esattamente lo stesso risultato. In nessuno di questi avvii il contatore `throttled` è mai salito sopra 0, e l'audio non è mai rimasto a secco (`fifo_empty_drains=0`).
>
> Per confronto, il kernel di misura del 15 ottobre (firmware vecchio, momento del cambio 0, **taglio spento**) aveva contato l'8,22 % su tutto l'avvio e il 9,18 % nel finale.
>
> **Che cosa vuol dire.** Il computer Amiga produce un campo ogni 19,967 ms, lo schermo ne mostra uno ogni 20,000 ms: ogni tanto lo stesso quadro resta sullo schermo due volte (una "ripetizione") e poco dopo uno non viene mostrato mai (un "salto"). Sul finale, che lampeggia, una ripetizione seguita da un salto può sembrare **un lampo o uno scatto**. **Nessuna regola lo giudica** (la tua «A-Q4 b»): lo vedi tu, e se lo noti lo dici (vedi le domande alla fine). Le cifre di oggi possono essere un po' diverse: queste informano, non promettono.
>
> **L'avvio di misura non si ripete oggi:** è andato bene nella seduta (a).

---

## I kernel (già pronti)

Li ho costruiti io il 2026-10-31, da cloni puliti, con lo script `releases/R0546_Flip_Core/tests/target/build_flip_images.sh`, che ha superato tutti i suoi controlli:
- i kernel **F** (il flip core con il taglio e la correzione D9) e **G** (il facoltativo, senza taglio) dal commit `8ca283b12178159c6d6b765192bb00b8a4e452a1` del ramo `r0546-gate3`;
- i kernel **S** (il controllo: l'immagine di prima dei core, la stessa delle tue sedute di R0543) con la ricetta di R0543, dal commit `6c5b1c34…`; lo script ha anche controllato che sono identici byte per byte al commit nuovo costruito con un solo interruttore; **sono gli stessi byte dei kernel S del 15 ottobre**;
- i kernel **H** (l'Oracolo sulla scheda) con la ricetta di R0544, **senza modifiche**, dal commit `62c53946…`; lo script ha controllato che l'H costruito dal commit nuovo (con il flip core spento) è identico byte per byte, a parte l'identità del commit scritta dentro; **sono gli stessi byte dei kernel H del 15 ottobre**.

**Si riconoscono dal banner** (la prima riga della cattura): F ha `r0546-bench-f` e ` flip-core=on flip-cut=on`; S ha `r0546-bench-s` e niente `smp-cores`; H ha `r0544-bench-h` e ` board-hash=on id=62c539464045…`; G ha `r0546-bench-g` e ` flip-core=on` senza `flip-cut`. **Il kernel F di oggi e quello del 15 ottobre hanno lo stesso nome e lo stesso banner**: si distinguono dallo sha256 (quelli vecchi sono stati cancellati) e, nella cattura, dalla riga `[R0546] flip core: started (nbuf=5 cut=1 phi=-6112 m=1000)` (quello vecchio diceva `phi=-4907`).

| avvio | kernel | titolo | da copiare sulla scheda **rinominato `kernel8.img`** | byte | sha256 (inizio) | disco in `/aminds/disks/` | cattura (in `logs/`) | fermati a |
|---|---|---|---|---|---|---|---|---|
| **1** | **F** | State of the Art | `/home/francesco/aminds-target-images/kernel8-r0546-c1-f-sota.img` | 933076 | `adc969dca5dd9404…` | `State of the Art (Spaceballs).adf` | `r0546_c1_f_sota.log` | **`t=260`** |
| **2** | **F** | Capricorn One | `/home/francesco/aminds-target-images/kernel8-r0546-c2-f-capricorn.img` | 933060 | `10a821b3697ee4ca…` | `Capricorn One (Cydonia).adf` | `r0546_c2_f_capricorn.log` | **`t=205`** |
| **3** | **F** | Workbench 1.3 | `/home/francesco/aminds-target-images/kernel8-r0546-c3-f-wb13.img` | 933028 | `5564ebd95517f447…` | `Wb13_1.adf` | `r0546_c3_f_wb13.log` | **`t=200`** |
| | | **qui scrivi le tue risposte (sotto) prima di andare avanti** | | | | | | |
| **4** | **S** | State of the Art | `/home/francesco/aminds-target-images/kernel8-r0546-c4-s-sota.img` | 913188 | `fc7da63a968b5406…` | `State of the Art (Spaceballs).adf` | `r0546_c4_s_sota.log` | **`t=180`** |
| **5** | **S** | Capricorn One | `/home/francesco/aminds-target-images/kernel8-r0546-c5-s-capricorn.img` | 913180 | `3da90bee416a0b10…` | `Capricorn One (Cydonia).adf` | `r0546_c5_s_capricorn.log` | **`t=205`** |
| **6** | **S** | Workbench 1.3 | `/home/francesco/aminds-target-images/kernel8-r0546-c6-s-wb13.img` | 913140 | `9d6e494e612f68c0…` | `Wb13_1.adf` | `r0546_c6_s_wb13.log` | **`t=200`** |
| **7** | **H** | Capricorn One | `/home/francesco/aminds-target-images/kernel8-r0546-c7-h-capricorn.img` | 941928 | `77eecaf595330030…` | `Capricorn One (Cydonia).adf` | `r0546_c7_h_capricorn.log` | **3.100 righe `[BH]`** (o `t=205`) |
| **8** | **H** | Workbench 1.3 | `/home/francesco/aminds-target-images/kernel8-r0546-c8-h-wb13.img` | 941896 | `32443646899412bd…` | `Wb13_1.adf` | `r0546_c8_h_wb13.log` | **3.100 righe `[BH]`** (o `t=205`) |
| **9** (facoltativo) | **G** | State of the Art | `/home/francesco/aminds-target-images/kernel8-r0546-c9-g-sota.img` | 933068 | `f1605adc1c3ef2fa…` | `State of the Art (Spaceballs).adf` | `r0546_c9_g_sota.log` | **`t=180`** |

**Gli sha256 completi** (prima di copiare un kernel, **controllalo** con `sha256sum <file>`: il kernel F di oggi e quello del 15 ottobre sono quasi uguali; sono anche in `releases/R0546_Flip_Core/tests/target/bench_images_r0546.txt`):

- `kernel8-r0546-c1-f-sota.img`: 933076 byte, `adc969dca5dd9404d705374051e3fc9f2c07b420c20a846a7bd51e87bb953d4f`
- `kernel8-r0546-c2-f-capricorn.img`: 933060 byte, `10a821b3697ee4cac21e00749844cb451eb7795d6dc79b375aa3570b909a15c8`
- `kernel8-r0546-c3-f-wb13.img`: 933028 byte, `5564ebd95517f447b117c139e699264527ec6ef5192eaec41c8999cabf21cb85`
- `kernel8-r0546-c4-s-sota.img`: 913188 byte, `fc7da63a968b54069d55257d9538b97fb9edfd9646858cae1007bfddd083db6d`
- `kernel8-r0546-c5-s-capricorn.img`: 913180 byte, `3da90bee416a0b10764b0a31ccd8379de61c7d80d00cf38d5ad5c4dd5242423c`
- `kernel8-r0546-c6-s-wb13.img`: 913140 byte, `9d6e494e612f68c0f81b49dc3f9525556b36f11b23c1e0b6b5283dac95ed5e51`
- `kernel8-r0546-c7-h-capricorn.img`: 941928 byte, `77eecaf5953300301adb6d27a913729927fb876183c53a179de75525e957f08b`
- `kernel8-r0546-c8-h-wb13.img`: 941896 byte, `32443646899412bdc7749188b432dc6499e671f927a9c8854213253ca62c96f7`
- `kernel8-r0546-c9-g-sota.img` (facoltativo): 933068 byte, `f1605adc1c3ef2fac4d33e407615eeff082fe7afbf0b6ee7b6fdc0f41b41eef3`

**Il firmware e `config.txt` restano come sono ora sulla scheda**: `start4.elf` del 6 ottobre (sha256 `560ead37044d849325755d3684ac1f74654b3ce6450604a42df6dd832cda9ede`), `fixup4.dat` dello stesso pacchetto, **nessun `armstub*.bin`**, `config.txt` copiato da `main` (`src/hal/rpi4/config.txt`) senza modifiche. **Se qualcosa di questo è cambiato dal 31 ottobre, dimmelo prima di cominciare.**

**Sempre COPIE sulla scheda, mai gli originali.** I dischetti sono copie dei file di `~/Amiga_Floppy/`; gli originali non si toccano.

---

## Collegamenti e alimentazione (come l'ultima volta)

- Filo RX dell'adattatore seriale sul Pi GPIO14 (pin 8), il filo del Pico come sempre (Pico GP0 → GPIO15). **Masse comuni:** Pi pin 6, massa dell'adattatore e massa del Pico.
- **Mani a posto:** né tastiera, né mouse, né joystick durante gli avvii. **Non toccare niente.**
- Il Pi dal suo alimentatore; HDMI collegato come sempre, **allo stesso schermo delle sedute precedenti**.
- La scheda SD è la stessa per tutti gli avvii; cambiano il `kernel8.img` e il dischetto in `/aminds/disks/` (**solo** quello dell'avvio, con il nome esatto; gli altri nella cartella `parcheggio`).

## La cattura (come sempre)

Aprila **prima** di accendere, chiudila **dopo** lo spegnimento; il nome è quello della tabella. **I nomi sono nuovi** (`r0546_c…`), così le catture del 16 ottobre (`r0546_b1_f_sota.log`) restano come sono. Vanno bene tutti e due i modi:

```sh
picocom -b 115200 /dev/ttyUSB0 --logfile /home/francesco/projects/Aminds/logs/r0546_c1_f_sota.log
```

oppure

```sh
stty -F /dev/ttyUSB0 115200 raw -echo
cat /dev/ttyUSB0 | tee /home/francesco/projects/Aminds/logs/r0546_c1_f_sota.log
```

(Le righe di picocom stesso, all'inizio e alla fine, le tolgono gli strumenti: la tua «D1 a». L'ultima riga tagliata dallo spegnimento non è un danno: la tua «R0542 riga tagliata: a.».)

Per seguire gli avvii F, S e G in un secondo terminale (cambia il nome del file a ogni avvio):

```sh
watch -n 5 "grep -a '^\[R0449 KS\] t=' /home/francesco/projects/Aminds/logs/r0546_c1_f_sota.log | tail -1 | grep -aoE '^\[R0449 KS\] t=[0-9]+s|ratio=[0-9]+|wk=[0-9/]+|flip: [a-z]+'"
```

Per gli avvii H (si contano le righe `[BH]`, non il `t=`):

```sh
watch -n 5 "grep -ac '^\[BH\]' /home/francesco/projects/Aminds/logs/r0546_c7_h_capricorn.log"
```

**L'avvio a freddo, ogni volta:** stacca l'alimentatore, **aspetta 5 secondi**, riattaccalo, con la cattura già aperta. La demo o il disco partono da soli.

---

## Gli avvii 1–3: il kernel nuovo (F) — qui guardi e giudichi tu

**L'ordine:** prima i tre F (l'immagine mentre l'occhio è fresco), poi le risposte, poi i tre S, poi i due H.

**Il punto delicato è `t=75`** sui primi due avvii: è lì che il kernel del 15 ottobre si bloccava. Se l'immagine e la musica si fermano e le righe di stato smettono di arrivare, **è uno STOP**: aspetta 15 secondi senza righe nuove, stacca, chiudi la cattura, **non ripetere** e mandami la cattura.

**Che cosa guardare** (le scene che hai indicato tu, «Q6»):

- **Avvio 1, *State of the Art*** (fino a `t=260`, circa 4 minuti e mezzo):
  - **le scritte all'inizio**;
  - **da `t=155` a `t=190`** (comincia a guardare da `t=155`);
  - **il finale con i ballerini, da circa `t=220` a `t=255`** (per questo l'avvio arriva a `t=260`).
- **Avvio 2, *Capricorn One*** (fino a `t=205`): l'immagine ferma e quando si muove.
- **Avvio 3, *Workbench 1.3*** (fino a `t=200`): la scrivania e quando qualcosa si muove sullo schermo.

**Che cosa notare:** il **tearing** (la riga orizzontale dove l'immagine sopra e quella sotto non combaciano), **lampi o scatti**, se l'immagine ti sembra **in ritardo**, e qualsiasi cosa sbagliata nell'**immagine** o nel **suono** (anche un suono che "gracchia" o si interrompe: la correzione tocca un punto in cui prima si dava da mangiare all'audio).

**Due differenze volute, che non sono difetti:**
1. ogni quadro mostrato contiene **un campo solo** (prima, in alcuni momenti di *State of the Art*, un quadro mescolava le righe in alto di un campo con quelle del precedente);
2. l'immagine arriva **un po' più tardi** (al massimo circa un quadro, 20 ms) perché il cambio aspetta lo schermo vuoto.

**Quando fermarsi:** quando l'ultima riga di stato arriva al `t=` della tabella, stacca l'alimentatore e chiudi la cattura. Non fermarti prima (una cattura corta si ripete). Se la cattura risultasse danneggiata, si ripete una volta.

## Dopo l'avvio 3: scrivi le tue risposte (prima di andare avanti)

Scrivile con le tue parole, in un messaggio o su un foglio, **prima** degli avvii S: così l'immagine è fresca. Per ogni titolo una parola sola fra quattro:

- *State of the Art*: il tearing, sulle scene indicate, è **sparito / meno / come prima / peggio**
- *Capricorn One*: il tearing è **sparito / meno / come prima / peggio**
- *Workbench 1.3*: il tearing è **sparito / meno / come prima / peggio**
- **immagine e suono, a parte il tearing, a parte "un campo per quadro" e a parte il piccolo ritardo voluti, come al solito: sì / no**
- **ho visto scatti o lampeggi, per esempio nel finale con i ballerini: sì / no**
- **ho notato che l'immagine è in ritardo: sì / no**
- **il firmware è lo stesso della calibrazione del 17 ottobre** (`start4.elf` del 6 ottobre, nessun `armstub*.bin`, `config.txt` di `main`): **sì / no**
- e qualsiasi altra cosa vuoi dire (la copio parola per parola, in italiano).

"Come prima" vuol dire **come con R0543** (l'immagine che si spedisce oggi), non come il kernel del 15 ottobre, che si bloccava.

Se una tua risposta non sta in una di queste parole (per esempio «non come al solito» per un lampo soltanto), **ti chiederò quale intendi**: non la interpreto io.

---

## Gli avvii 4–6: il controllo (S) — nessun giudizio

Sono gli stessi kernel di prima dei core che hai già usato con R0543 (ricostruiti oggi con il nome `r0546-bench-s`, identici a quelli del 15 ottobre). Servono a confrontare, lo stesso giorno, la velocità e lo stato della macchina. **Non serve guardare niente.** *State of the Art* si ferma a `t=180`, *Capricorn One* a `t=205`, *Workbench 1.3* a `t=200`.

## Gli avvii 7–8: l'Oracolo sulla scheda (H) — nessun giudizio

L'immagine "hash" calcola sulla scheda, quadro per quadro, la stessa impronta che calcola il PC: io poi le confronto. Prima *Capricorn One*, poi *Workbench 1.3* (l'ordine conta). **Quando fermarsi:** quando la cattura ha **almeno 3.100 righe `[BH]`** (il `watch` sopra) **oppure** la riga di stato arriva a `t=205`; poi stacca e chiudi la cattura.

## L'avvio 9 (facoltativo): G, senza il taglio

**Solo se**, per *State of the Art*, la tua risposta è stata **«meno»** o **«come prima»**. È lo stesso kernel nuovo con il taglio spento, *State of the Art* fino a `t=180`: serve a capire quale dei due tipi di tearing resta. (Senza il taglio la correzione D9 non c'è: in quel kernel la pulizia chiama la routine dell'audio come prima, come nei kernel M e D3, che sono sempre arrivati in fondo.) Guarda le stesse scene (le scritte, `t=155`–`t=180`) e dimmi: il tearing è **sparito / meno / come prima / peggio** rispetto a prima di R0546. **Non cambia l'esito della seduta.**

---

## Che cosa è normale

- **F:** il banner con `r0546-bench-f … smp-cores=on flip-core=on flip-cut=on`; **una** riga `[SMP] cores 1-3 arrived 3/3 … core0-fp=ok …`; poi tre righe `[R0546] flip core: grant ok (virt_h=2560)`, **`[R0546] flip core: started (nbuf=5 cut=1 phi=-6112 m=1000)`** e `[R0546] flip core: anchored period_us=…` (circa 20000). Nelle righe di stato, al posto di ` vs: off`, un blocco che comincia con **` flip: on n=5 cut=1 mode=O2 phi=-6112 m=1000 …`**, e ` wk=<numero>/0/1`: **il primo numero cresce** (è il core 1, Denise), **il secondo resta 0** (il core 2 fa il flip, non dorme più: è giusto così). **Le righe di stato continuano dopo `t=75`.**
- **S:** niente `smp-cores` nel banner, ` vs: off` e ` wk=3/2/1` sempre uguale.
- **H:** il banner con `r0544-bench-h … smp-cores=on … board-hash=on id=62c539464045b701b1499b4ab0c6c9ef67e50bfe`, righe `[BH]` e `[BF]` (due per quadro) e, nelle righe di stato, un pezzo finale ` cores: kind=h …`.
- In tutti: righe di stato ogni 5 secondi; l'ultima riga può essere tagliata dallo spegnimento.

## Che cosa ferma la seduta — fermati e dimmelo, non ripetere

La macchina è deterministica: una ripetizione nasconderebbe la prova.

- **Un blocco** (le righe smettono di arrivare, l'immagine e la musica si fermano), **anche a `t=75`**; una riga che comincia con `FATAL`, **qualsiasi riga con `WARNING`** (anche `WARNING flip-mbox`, `flip-stall`, `flip-anchor`, `flip-offset`), un `[FAIL]`; una cattura vuota o che finisce dopo `[BOOT] 3`.
- **In un kernel F:** un `throttled` diverso da `0x00000000` (il core 2 lavora sempre: se la scheda si scalda fino a rallentare è un risultato, non un avvio da rifare); la scritta ` flip: refused`; il primo numero di `wk` che non cresce.
- **Se l'immagine o il suono di un avvio F ti sembrano diversi dal solito** (a parte le due differenze volute): dimmelo, è uno STOP con un risultato.

## Che cosa si ripete — solo su mia indicazione, una volta per avvio

Una cattura danneggiata (un byte perso, un'interruzione), il disco o il kernel sbagliati (per esempio **`phi=-4907` nella riga `started` di un avvio F**: vorrebbe dire che è stato copiato il kernel vecchio del 15 ottobre), un `throttled` diverso da zero **in un avvio S o H**. **Ogni avvio si ripete al massimo una volta:** se la ripetizione dello stesso avvio è di nuovo da rifare, è uno STOP.

---

## La regola che decide, esattamente come l'hai ratificata (ADR-0084 D12.4)

> *"The outcome rules: his statement decides only if every combination has a declared outcome. Precedence: the first row that applies decides. Instrument means F1-F3 and F6 and the Oracle boots (under A-Q4 (a), F4 joins Instrument: rows 6 and 8). A boot with capture damage, a wrong diskette, or `throttled` above 0 on an S or H boot is an invalid boot, repeated at most once per boot; a second invalid boot of the same kind is a STOP; every other validity failure is hard (row 1). The speedup reading's verdict (UNAMBIGUOUS, AMBIGUOUS exit 4) does not change this table: it is the milestone's acceptance reading, reported to Francesco beside the outcome, whatever the outcome is; in the cases where the shipped image stays flip-off (item 5, the contingency) the C' reading of this day is printed as "not the shipped image" and the acceptance waits for the later short sitting.*
> *1. hard - a hang, a `FATAL`, any `WARNING`, a `[FAIL]`, a hash difference, a constant `wk`, `fmis` above 0, `throttled` above 0 on an F boot, R0543's tier 3 (ADR-0082 D3: "tier 3 stops; nothing is merged"), F5 failing (R0543's validity rules V1-V4 and V6-V8, or its tier 3; a tier 2, an undetermined reading and a `hage_ms` above 2 s are row 8, not this row), or any other V-rule failure: STOP with a finding, never repeated. A tier-3 reading can therefore never reach PASS.*
> *2. `firmware_same: no`: the sitting is not read. R-FLIP-FIRMWARE's trigger has fired and sitting (a)'s numbers are void; the release returns to Francesco. The session may propose re-running (a), and never chooses.*
> *3. no `statement.txt`: not a pass (silence is not consent).*
> *4. tearing (worst title) as before or worse: STOP with a finding (the diagnostic boot of item 6 is his call). This is the row that catches a fixed-position application (D11).*
> *5. picture and sound otherwise not as usual: STOP with a finding.*
> *6. an instrument failure (F1-F3, F6) and tearing not gone: STOP with a finding.*
> *7. tearing less: PARTIAL, to Francesco, never accepted by the session; the default stays OFF.*
> *8. F5 at ADR-0082 D3's tier 2 or undetermined (ADR-0082 D6's `n(H) < 5`, or an undetermined throttle reading), or an instrument failure with tearing gone: PARTIAL, to Francesco.*
> *9. he saw flashing or stutter: PARTIAL (R-FLIP-CADENCE's trigger has fired; A-Q4 is reopened); this is the row a statement that names only the finale's flash takes - not a STOP and not a "not as usual".*
> *10. otherwise: PASS (tearing gone on all three titles, picture and sound as usual, no stutter, the instrument and the Oracle clean). If `lag_noticed` is yes beside this row the outcome is "PASS, Q5 reopened (R-FLIP-LATENCY)": the freeze waits for his answer. `lag_noticed` beside any other row is printed and changes nothing."*

**In parole semplici** (si legge dall'alto: vale la prima riga che si applica):

1. un guasto vero (**un blocco, come quello a `t=75`**, un `FATAL`, un `WARNING`, l'Oracolo che trova una differenza, la scheda che rallenta per il calore in un avvio F, il kernel nuovo più lento di quello di controllo oltre la soglia di R0543…): **STOP**, con un risultato da studiare; non si ripete;
2. il firmware **non** è quello della calibrazione del 17 ottobre: la seduta **non si legge** (i numeri A-2 non valgono più) e la release torna a te;
3. nessuna tua risposta: **non è un PASS** (il silenzio non è consenso);
4. il tearing, sul titolo peggiore, è **come prima** o **peggio**: **STOP**;
5. immagine o suono **non come al solito**: **STOP**;
6. uno strumento del flip non torna e il tearing non è sparito: **STOP**;
7. il tearing è **meno** ma non sparito: **PARZIALE** (decidi tu; io non lo accetto mai da solo);
8. la velocità solo "fascia 2" di R0543, o una misura indeterminata, o uno strumento che non torna con il tearing sparito: **PARZIALE**;
9. hai visto **scatti o lampeggi**: **PARZIALE** (il problema della cadenza torna aperto);
10. altrimenti: **PASS**. Se però hai notato l'immagine **in ritardo**, il PASS aspetta la tua decisione sul ritardo prima del congelamento.

**Se l'esito non è PASS**, l'immagine che si spedisce resta quella di oggi (senza flip core), e il ramo resta come prova. **La lettura della velocità** (l'accettazione del milestone) viene stampata **accanto** all'esito e non lo cambia.

---

## Dopo la seduta, dimmi (con le tue parole)

1. Che le catture sono in `logs/` con i nomi della tabella (`r0546_c1_f_sota.log` … `r0546_c8_h_wb13.log`, e `r0546_c9_g_sota.log` se hai fatto il facoltativo).
2. **Le tue risposte** dopo l'avvio 3 (il tearing per titolo, immagine e suono, scatti o lampeggi, il ritardo).
3. **Il firmware è lo stesso** della calibrazione del 17 ottobre (`start4.elf` del 6 ottobre, nessun `armstub*.bin`, `config.txt` di `main`)?
4. Se hai fatto l'avvio 9: il tearing di G su *State of the Art*.
5. Qualsiasi cosa strana che hai notato (anche solo un dubbio), **in particolare sul suono**.

**Questa seduta è anche la lettura di accettazione del milestone** *Components on Cores* (la tua «A4 b» di R0544): la lettura della velocità sui tre avvii F e sui tre S, e l'Oracolo sui due H, si fanno da queste catture.

**Poi io lancio sul PC** (non serve che tu faccia niente): il confronto dei due avvii H con l'host (`tools/board_compare_exit.sh`, con gli strumenti costruiti dalla stessa ricetta di R0544 in `/home/francesco/aminds-build/r0546-b2/build-r0544-cmp`), poi le due letture indipendenti della regola (Python e Perl, devono dare la stessa riga finale), con le tue risposte copiate parola per parola nel file `statement.txt`:

```sh
REFEXPORT_NEW=/home/francesco/aminds-build/r0546-b2/build-r0544-cmp/refexport_new ORACLE=/home/francesco/aminds-build/r0546-b2/build-r0544-cmp/oracle \
  bash tools/board_compare_exit.sh logs/r0546_c7_h_capricorn.log /home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom "/home/francesco/Amiga_Floppy/Capricorn One (Cydonia).adf" > logs/r0546_c7_h_capricorn.cmp.out
#   (lo stesso per r0546_c8_h_wb13 con Wb13_1.adf; e tests/check_cores_log_grammar.sh su ogni cattura H > .gram.out)
python3 -I -B releases/R0546_Flip_Core/tests/host/flip_sitting_rule.py logs/r0546_c{1_f_sota,2_f_capricorn,3_f_wb13,4_s_sota,5_s_capricorn,6_s_wb13}.log \
  --statement statement.txt --oracle logs/r0546_c7_h_capricorn.{log,cmp.out,gram.out} logs/r0546_c8_h_wb13.{log,cmp.out,gram.out} \
  --h-id 62c539464045b701b1499b4ab0c6c9ef67e50bfe --images releases/R0546_Flip_Core/tests/target/bench_images_r0546.txt --commit 8ca283b1 --speedup [--g logs/r0546_c9_g_sota.log]
bash releases/R0546_Flip_Core/tests/host/flip_sitting_rule_2.sh  (gli stessi file)
```

**Durata:** circa 45 minuti in tutto (tre avvii F da 3,5–4,5 minuti, tre S da 3,5–4,5, due H da circa 2 minuti, più i cambi di scheda; il facoltativo circa 3,5 minuti).

---

*Prima di questa:* **Una seduta in attesa (anche in più giorni): R0546, la prova su più disposizioni — 16 kernel U, poi 16 kernel X, a gruppi di 8.** Le sedute di diagnosi qui sotto sono fatte (D9 in fondo; D10 e D10r in fondo). Il foglio è la copia di `releases/R0546_Flip_Core/docs/run_sheet_lottery.md` del ramo `r0546-gate3` (commit `8aed103a`).

## R0546, prova su più disposizioni

**Che cos'è.** Hai scritto **«ok test con più disposizioni»**. Questo foglio contiene quella prova.

**Perché.** Il blocco a `t=75` è capriccioso: ogni volta che ho cambiato anche poco il programma intorno al punto del blocco (D4, D9, D10, D10r), il blocco è sparito. Quindi un solo avvio riuscito non dimostra niente: potrebbe essere solo che il programma è finito in memoria in una "disposizione" fortunata. Per questo la prova usa **16 disposizioni diverse dello stesso programma**:

- **Gruppo U (16 kernel, da `u00` a `u15`):** il kernel **F**, quello che si blocca, **senza nessuna correzione**, sistemato in memoria in 16 modi diversi. Il programma è identico; cambia solo **dove** stanno le sue parti in memoria (come succede quando si ricompila). **`u00` è proprio F**, identico byte per byte (nel banner vedrai `r0546-bench-f`).
- **Gruppo X (16 kernel, da `x00` a `x15`):** lo stesso, **con la correzione candidata** (quella di D9: durante la "pulizia" dell'immagine appena disegnata il core 0 non si ferma a dare da mangiare alla musica), nelle **stesse 16 disposizioni**.

**Come si legge (deciso adesso, prima di ogni avvio):** se U si blocca in almeno 2 disposizioni e X in nessuna, la correzione è dimostrata; se X si blocca anche una sola volta, non lo è; se U si blocca in 0 o 1 disposizioni, la prova non dice niente. **Non devi giudicare tu**: annoti e vai avanti, la lettura la faccio io con due programmi indipendenti.

**Sono kernel di diagnosi (U) e candidati (X), non il prodotto.** La seduta è tua e solo tua (è la prova sulla scheda vera: io non la faccio e non la simulo). **Nulla viene giudicato durante la seduta.**

---

## 0. Preparare la scheda (com'è adesso, una volta sola)

Sulla partizione di avvio (FAT32), **senza cambiare niente rispetto all'ultima volta**:

1. **`start4.elf`** del 6 ottobre e il suo **`fixup4.dat`**, quelli già sulla scheda (copia in `/home/francesco/aminds-target-images/fw-2026-10-06/`). **Nessun `armstub*.bin`.**
2. **`config.txt`** copiato da `src/hal/rpi4/config.txt` del ramo `main` (`/home/francesco/projects/Aminds/src/hal/rpi4/config.txt`), senza modifiche. Se è già sulla scheda, lascialo così.
3. In **`/aminds/disks/`** solo una **COPIA** di `State of the Art (Spaceballs).adf` (l'originale in `~/Amiga_Floppy/` non si tocca), più la cartella **`parcheggio`** per gli altri dischetti.
4. A ogni avvio cambia **solo** `kernel8.img`.

**Se hai cambiato qualcosa sulla scheda** (firmware, `config.txt`) dall'ultima seduta, **dimmelo prima di cominciare.**

---

## 1. Ogni avvio, sempre uguale

1. **Copia il kernel** della riga come `kernel8.img` sulla scheda.
2. **Controlla lo sha256 sulla scheda** (importante: i 32 file hanno quasi la stessa dimensione e si confondono facilmente):
   ```sh
   sha256sum /percorso/della/scheda/kernel8.img
   ```
   Le **prime 8 cifre** devono essere quelle della colonna «sha256 (prime 8)» della tabella; la colonna intera è sotto, se vuoi il controllo completo. **Se non coincidono, non avviare:** ricopia.
3. **Apri la cattura** con il nome della riga, **prima** di accendere:
   ```sh
   picocom -b 115200 /dev/ttyUSB0 --logfile /home/francesco/projects/Aminds/logs/r0546_lu00_sota.log
   ```
   (cambia `lu00` con il nome della riga: `lu01`, …, `lx15`).
4. **Avvio a freddo:** stacca l'alimentatore, aspetta 5 secondi, riattaccalo. **Non toccare niente.**
5. **Fino a `t=100`.** Per seguire il tempo, in un secondo terminale:
   ```sh
   watch -n 5 "grep -a '^\[R0449 KS\] t=' /home/francesco/projects/Aminds/logs/r0546_lu00_sota.log | tail -1 | grep -aoE '^\[R0449 KS\] t=[0-9]+s'"
   ```
   - **Se arriva a `t=100`:** stacca l'alimentatore, chiudi la cattura. Fatto.
   - **Se si blocca** (per **15 secondi** non arriva nessuna nuova riga `t=`; di solito l'immagine si congela e la musica si ferma): **annota l'ultimo `t=`**, poi stacca l'alimentatore e chiudi la cattura. Fatto. **Il blocco non è un errore della seduta: è un risultato.** Non ripetere l'avvio.
6. Spunta la riga nella lista in fondo e passa alla successiva.

**Un avvio dura circa 2 minuti e mezzo** (copia, controllo, 100 secondi, spegnimento).

---

## 2. L'ordine: prima tutto U, poi tutto X

**Prima i 16 avvii U (`u00` … `u15`), poi i 16 avvii X (`x00` … `x15`).** Puoi dividere in **sedute da 8 avvii** (circa 20-25 minuti ciascuna), in giorni diversi se vuoi:

| seduta | avvii |
|---|---|
| 1 | `u00` … `u07` |
| 2 | `u08` … `u15` |
| 3 | `x00` … `x07` |
| 4 | `x08` … `x15` |

Tra una seduta e l'altra **non cambiare niente sulla scheda** tranne `kernel8.img`. Se tra due sedute cambia qualcosa (firmware, `config.txt`, alimentatore, schermo), **dimmelo**.

---

## 3. I kernel (già pronti)

Costruiti dal commit **`d7c99960`** del ramo `r0546-gate3` (e ricostruiti identici, byte per byte, dal commit `2adf46ba`) (tabella completa anche in `releases/R0546_Flip_Core/tests/target/lot_images_r0546.txt`). Ogni kernel è il file `kernel8.img` nella sua cartella dentro `/home/francesco/projects/r0546-gate3-wt/`.

| n. | avvio | file da copiare come `kernel8.img` | banner | byte | sha256 (prime 8) | cattura (in `logs/`) |
|---|---|---|---|---|---|---|
| 1 | **`u00`** (è F) | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-u00/kernel8.img` | `r0546-bench-f` | 933076 | **`3ad0408d`** | `r0546_lu00_sota.log` |
| 2 | **`u01`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-u01/kernel8.img` | `r0546-lot-u01` | 933096 | **`d896449b`** | `r0546_lu01_sota.log` |
| 3 | **`u02`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-u02/kernel8.img` | `r0546-lot-u02` | 933116 | **`5b332731`** | `r0546_lu02_sota.log` |
| 4 | **`u03`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-u03/kernel8.img` | `r0546-lot-u03` | 933136 | **`a2282b34`** | `r0546_lu03_sota.log` |
| 5 | **`u04`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-u04/kernel8.img` | `r0546-lot-u04` | 933092 | **`13c4a9f2`** | `r0546_lu04_sota.log` |
| 6 | **`u05`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-u05/kernel8.img` | `r0546-lot-u05` | 933112 | **`12fb7195`** | `r0546_lu05_sota.log` |
| 7 | **`u06`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-u06/kernel8.img` | `r0546-lot-u06` | 933132 | **`46286d4c`** | `r0546_lu06_sota.log` |
| 8 | **`u07`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-u07/kernel8.img` | `r0546-lot-u07` | 933088 | **`0c471a81`** | `r0546_lu07_sota.log` |
| 9 | **`u08`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-u08/kernel8.img` | `r0546-lot-u08` | 933108 | **`2c4116bd`** | `r0546_lu08_sota.log` |
| 10 | **`u09`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-u09/kernel8.img` | `r0546-lot-u09` | 933128 | **`23be9d84`** | `r0546_lu09_sota.log` |
| 11 | **`u10`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-u10/kernel8.img` | `r0546-lot-u10` | 933084 | **`f449dfbc`** | `r0546_lu10_sota.log` |
| 12 | **`u11`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-u11/kernel8.img` | `r0546-lot-u11` | 933104 | **`f6148f85`** | `r0546_lu11_sota.log` |
| 13 | **`u12`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-u12/kernel8.img` | `r0546-lot-u12` | 933124 | **`6154fe28`** | `r0546_lu12_sota.log` |
| 14 | **`u13`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-u13/kernel8.img` | `r0546-lot-u13` | 933080 | **`7790b895`** | `r0546_lu13_sota.log` |
| 15 | **`u14`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-u14/kernel8.img` | `r0546-lot-u14` | 933100 | **`a8a453f7`** | `r0546_lu14_sota.log` |
| 16 | **`u15`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-u15/kernel8.img` | `r0546-lot-u15` | 933120 | **`fc5fa397`** | `r0546_lu15_sota.log` |
| 17 | **`x00`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-x00/kernel8.img` | `r0546-lot-x00` | 933076 | **`d3146903`** | `r0546_lx00_sota.log` |
| 18 | **`x01`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-x01/kernel8.img` | `r0546-lot-x01` | 933096 | **`4ff01423`** | `r0546_lx01_sota.log` |
| 19 | **`x02`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-x02/kernel8.img` | `r0546-lot-x02` | 933116 | **`749bee75`** | `r0546_lx02_sota.log` |
| 20 | **`x03`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-x03/kernel8.img` | `r0546-lot-x03` | 933136 | **`1f35d2f7`** | `r0546_lx03_sota.log` |
| 21 | **`x04`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-x04/kernel8.img` | `r0546-lot-x04` | 933092 | **`cd493b0d`** | `r0546_lx04_sota.log` |
| 22 | **`x05`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-x05/kernel8.img` | `r0546-lot-x05` | 933112 | **`0b326f7a`** | `r0546_lx05_sota.log` |
| 23 | **`x06`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-x06/kernel8.img` | `r0546-lot-x06` | 933132 | **`643caf37`** | `r0546_lx06_sota.log` |
| 24 | **`x07`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-x07/kernel8.img` | `r0546-lot-x07` | 933088 | **`8666a126`** | `r0546_lx07_sota.log` |
| 25 | **`x08`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-x08/kernel8.img` | `r0546-lot-x08` | 933108 | **`e003a1bf`** | `r0546_lx08_sota.log` |
| 26 | **`x09`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-x09/kernel8.img` | `r0546-lot-x09` | 933128 | **`ef1191b0`** | `r0546_lx09_sota.log` |
| 27 | **`x10`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-x10/kernel8.img` | `r0546-lot-x10` | 933084 | **`d9eee248`** | `r0546_lx10_sota.log` |
| 28 | **`x11`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-x11/kernel8.img` | `r0546-lot-x11` | 933104 | **`65360295`** | `r0546_lx11_sota.log` |
| 29 | **`x12`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-x12/kernel8.img` | `r0546-lot-x12` | 933124 | **`b9b9327f`** | `r0546_lx12_sota.log` |
| 30 | **`x13`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-x13/kernel8.img` | `r0546-lot-x13` | 933080 | **`e43f8329`** | `r0546_lx13_sota.log` |
| 31 | **`x14`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-x14/kernel8.img` | `r0546-lot-x14` | 933100 | **`bcdfb885`** | `r0546_lx14_sota.log` |
| 32 | **`x15`** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-lot-x15/kernel8.img` | `r0546-lot-x15` | 933120 | **`e3ce95c4`** | `r0546_lx15_sota.log` |

**Gli sha256 completi** (per il controllo completo: `sha256sum` sulla scheda deve dare esattamente il valore della riga):

```
3ad0408d9f6ad5f8139b0d0f84bc13aa137133b14afc28904fe6c04b14b650eb  u00
d896449bd7d52fdbe51ffc9f1c999488d8c8fde836ec0ff48762bcd5a3fb296f  u01
5b332731458553bd7996b02a84fe12b80785afe0065f3e3c2abd6463f094d39f  u02
a2282b34c1d8da3cc8d860ab5753bff5ef14ecf8c14f6d70aa9230028a8aa9ba  u03
13c4a9f21a7b3eccb026783a3a8714d7511ed9e376390a72bf17f4d0e971e4dd  u04
12fb7195166265634946280253e5f0ca52188d39547292510d15b1beb2e09418  u05
46286d4c3f8dd9003b0899cec79d713ff1e0b42c020c443d91a73ddda127059e  u06
0c471a81a85c8a9b900be1697723ef50812f34534b8a30573711b8b44c0c1364  u07
2c4116bdfae9f6065da05f89222c2dd84cb6f9b139b99672160d49beeb6f7b35  u08
23be9d849d878a054e9bc4202b81b4b747ab2d280839e9891ac67fa6327c309a  u09
f449dfbca8a19493639771fc6b05157b81a10306f70c36d14f502d1a08b4dd0e  u10
f6148f8517e54e01b9ab84c7de1ee832dd68bb4466270fef0c3699b2724c1dcd  u11
6154fe28e1b9889143d4ed83f5794c5733e051f3bec39d751041f3cb4aa4f930  u12
7790b8958992561ebdd25a9174ab93829632edff8bba91070b2805242b2aa273  u13
a8a453f7383f0fc1877ca86c8bc6657e23e32f30d4e7fedcf0b42aa255e5521d  u14
fc5fa397c9bef01c6bc980170ebb9f9cc69e1414073dc7d10d0e5f25dd8c37c6  u15
d3146903ed866a8dfd6bc5e0e81bff4cfb726d7ce104980570f3e60060491a32  x00
4ff01423e463dd7451a483fc2488c72a6e442157de909348a3f76882461f0f7f  x01
749bee758d9d436b05d7ccab0348a8ed18b8856910a430b647fc42d95e59126c  x02
1f35d2f7420e06284a49494abd383bee884c7ff3d46777977644fb157827a168  x03
cd493b0d5af68bcebf7ee4c255b71e54592111355cf2a831d84d484265614df2  x04
0b326f7af2558a1d63fadd6e46ce376d1c0a166c52e63196beb50eca963e7b62  x05
643caf377764b353a59a7806403400a935a76a14efb25c1bf231ae1440150fa4  x06
8666a12699aab27736fdecf59859d6dba89cd2f8f4de38b9ff17fafba2927905  x07
e003a1bfeac6565719d239f0ba00dda4e874afaf51a4ac293e99fc1520fae9dd  x08
ef1191b0926f07b20dd9e544d64c0ebcdc5bbbd2dd2b29a246b4d0f4d1617517  x09
d9eee248e382d367c1ef094dffeea0fd00fbd8bb68c9203b05a182b566968b10  x10
65360295fb971b920296713893a86d2952a80dcdd32de33e8895eb5771e9cde9  x11
b9b9327ff6d28f78f1732fc102faa7844dccb3cbf955efaab3cb9b959e9c9218  x12
e43f832945db1f8ba168aa0289ffdfbf53cf85aec66647cdaf2c7d872d61a69d  x13
bcdfb885e051b5962760b564b6d4e12d881006547b38f7b63df03d82768883dd  x14
e3ce95c43b4ada66cf83ca7fbca0aca930d2a781fdbd4c69d35cf9f1fdb6a6d9  x15
```

**Si riconoscono dal banner** (la prima riga della cattura, `=== Aminds IMAGE: … ===`): `u00` dice **`r0546-bench-f`** (è F); gli altri dicono **`r0546-lot-u01`** … **`r0546-lot-u15`** e **`r0546-lot-x00`** … **`r0546-lot-x15`**. Il resto del banner è lo stesso per tutti e 32: `[layout=default kickstart=yes music=on stages=off smp=on smp-cores=on flip-core=on flip-cut=on disk=State of the Art (Spaceballs).adf]`.

Li ho costruiti io da un clone pulito del commit indicato sopra, ramo `r0546-gate3`, con tutti i controlli superati. **Sempre COPIE sulla scheda, mai gli originali.**

---

## Collegamenti e alimentazione (come l'ultima volta)

- Filo RX dell'adattatore seriale sul Pi GPIO14 (pin 8), il filo del Pico come sempre (Pico GP0 → GPIO15). **Masse comuni:** Pi pin 6, massa dell'adattatore e massa del Pico.
- **Mani a posto:** né tastiera, né mouse, né joystick durante l'avvio.
- Il Pi dal suo alimentatore; HDMI collegato come sempre, **allo stesso schermo delle sedute precedenti**, e **l'audio acceso**.

## Che cosa ferma la seduta

Fermati e dimmelo, non ripetere:

- un **errore della cattura**: cattura vuota, non si apre, il file non viene scritto;
- un **errore del kernel**: lo sha256 sulla scheda non è quello della riga anche dopo averlo ricopiato, o il banner non è quello della riga, o il kernel non parte affatto (nessuna riga).

Tutto il resto (un blocco a un certo `t`, un `FATAL`, un `WARNING`, righe strane) **si annota e basta**: la cattura lo conserva e lo leggo io.

## Che cosa è normale

Tutto come con F: `[SMP] cores 1-3 arrived 3/3 …`, `[R0546] flip core: grant ok …`, `[R0546] flip core: started (nbuf=5 cut=1 phi=-4907 m=1000)`, `[R0546] flip core: anchored period_us=…`, poi righe di stato ogni 5 secondi con il blocco ` flip: on n=5 cut=1 mode=…`. Le 32 versioni si comportano allo stesso modo finché non si bloccano: l'unica differenza che ci aspettiamo è **se** e **quando** si bloccano.

---

## Dopo ogni seduta, dimmi (con le tue parole)

1. Quali catture sono in `logs/` (i nomi `r0546_lu…` / `r0546_lx…`).
2. Per ogni avvio bloccato: **il kernel e l'ultimo `t=`**. (Se ti va: l'immagine si è congelata? la musica si è fermata nello stesso istante?)
3. Se qualcosa sulla scheda è cambiato rispetto alla seduta precedente.
4. Qualsiasi cosa strana, anche solo un dubbio. La copio parola per parola, in italiano.

**Nulla di questa prova viene giudicato durante le sedute.** Alla fine leggo le 32 catture con due programmi indipendenti e ti dico quale delle tre risposte esce (dimostrata / non dimostrata / non dice niente) e con quanta forza. La decisione resta tua.

---

## Lista da spuntare

Seduta 1 — U, prima metà

- [ ] `u00` (è F) → `r0546_lu00_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `u01` → `r0546_lu01_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `u02` → `r0546_lu02_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `u03` → `r0546_lu03_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `u04` → `r0546_lu04_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `u05` → `r0546_lu05_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `u06` → `r0546_lu06_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `u07` → `r0546_lu07_sota.log` — arrivato a 100 / bloccato a t=____

Seduta 2 — U, seconda metà

- [ ] `u08` → `r0546_lu08_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `u09` → `r0546_lu09_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `u10` → `r0546_lu10_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `u11` → `r0546_lu11_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `u12` → `r0546_lu12_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `u13` → `r0546_lu13_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `u14` → `r0546_lu14_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `u15` → `r0546_lu15_sota.log` — arrivato a 100 / bloccato a t=____

Seduta 3 — X, prima metà

- [ ] `x00` → `r0546_lx00_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `x01` → `r0546_lx01_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `x02` → `r0546_lx02_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `x03` → `r0546_lx03_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `x04` → `r0546_lx04_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `x05` → `r0546_lx05_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `x06` → `r0546_lx06_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `x07` → `r0546_lx07_sota.log` — arrivato a 100 / bloccato a t=____

Seduta 4 — X, seconda metà

- [ ] `x08` → `r0546_lx08_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `x09` → `r0546_lx09_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `x10` → `r0546_lx10_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `x11` → `r0546_lx11_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `x12` → `r0546_lx12_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `x13` → `r0546_lx13_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `x14` → `r0546_lx14_sota.log` — arrivato a 100 / bloccato a t=____
- [ ] `x15` → `r0546_lx15_sota.log` — arrivato a 100 / bloccato a t=____

**Durata:** circa 20-25 minuti per seduta da 8 avvii; 1 ora e mezza circa in tutto.

---

*Prima di questa:* **Una seduta in attesa: R0546, ultima diagnosi — sonda, calibrazione ripetuta (con le foto), D7 (la sentinella) e D6 (la pausa); circa 35 minuti.** La seconda diagnosi qui sotto è fatta (D4 in fondo, D5 bloccato a `t=75`). Il foglio è la copia di `releases/R0546_Flip_Core/docs/run_sheet_final_diag.md` del ramo `r0546-gate3` (commit `b09146f5`).

## R0546, ultima diagnosi

**Che cos'è.** È la seduta che hai scelto rispondendo **«a»**: «un'ultima seduta di diagnosi, D6 e D7, insieme alla sonda e alla ricalibrazione». Ti avevo anche detto che D7 usa il **core 3**, che secondo l'ADR-0084 (D1.1) deve restare fermo: lo usiamo **solo per questa diagnosi**, mai nel prodotto. La tua «a» copre anche questo.

Dove siamo: i kernel con il **taglio** acceso (F, D1, D2, D5) si bloccano tutti tra `t=75` e `t=80`; D3 (taglio spento) e D4 (la traccia) sono arrivati in fondo. Guardando bene ho visto che D4 cambiava **due cose insieme**: il tempo (le sue scritture rallentavano il core 0) e **la disposizione dei dati in memoria**. Quindi non sappiamo ancora se il blocco dipende dal *tempo* o dalla *memoria*. Questa seduta serve a separarle, e (se il blocco arriva) a vedere **esattamente dove** si ferma il core 0.

**La seduta è tua e solo tua** (è la prova sulla scheda vera: io non la faccio e non la simulo). **Nulla viene giudicato in questa seduta**: sono misure e controlli. Se qualcosa non va come descritto, **non ripetere: mandami la cattura** e dimmi che cosa hai visto.

| avvio | a che cosa serve |
|---|---|
| **1. La sonda** (circa 1 minuto) | Il firmware della scheda nuova (il `start4.elf` del 6 ottobre) è diverso da quello di prima. La sonda controlla che il "programmino" con cui il firmware parte e libera i core 1–3 sia ancora quello che conosciamo (la regola R-PROBE-FWREV). |
| **2. La calibrazione** (circa 5 minuti, con le foto) | La seduta (a) ripetuta, identica, sul firmware nuovo: *come* il firmware applica il cambio d'immagine e *dove* cade. Finché non la leggo, i numeri proposti dopo la seduta (a) restano sospesi. |
| **3. D7** (circa 3 minuti) | È D2 (il kernel che si blocca) con **la memoria disposta esattamente come in D2**, più un **"registratore"**: il core 0 annota in una zona di memoria a parte gli ultimi passi che fa, e il **core 3** fa da **sentinella**. Se il core 0 si ferma per mezzo secondo, il core 3 scrive sulla seriale gli ultimi 64 passi del core 0 e lo stato della memoria intorno al punto sospetto. **Se si blocca, aspetta 15 secondi prima di staccare**: è il tempo che serve al core 3 per scrivere. |
| **4. D6** (circa 3 minuti) | È D2, con **la memoria disposta esattamente come in D2**, più **solo il rallentamento di D4** (le stesse attese, nello stesso punto, senza scrivere niente). Se D6 arriva in fondo, il blocco dipende dal tempo; se si blocca, dipende dalla memoria. |

---

## 0. Preparare la scheda (com'è adesso)

Sulla partizione di avvio (FAT32), **senza cambiare niente rispetto all'ultima volta**:

1. **`start4.elf`** del 6 ottobre e il suo **`fixup4.dat`**, quelli che sono già sulla scheda (e di cui hai messo una copia in `/home/francesco/aminds-target-images/fw-2026-10-06/`). **Nessun `armstub*.bin`.**
2. **`config.txt`** copiato da `src/hal/rpi4/config.txt` del ramo `main` (`/home/francesco/projects/Aminds/src/hal/rpi4/config.txt`), senza modifiche. Se è già sulla scheda, lascialo così.
3. Il kernel, come `kernel8.img`: cambia a ogni avvio (vedi la tabella).
4. In **`/aminds/disks/`** solo una **COPIA** di `State of the Art (Spaceballs).adf` (l'originale in `~/Amiga_Floppy/` non si tocca), più la cartella **`parcheggio`** per gli altri dischetti. Per la sonda e la calibrazione il dischetto non serve, ma può restare dov'è.

**Se hai cambiato qualcosa sulla scheda** (firmware, `config.txt`) dall'ultima seduta, **dimmelo prima di cominciare.**

(Ho controllato la copia del firmware sul PC: il `start4.elf` in `fw-2026-10-06/` porta la data di costruzione 14 settembre 2026, 14:49:30, la stessa che le catture della scheda nuova stampano come `sd: fw=1789397370`.)

---

## I kernel (già pronti)

| avvio | kernel | da copiare come `kernel8.img` | byte | sha256 | cattura (in `logs/`) | quando fermarsi |
|---|---|---|---|---|---|---|
| **1** | sonda `r0534-probe` | `/home/francesco/projects/Aminds/build-r0534-probe-rpi4/kernel8.img` | 615372 | `e08a98500468d5b3ff29bbcf2bce59b610f566c4fa605508511f3dfd77f09314` | `r0546_f1_probe.log` | riga `*** R0374 PASS`, oppure 30 s di silenzio |
| **2** | calibrazione `r0546-bench-c` | `/home/francesco/projects/r0546-gate3-wt/build-r0546-restart/build-r0546-cal/kernel8.img` | 636892 | `87f1d3c43de095cb718801bbf0d32cc54969533e26c0515c6a46f49dac9bfb52` | `r0546_f2_cal.log` | dopo la riga `table end` **e** dopo tutte le foto |
| **3** | **D7** `r0546-diag-d7` | `/home/francesco/projects/r0546-gate3-wt/build-r0546-diag-d7/kernel8.img` | 933052 | `a31280f72a657453ab3fc4e699c5126b2f3d8dc7b7d44e99915fd913feb7499f` | `r0546_f3_d7_sota.log` | **`t=120`**, oppure il blocco **più 15 secondi** |
| **4** | **D6** `r0546-diag-d6` | `/home/francesco/projects/r0546-gate3-wt/build-r0546-diag-d6/kernel8.img` | 933052 | `338b792ff2b8c6b74d830af444484d0705d036b589095ae5303c959a8d60d607` | `r0546_f4_d6_sota.log` | **`t=120`**, oppure il blocco |

**Si riconoscono dal banner** (la prima riga della cattura):
- sonda: `r0534-probe [layout=default kickstart=no … substrate-probe=on …]`;
- calibrazione: `r0546-bench-c` e ` flip-cal=on`;
- D7: `r0546-diag-d7` e ` flip-cut=on flip-diag=D7`;
- D6: `r0546-diag-d6` e ` flip-cut=on flip-diag=D6`.

**Controllo dei kernel:** prima di copiarne uno, se vuoi, `sha256sum <file>` deve dare esattamente il valore della tabella. Il kernel di calibrazione è quello **ricostruito dallo stesso commit `66d4240f`** della seduta del 15 ottobre, con **lo stesso sha256** (`87f1d3c4…`): è lo stesso identico file di allora. (Quello in `build-r0546-cal/`, senza `-restart`, è un'altra costruzione: **non usarlo**.) D6 e D7 li ho costruiti io oggi da un clone pulito del commit `acc0cd23` del ramo `r0546-gate3`, con tutti i controlli superati.

**Sempre COPIE sulla scheda, mai gli originali.**

---

## Collegamenti e alimentazione (come l'ultima volta)

- Filo RX dell'adattatore seriale sul Pi GPIO14 (pin 8), il filo del Pico come sempre (Pico GP0 → GPIO15). **Masse comuni:** Pi pin 6, massa dell'adattatore e massa del Pico.
- **Mani a posto:** né tastiera, né mouse, né joystick durante gli avvii.
- Il Pi dal suo alimentatore; HDMI collegato come sempre, **allo stesso schermo delle sedute precedenti**.

## La cattura (come sempre)

Aprila **prima** di accendere, chiudila **dopo** lo spegnimento; il nome è quello della tabella (cambia a ogni avvio). Vanno bene tutti e due i modi (esempio per l'avvio 1):

```sh
picocom -b 115200 /dev/ttyUSB0 --logfile /home/francesco/projects/Aminds/logs/r0546_f1_probe.log
```

oppure

```sh
stty -F /dev/ttyUSB0 115200 raw -echo
cat /dev/ttyUSB0 | tee /home/francesco/projects/Aminds/logs/r0546_f1_probe.log
```

**L'avvio a freddo, ogni volta:** stacca l'alimentatore, **aspetta 5 secondi**, riattaccalo, con la cattura già aperta.

---

## Avvio 1: la sonda (circa 1 minuto)

1. Kernel 1 come `kernel8.img`. Cattura `r0546_f1_probe.log`. Avvio a freddo.
2. La sonda stampa una serie di righe (come il 9 ottobre), poi il "calcolatore" si riavvia come un'immagine normale e arriva alla riga **`*** R0374 PASS`**.
3. **Fermati** quando vedi `*** R0374 PASS`, **oppure** se per **30 secondi** non arriva più niente.
4. **Se la sonda si blocca** (le righe smettono di arrivare prima di `done`, o l'avvio non arriva a `R0374 PASS`): **segnalamelo e fermati qui, non andare avanti.** Il rilascio dei core potrebbe dipendere dallo stub del firmware. Mandami la cattura.

Quello che la sonda dice lo leggo io sul PC; tu non devi fare niente.

---

## Avvio 2: la calibrazione (la seduta (a) ripetuta, con le foto)

Identico all'avvio 1 di `run_sheet_a.md`. Qui il riassunto; per ogni dubbio vale il vecchio foglio.

1. Kernel 2 come `kernel8.img`. Cattura `r0546_f2_cal.log`. Avvio a freddo.
2. **Il passo 0, circa 25 secondi.** Lo schermo mostra, una dopo l'altra, **sei schermate** da 2 secondi, e poi **tutte e sei di nuovo**: strisce con un riquadro nero e una grande **A**; strisce spostate con una grande **B**; poi una grande cifra **2**, **3**, **4**, **5** (bianche su nero). **Annota che cosa mostra il passo 0: le hai viste tutte e sei (A, B, 2, 3, 4, 5)? Mancava o era sbagliata qualcuna?** Le foto del passo 0 sono facoltative (una per schermata).
3. **I passi da 1 a 20, 6 secondi ciascuno (circa 2 minuti).** Sempre le stesse strisce, il riquadro con **A** o **B**, a volte una fascia orizzontale spostata. In alto a sinistra c'è `STEP 01` … `STEP 20`; sul bordo sinistro un righello con le tacche. Dopo il passo 20 il giro ricomincia da solo.
4. **Le foto: tre per ogni passo da 1 a 20** (va bene una raffica da tre, niente video). Scatta solo dopo che il numero del passo è sullo schermo da almeno un secondo. Telefono dritto davanti allo schermo, tutta l'immagine in campo, **il numero del passo in alto a sinistra e il righello a sinistra, da cima a fondo**. Luce normale, niente flash, niente "modalità notte". I nomi dei file non contano.
5. **Le foto vanno nella cartella `/home/francesco/projects/Aminds/logs/r0546_r_foto/`** (creala tu se non c'è; la vecchia `r0546_a_foto/` non si tocca).
6. **Fermati** quando hai tutte le foto **e** la cattura contiene `[R0546 CAL] table end`:
   ```sh
   watch -n 2 "grep -a '^\[R0546 CAL\]' /home/francesco/projects/Aminds/logs/r0546_f2_cal.log | tail -2"
   ```
   Se ti sei perso un passo, aspetta il giro dopo.

---

## Avvio 3: D7, la sentinella (fino a `t=120` o al blocco)

1. Kernel 3 (D7) come `kernel8.img`; in `/aminds/disks/` solo la copia di `State of the Art (Spaceballs).adf`. Cattura `r0546_f3_d7_sota.log`. Avvio a freddo. **Non toccare niente.**
2. Per seguire il tempo in un secondo terminale:
   ```sh
   watch -n 5 "grep -a '^\[R0449 KS\] t=' /home/francesco/projects/Aminds/logs/r0546_f3_d7_sota.log | tail -1 | grep -aoE '^\[R0449 KS\] t=[0-9]+s|ratio=[0-9]+|flip: [a-z]+'"
   ```
3. **Se arriva a `t=120`:** stacca l'alimentatore e chiudi la cattura. Passa all'avvio 4.
4. **Se si blocca** (le righe `t=` non arrivano più per più di 15 secondi; di solito l'immagine si congela e la musica si ferma): **annota l'ultimo `t=`**, poi **aspetta ancora 15 secondi senza staccare niente**. In quei secondi il core 3 scrive sulla seriale un blocco di righe che cominciano con **`[R0546 WD]`** (sono circa duecento righe, arrivano in circa un secondo, e il core 3 le riscrive ogni 10 secondi). **Non devi leggerle: le leggo io.** Poi stacca l'alimentatore, chiudi la cattura e passa all'avvio 4.
   - Se dopo il blocco **non** arriva nessuna riga `[R0546 WD]`, va bene lo stesso: annotalo e basta. Anche questo mi dice qualcosa.
5. **Il blocco non è un errore della seduta: è proprio il risultato che cerchiamo.** Non è un motivo per fermarsi.

**Che cosa è normale con D7:** tutto come con D2. Il registratore e la sentinella **non scrivono niente** finché il core 0 lavora: niente righe in più, niente scatti in più. Le righe `[R0546 WD]` compaiono **solo** se il core 0 si ferma.

---

## Avvio 4: D6, solo il rallentamento (fino a `t=120` o al blocco)

1. Kernel 4 (D6) come `kernel8.img`; stesso dischetto. Cattura `r0546_f4_d6_sota.log`. Avvio a freddo. **Non toccare niente.**
2. Per seguire il tempo: lo stesso comando dell'avvio 3, con il nome `r0546_f4_d6_sota.log`.
3. **Se arriva a `t=120`:** stacca l'alimentatore e chiudi la cattura. **La seduta è finita.**
4. **Se si blocca:** annota l'ultimo `t=`, aspetta circa 15 secondi, stacca l'alimentatore, chiudi la cattura. **La seduta è finita.** (D6 non ha la sentinella: dopo il blocco non arriva niente, ed è giusto così.)

**Che cosa è normale con D6:** da circa `t=74` in poi D6 rallenta il core 0 **come faceva D4**, ma senza scrivere niente. Quindi **un piccolo scatto della musica o dell'immagine circa ogni 5 secondi, subito dopo ogni riga di stato, è atteso** (come con D4), e non è un blocco. Nessuna riga `[R0546 TR]` né `[R0546 WD]`: è giusto così.

---

## Che cosa ferma la seduta

Fermati e dimmelo, non ripetere:

- un **errore della cattura**: cattura vuota, non si apre, il file non viene scritto;
- un **errore del kernel**: il banner non è quello del kernel che hai copiato, o il kernel non parte affatto;
- **nell'avvio 1: la sonda che si blocca** (non andare avanti, mandami la cattura).

Tutto il resto (un blocco a un certo `t`, un `FATAL`, un `WARNING`, righe strane) **si annota e basta**: la cattura lo conserva e lo leggo io. Un blocco negli avvii 3 e 4 è il risultato.

## Che cosa è normale

- Avvio 1: il banner della sonda, righe `probe …` e `dig …`, `done`, poi il banner di un'immagine normale, `[BOOT] 1-2 … 8` e `*** R0374 PASS`.
- Avvio 2: `[R0546 CAL] grant …`, `started`, `anchored period_us=…` (circa 20000), le due righe del passo 0, una riga ogni 6 secondi, `table end`. Nessuna riga `[R0449 KS]`.
- Avvii 3 e 4: una riga `[SMP] cores 1-3 arrived 3/3 …`, `[R0546] flip core: grant ok …`, `[R0546] flip core: started (nbuf=5 cut=1 phi=0 m=1000)`, `anchored period_us=…`, poi righe di stato ogni 5 secondi con il blocco ` flip: on n=5 cut=1 …`.

---

## Dopo la seduta, dimmi (con le tue parole)

1. **Quali avvii hai fatto** (1, 2, 3, 4) e che le catture sono in `logs/` con i nomi della tabella (`r0546_f1_probe.log`, `r0546_f2_cal.log`, `r0546_f3_d7_sota.log`, `r0546_f4_d6_sota.log`) e le foto in `logs/r0546_r_foto/`.
2. **D7: è arrivato a `t=120` o si è bloccato? Se si è bloccato, a quale `t`?** E dopo il blocco: **sono arrivate le righe `[R0546 WD]`?** Hai aspettato i 15 secondi?
3. **D6: è arrivato a `t=120` o si è bloccato? Se si è bloccato, a quale `t`?**
4. **Per ogni kernel che si è bloccato: l'immagine si è congelata? La musica si è fermata?** Se ricordi l'ordine: insieme, o una prima dell'altra?
5. **Per ogni kernel, anche se non si è bloccato: com'erano l'immagine e la musica?** (Normali, a scatti, altro; una frase. Il tearing non si giudica.)
6. **Il passo 0** della calibrazione: quali schermate hai visto (A, B, 2, 3, 4, 5)? Mancava o era sbagliata qualcuna?
7. **Il firmware:** la scheda aveva ancora il `start4.elf` del 6 ottobre (e il suo `fixup4.dat`), nessun `armstub*.bin`, `config.txt` di `main` senza modifiche? I file in `/home/francesco/aminds-target-images/fw-2026-10-06/` sono gli stessi della scheda?
8. Qualsiasi cosa strana che hai notato, anche solo un dubbio. La copio parola per parola, in italiano.

**Nulla di questa seduta viene giudicato.** Dopo, leggo la sonda e la confronto con quella del 9 ottobre, leggo le foto contro il righello (con la stessa regola della seduta (a)), leggo le righe `[R0546 WD]` di D7 se ci sono, e ti riferisco. La decisione su che cosa fare dopo resta tua.

**Durata:** circa 45 minuti in tutto (sonda 1 minuto, calibrazione 5 più le foto, D7 e D6 circa 3 minuti ciascuno, più i cambi di kernel).

---

*Prima di questa (2026-10-17, pomeriggio), fatta:* **Una seduta in attesa: R0546, seconda diagnosi — D4 (traccia) e D5 (chiamata diretta), circa 10 minuti.** La seduta di ripartenza qui sotto è stata fatta in parte: D1 e D2 si bloccano a `t=75`, D3 (taglio spento) arriva in fondo; la sonda e la calibrazione restano da fare più avanti. Il foglio è la copia di `releases/R0546_Flip_Core/docs/run_sheet_diag2.md` del ramo `r0546-gate3` (commit `489ddc05`).

## R0546, seconda diagnosi

**Che cos'è.** Con i kernel di diagnosi D1, D2 e D3 abbiamo stretto il campo: D1 e D2 si bloccano tra `t=75` e `t=80` come il kernel F, mentre D3 (che è D2 con **il taglio spento**) è arrivato in fondo (le tue parole: «il test D3 è arrivato sino in fondo»). Quindi il blocco viene dal **taglio**, cioè dal momento in cui, alla fine di ogni quadro, il core 0 chiude il buffer finito e ne prende uno nuovo. Ma guardando il codice non ho trovato il punto esatto (l'indagine è in `releases/R0546_Flip_Core/docs/gate4_finding_b1_hang.md`, Addendum 1). Questa seduta serve a trovarlo, continuando la tua scelta «1» (l'opzione A: un passo alla volta).

**Nessun giudizio.** Non si guarda il tearing, non si fanno foto. Serve solo sapere **se e quando** ogni kernel si blocca, e che cosa fanno immagine e musica.

**Questi due kernel sono di diagnosi, non sono il prodotto.** Tutti e due sono il kernel D2 (quello che si è bloccato) con una sola aggiunta:

| kernel | che cosa aggiunge a D2 |
|---|---|
| **D4** | **una traccia**: dal quadro 3.700 (circa `t=74`) in poi, a ogni quadro, il core 0 scrive sulla seriale delle righe brevi che cominciano con `[R0546 TR]` e dicono in che punto del taglio si trova. Le ultime righe prima del blocco diranno **dove** si è fermato. |
| **D5** | **nessuna traccia**: il taglio viene chiamato **direttamente**, invece che attraverso un "indirizzo" salvato in memoria. Se D5 non si blocca e D2 sì, il colpevole è quell'indirizzo (o la memoria intorno). |

**La seduta è tua e solo tua** (è la prova sulla scheda vera: io non la faccio e non la simulo).

---

## La scheda SD: com'è adesso, senza cambiare niente

- La **scheda nuova**, con il **`start4.elf` del 6 ottobre** e il suo `fixup4.dat`, come ci sono adesso. **Nessun `armstub*.bin`.**
- **`config.txt`** quello copiato da `src/hal/rpi4/config.txt` del ramo `main` (`/home/francesco/projects/Aminds/src/hal/rpi4/config.txt`), senza modifiche. Se è già sulla scheda, lascialo così.
- In **`/aminds/disks/`** solo una **COPIA** di `State of the Art (Spaceballs).adf` (l'originale in `~/Amiga_Floppy/` non si tocca); gli altri dischetti nella cartella `parcheggio`.
- Cambia solo il `kernel8.img`, a ogni avvio.

**Se hai cambiato qualcosa sulla scheda** (firmware, `config.txt`) dall'ultima seduta, **dimmelo prima di cominciare.**

---

## I due kernel (già pronti)

Li ho costruiti io il 2026-10-17 con lo script `releases/R0546_Flip_Core/tests/target/build_diag_images.sh`, da un clone pulito del commit `ff610562…` del ramo `r0546-gate3`. Lo script ha superato tutti i suoi controlli (e ha ricostruito anche D1, D2 e D3: sono identici, byte per byte, a quelli che hai già usato).

| ordine | kernel | da copiare come `kernel8.img` | byte | sha256 (inizio) | disco in `/aminds/disks/` | cattura (in `logs/`) | fermati a |
|---|---|---|---|---|---|---|---|
| **1** | **D4** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-diag-d4/kernel8.img` | 933180 | `2313d574a5da069c…` | copia di `State of the Art (Spaceballs).adf` | `r0546_d4_sota.log` | **`t=100`** (o il blocco) |
| **2** | **D5** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-diag-d5/kernel8.img` | 933052 | `8bc44b9c66ed7837…` | idem | `r0546_d5_sota.log` | **`t=260`** (o il blocco) |

**Gli sha256 completi** (prima di copiare un kernel, se vuoi, controllalo con `sha256sum <file>`; sono anche in `releases/R0546_Flip_Core/tests/target/diag_images_r0546.txt`):

- `build-r0546-diag-d4`: 933180 byte, `2313d574a5da069cfba5d2620a4ef41f45a9a6e165f0ca2f0e825412c9149a0b`
- `build-r0546-diag-d5`: 933052 byte, `8bc44b9c66ed78374fac44c7762e508de7b16ff78a7eeaf9b83f4bb869e5faa1`

**Si riconoscono dal banner** (la prima riga della cattura):
- D4 ha `r0546-diag-d4` e ` flip-cut=on flip-diag=D4`;
- D5 ha `r0546-diag-d5` e ` flip-cut=on flip-diag=D5`.

**Sempre COPIE sulla scheda, mai gli originali.**

---

## L'ordine: tutti e due gli avvii, sempre

1. **Prima D4**, fino a `t=100` **oppure** fino al blocco.
2. **Poi D5**, fino a `t=260` **oppure** fino al blocco. **D5 si fa in ogni caso**, qualunque cosa abbia fatto D4.

**Un blocco non è un motivo per fermare la seduta: è proprio quello che stiamo cercando.** Quando un kernel si blocca, annota il `t` dell'ultima riga di stato arrivata, **aspetta circa 30 secondi** (con D4 è importante: le ultime righe della traccia devono avere il tempo di arrivare), stacca l'alimentatore, chiudi la cattura e passa al kernel successivo.

**Che cosa vuol dire "si blocca":** le righe di stato `[R0449 KS] t=…` smettono di arrivare (ne arriva una ogni 5 secondi). Con D4, in più, smettono di arrivare anche le righe `[R0546 TR]`.

**Che cosa ferma davvero la seduta** (fermati e dimmelo, non ripetere):
- un **errore della cattura**: la cattura è vuota, o non si apre, o il file non viene scritto;
- un **errore del kernel**: il banner non è quello del kernel che hai copiato, oppure il kernel non parte affatto.

Tutto il resto (un `FATAL`, un `WARNING`, un blocco a qualsiasi `t`) **si annota e basta**: la cattura lo conserva, e io lo leggo dopo.

---

## Collegamenti e alimentazione (come l'ultima volta)

- Filo RX dell'adattatore seriale sul Pi GPIO14 (pin 8), il filo del Pico come sempre (Pico GP0 → GPIO15). **Masse comuni:** Pi pin 6, massa dell'adattatore e massa del Pico.
- **Mani a posto:** né tastiera, né mouse, né joystick durante gli avvii. **Non toccare niente.**
- Il Pi dal suo alimentatore; HDMI collegato come sempre, **allo stesso schermo delle sedute precedenti**.

## La cattura (come sempre)

Aprila **prima** di accendere, chiudila **dopo** lo spegnimento; il nome è quello della tabella. Vanno bene tutti e due i modi (esempio per D4):

```sh
picocom -b 115200 /dev/ttyUSB0 --logfile /home/francesco/projects/Aminds/logs/r0546_d4_sota.log
```

oppure

```sh
stty -F /dev/ttyUSB0 115200 raw -echo
cat /dev/ttyUSB0 | tee /home/francesco/projects/Aminds/logs/r0546_d4_sota.log
```

(Per D5 cambia il nome in `r0546_d5_sota.log`.)

Per seguire il tempo in un secondo terminale (cambia il nome del file per D5):

```sh
watch -n 5 "grep -a '^\[R0449 KS\] t=' /home/francesco/projects/Aminds/logs/r0546_d4_sota.log | tail -1 | grep -aoE '^\[R0449 KS\] t=[0-9]+s|ratio=[0-9]+|flip: [a-z]+'"
```

Se il `t=` resta fermo per più di 15 secondi, il kernel si è bloccato: annota l'ultimo `t=`.

**L'avvio a freddo, ogni volta:** stacca l'alimentatore, **aspetta 5 secondi**, riattaccalo, con la cattura già aperta. La demo parte da sola.

## Che cosa è normale

- Il banner con `r0546-diag-d4` (o `-d5`); **una** riga `[SMP] cores 1-3 arrived 3/3 …`; poi `[R0546] flip core: grant ok …`, `[R0546] flip core: started (nbuf=5 cut=1 phi=0 m=1000)` e `[R0546] flip core: anchored period_us=…` (circa 20000).
- Righe di stato ogni 5 secondi, con un blocco ` flip: on n=5 cut=1 …`.
- **Solo con D4, da circa `t=74` in poi:** tante righe brevi che cominciano con `[R0546 TR]` (due per ogni quadro, cioè circa cento al secondo, più una riga lunga ogni dieci quadri). **È normale, è la traccia.** Non devi leggerle: le leggo io.
- **Solo con D4, da circa `t=74` in poi:** la scrittura della traccia rallenta un po' il core 0. **Un piccolo scatto della musica o dell'immagine circa ogni 5 secondi, subito dopo ogni riga di stato, è atteso** e non è un blocco. Un blocco è quando tutto si ferma e le righe non arrivano più.
- Con D5 nessuna riga `[R0546 TR]`: è giusto così.

---

## Dopo la seduta, dimmi (con le tue parole)

1. Che le catture sono in `logs/` con i nomi della tabella (`r0546_d4_sota.log` e `r0546_d5_sota.log`).
2. **D4: è arrivato a `t=100`, oppure si è bloccato? Se si è bloccato, a quale `t`?**
3. **D5: è arrivato a `t=260`, oppure si è bloccato? Se si è bloccato, a quale `t`?**
4. **Per ogni kernel che si è bloccato: l'immagine si è congelata? La musica si è fermata?** E se ricordi l'ordine: si sono fermate insieme, o una prima dell'altra?
5. **Per ogni kernel, anche se non si è bloccato: com'erano l'immagine e la musica?** (Normali, a scatti, altro.)
6. La scheda è la stessa dell'ultima volta (firmware del 6 ottobre, `config.txt` di `main`, nessun `armstub*.bin`)?
7. Qualsiasi cosa strana che hai notato (anche solo un dubbio). La copio parola per parola, in italiano.

**Poi io leggo le catture sul PC** (non serve che tu faccia niente) e ti dico che cosa indicano. **Nessun avvio di questa seduta decide l'esito della release:** servono a capire la causa, e la decisione su che cosa fare dopo resta tua.

**Durata:** circa 2 minuti per D4 (fino a `t=100`) e circa 5 minuti per D5 (fino a `t=260`), più il cambio del kernel.

---

*Prima di questa (2026-10-17, mattina), fatta in parte:* **Una seduta in attesa: R0546, seduta di ripartenza (scheda SD nuova, firmware del 6 ottobre) — la sonda, la calibrazione ripetuta, il kernel F di controllo e, solo se serve, D1-D3; circa 40 minuti.** Sostituisce la seduta di diagnosi qui sotto (che non si fa più da sola: è il passo 4 di questa). Il foglio è la copia di `releases/R0546_Flip_Core/docs/run_sheet_restart.md` del ramo `r0546-gate3` (commit `49d59d44`).

## R0546, seduta di ripartenza

**Che cos'è.** Mi hai scritto: «Ok ho avuto un problema, la microsd del RPI4 si è corrotta ed ho dovuto formattarla.» e «io ho start4.elf del 6 ottobre». Tutte le sedute fin qui (compresa la seduta (a) di calibrazione, con i suoi risultati) sono state fatte con il `start4.elf` del **18 giugno 2026**, senza `armstub*.bin`. **Un `start4.elf` diverso è un firmware cambiato**, e il firmware è proprio la cosa che decide come il cambio d'immagine viene applicato e dove cade. Perciò **le misure della seduta (a) e i numeri che ne erano usciti restano sospesi** finché non rifacciamo la calibrazione sul firmware nuovo.

**La seduta è tua e solo tua** (è la prova sulla scheda vera: io non la faccio e non la simulo). **Nulla viene giudicato in questa seduta**: sono misure e controlli. Se qualcosa non va come descritto, **non ripetere: mandami la cattura** e dimmi che cosa hai visto.

Ci sono **tre avvii** (il quarto, i kernel di diagnosi, solo se serve):

| avvio | a che cosa serve |
|---|---|
| **1. La sonda** (circa 1 minuto) | Controlla che il "programmino" (lo stub) con cui il firmware nuovo parte e libera i core sia ancora quello che conosciamo. Se il firmware cambia, lo stub può cambiare, e i core 1–3 (da cui dipende il flip core) ne dipendono. È la regola che avevamo scritto per questo caso (la riga R-PROBE-FWREV). |
| **2. La calibrazione** (circa 5 minuti, con le foto) | La seduta (a) ripetuta, identica, sul firmware nuovo: *come* il firmware applica il cambio d'immagine e *dove* cade. L'ADR-0084 (D9 e D10) prevede una seduta in più per un caso come questo. |
| **3. Il controllo del kernel F** (circa 5 minuti) | Il kernel F si era bloccato a `t=75` su due titoli. Non sappiamo perché; un file del firmware rovinato sulla vecchia scheda è una delle cause possibili. Qui lo rifacciamo sulla scheda fresca per **vedere se si blocca ancora**. Non è la seduta (b) ripetuta: è un controllo. |
| **4. Solo se l'avvio 3 si blocca** | I kernel di diagnosi D1, poi D2, poi D3, come nel foglio di diagnosi. |

---

## 0. Preparare la scheda

Sulla partizione di avvio (FAT32):

1. **`start4.elf`** (il tuo file del 6 ottobre) e **`fixup4.dat`** della stessa provenienza (stesso pacchetto di firmware). **Nessun `armstub*.bin`.**
2. **`config.txt`**, copiato da `src/hal/rpi4/config.txt` del ramo `main` (`/home/francesco/projects/Aminds/src/hal/rpi4/config.txt`). Non modificarlo.
3. Il kernel, come `kernel8.img` (cambia a ogni avvio, vedi la tabella).
4. **`/aminds/disks/`** deve contenere **solo** una **COPIA** di `State of the Art (Spaceballs).adf` (l'originale in `~/Amiga_Floppy/` non si tocca), più una cartella **`parcheggio`** (dove mettere gli altri dischetti, se ne hai).

**Prima di ogni altra cosa**, per favore: **copia il `start4.elf` e il `fixup4.dat` che metti sulla scheda in**

`/home/francesco/aminds-target-images/fw-2026-10-06/`

su questo PC (la cartella la crei tu, con quei due soli file). Io ne scriverò il **sha256** e il campo di versione/identificativo di costruzione (build-id) del firmware: **solo nomi e campi, mai i byte, nei documenti**. Se non la fai, dimmelo: la seduta si può fare lo stesso, ma non potrò dire con certezza *quale* firmware era.

---

## I kernel (già pronti)

| avvio | kernel | da copiare come `kernel8.img` | byte | sha256 | disco in `/aminds/disks/` | cattura (in `logs/`) | quando fermarsi |
|---|---|---|---|---|---|---|---|
| **1** | sonda `r0534-probe` | `/home/francesco/projects/Aminds/build-r0534-probe-rpi4/kernel8.img` | 615372 | `e08a98500468d5b3ff29bbcf2bce59b610f566c4fa605508511f3dfd77f09314` | non serve (non legge dischi) | `r0546_r1_probe.log` | riga `*** R0374 PASS`, oppure 30 s di silenzio |
| **2** | calibrazione `r0546-bench-c` | `/home/francesco/projects/r0546-gate3-wt/build-r0546-restart/build-r0546-cal/kernel8.img` | 636892 | `87f1d3c43de095cb718801bbf0d32cc54969533e26c0515c6a46f49dac9bfb52` | non serve | `r0546_r2_cal.log` | dopo la riga `table end` **e** dopo tutte le foto |
| **3** | kernel F `r0546-bench-f` | `/home/francesco/projects/r0546-gate3-wt/build-r0546-f-sota/kernel8.img` | 933076 | `3ad0408d9f6ad5f8139b0d0f84bc13aa137133b14afc28904fe6c04b14b650eb` | copia di `State of the Art (Spaceballs).adf` | `r0546_r3_f_sota.log` | **`t=260`** (o il blocco) |
| **4a** (solo se il 3 si blocca) | D1 | `/home/francesco/projects/r0546-gate3-wt/build-r0546-diag-d1/kernel8.img` | 933052 | `19737315bb3a8d3668c79ccc89523f224d6873d69ce56e42f066305a5cf35e1a` | idem | `r0546_r4_d1_sota.log` | `t=260` |
| **4b** (solo se D1 si blocca) | D2 | `/home/francesco/projects/r0546-gate3-wt/build-r0546-diag-d2/kernel8.img` | 933052 | `0201d76bf15fa7881f1d8deebeccf36099b820f0fb5a3cf33ba7408670bf12ab` | idem | `r0546_r5_d2_sota.log` | `t=260` |
| **4c** (solo se D2 si blocca) | D3 | `/home/francesco/projects/r0546-gate3-wt/build-r0546-diag-d3/kernel8.img` | 933076 | `d45a7db8b81e827dcf8951cffedc6bcc7bf7a065e49b451491408e7b585dc81c` | idem | `r0546_r6_d3_sota.log` | `t=260` |

(Per il 4: i nomi delle catture seguono l'ordine D1, D2, D3: `r0546_r4_d1_sota.log`, `r0546_r5_d2_sota.log`, `r0546_r6_d3_sota.log`.)

**Si riconoscono dal banner** (la prima riga della cattura):
- sonda: `r0534-probe [layout=default kickstart=no … substrate-probe=on …]`;
- calibrazione: `r0546-bench-c` e ` flip-cal=on`;
- kernel F: `r0546-bench-f`, ` flip-core=on`, ` flip-cut=on` e ` smp-cores=on`;
- D1, D2, D3: `r0546-diag-d1`, `-d2`, `-d3` (come nel foglio di diagnosi).

**Controllo dei kernel:** prima di copiarne uno, se vuoi, `sha256sum <file>` deve dare esattamente il valore della tabella. Il kernel di calibrazione di questa seduta è stato **ricostruito da me dallo stesso commit `66d4240f`** della seduta del 15 ottobre e ha **lo stesso sha256** (`87f1d3c4…`): è lo stesso identico file di allora, non uno diverso. (Quello che trovi in `build-r0546-cal/`, senza `-restart`, è un'altra costruzione: **non usarlo**.)

**Sempre COPIE sulla scheda, mai gli originali.**

---

## Collegamenti e alimentazione (come l'ultima volta)

- Filo RX dell'adattatore seriale sul Pi GPIO14 (pin 8), il filo del Pico come sempre (Pico GP0 → GPIO15). **Masse comuni:** Pi pin 6, massa dell'adattatore e massa del Pico.
- **Mani a posto:** né tastiera, né mouse, né joystick durante gli avvii.
- Il Pi dal suo alimentatore; HDMI collegato come sempre, **allo stesso schermo delle sedute precedenti**.
- La scheda SD è la stessa per tutti gli avvii; cambia solo il `kernel8.img` (e, dall'avvio 3, il dischetto: la copia di *State of the Art* in `/aminds/disks/`).

## La cattura (come sempre)

Aprila **prima** di accendere, chiudila **dopo** lo spegnimento; il nome è quello della tabella (cambia a ogni avvio). Vanno bene tutti e due i modi (esempio per l'avvio 1):

```sh
picocom -b 115200 /dev/ttyUSB0 --logfile /home/francesco/projects/Aminds/logs/r0546_r1_probe.log
```

oppure

```sh
stty -F /dev/ttyUSB0 115200 raw -echo
cat /dev/ttyUSB0 | tee /home/francesco/projects/Aminds/logs/r0546_r1_probe.log
```

**L'avvio a freddo, ogni volta:** stacca l'alimentatore, **aspetta 5 secondi**, riattaccalo, con la cattura già aperta. Il **primissimo avvio** con un firmware nuovo può essere un po' più lento: aspetta.

---

## Avvio 1: la sonda (circa 1 minuto)

1. Kernel 1 come `kernel8.img`. Cattura `r0546_r1_probe.log`. Avvio a freddo.
2. La sonda stampa una serie di righe (come il 9 ottobre), poi il "calcolatore" si riavvia come un'immagine normale e arriva alla riga **`*** R0374 PASS`**.
3. **Fermati** quando vedi `*** R0374 PASS`, **oppure** se per **30 secondi** non arriva più niente.
4. **Se la sonda si blocca** (le righe smettono di arrivare prima di `done`, o l'avvio non arriva a `R0374 PASS`): **segnalamelo e fermati qui, non andare avanti.** Il rilascio dei core potrebbe dipendere dallo stub del firmware, e con un firmware che non conosciamo non ha senso continuare a misurare. Mandami la cattura.

Quello che la sonda dice lo leggo io sul PC (confronto con lo stub pubblicato, con lo strumento della R0534); tu non devi fare niente.

---

## Avvio 2: la calibrazione (la seduta (a) ripetuta, con le foto)

Identico a `run_sheet_a.md`, avvio 1 (calibrazione). Qui il riassunto; per ogni dubbio vale il vecchio foglio.

1. Kernel 2 come `kernel8.img`. Cattura `r0546_r2_cal.log`. Avvio a freddo.
2. **Il passo 0, circa 25 secondi.** Lo schermo mostra, una dopo l'altra, **sei schermate** da 2 secondi, e poi **tutte e sei di nuovo**: strisce con un riquadro nero e una grande **A**; strisce spostate con una grande **B**; poi una grande cifra **2**, **3**, **4**, **5** (bianche su nero). **Dimmi che cosa mostra il passo 0: le hai viste tutte e sei (A, B, 2, 3, 4, 5)? Mancava o era sbagliata qualcuna?** Le foto del passo 0 sono facoltative (una per schermata).
3. **I passi da 1 a 20, 6 secondi ciascuno (circa 2 minuti).** Sempre le stesse strisce, il riquadro con **A** o **B**, a volte una fascia orizzontale spostata. In alto a sinistra c'è `STEP 01` … `STEP 20`; sul bordo sinistro un righello con le tacche. Dopo il passo 20 il giro ricomincia da solo.
4. **Le foto: tre per ogni passo da 1 a 20** (va bene una raffica da tre, niente video). Scatta solo dopo che il numero del passo è sullo schermo da almeno un secondo. Telefono dritto davanti allo schermo, tutta l'immagine in campo, **il numero del passo in alto a sinistra e il righello a sinistra, da cima a fondo**. Luce normale, niente flash, niente "modalità notte". I nomi dei file non contano.
5. **Le foto vanno in una cartella NUOVA: `/home/francesco/projects/Aminds/logs/r0546_r_foto/`** (non nella vecchia `r0546_a_foto/`, che non si tocca).
6. **Fermati** quando hai tutte le foto **e** la cattura contiene `[R0546 CAL] table end`:
   ```sh
   watch -n 2 "grep -a '^\[R0546 CAL\]' /home/francesco/projects/Aminds/logs/r0546_r2_cal.log | tail -2"
   ```
   Se ti sei perso un passo, aspetta il giro dopo.

---

## Avvio 3: il controllo del kernel F (circa 5 minuti, nessuna foto)

1. Kernel 3 come `kernel8.img`; in `/aminds/disks/` solo la copia di `State of the Art (Spaceballs).adf`. Cattura `r0546_r3_f_sota.log`. Avvio a freddo. **Non toccare niente.**
2. Per seguire il tempo in un secondo terminale:
   ```sh
   watch -n 5 "grep -a '^\[R0449 KS\] t=' /home/francesco/projects/Aminds/logs/r0546_r3_f_sota.log | tail -1 | grep -aoE '^\[R0449 KS\] t=[0-9]+s|ratio=[0-9]+|flip: [a-z]+'"
   ```
3. **Fermati a `t=260`** (stacca l'alimentatore, chiudi la cattura).
4. **Se si blocca** (le righe `t=` non arrivano più per più di 15 secondi, di solito l'immagine si congela e la musica si ferma): **annota l'ultimo `t=`**, aspetta circa 30 secondi, stacca l'alimentatore, chiudi la cattura. **Il blocco non è un errore della seduta: è proprio il risultato che cerchiamo, non è un motivo per fermarsi.** Passa poi all'avvio 4.
5. **Se arriva a `t=260`: la seduta finisce qui.** (Non servono i kernel di diagnosi.)

---

## Avvio 4: i kernel di diagnosi (solo se l'avvio 3 si è bloccato)

Come in `run_sheet_diag.md`, nello stesso ordine e con la stessa regola:

1. **D1** fino a `t=260`. Se arriva a `t=260`: **fermati, la seduta è finita.**
2. **Solo se D1 si blocca** (annota il `t`): **D2** fino a `t=260`. Se arriva: **fermati.**
3. **Solo se D2 si blocca** (annota il `t`): **D3** fino a `t=260`. Dopo D3 la seduta è finita in ogni caso.

Nessun giudizio sul tearing. Per ogni kernel: stesso modo di catturare, stesso modo di staccare, annota se l'immagine si è congelata e se la musica si è fermata.

---

## Che cosa ferma la seduta

Fermati e dimmelo, non ripetere:

- un **errore della cattura**: cattura vuota, non si apre, il file non viene scritto;
- un **errore del kernel**: il banner non è quello del kernel che hai copiato, o il kernel non parte affatto;
- **nell'avvio 1: la sonda che si blocca** (vedi sopra: non andare avanti, mandami la cattura).

Tutto il resto (un blocco a un certo `t`, un `FATAL`, un `WARNING`) **si annota e basta**: la cattura lo conserva e lo leggo io. Un blocco nell'avvio 3 o 4 è il risultato.

## Che cosa è normale

- Avvio 1: il banner della sonda, righe `probe …` e `dig …`, `done`, poi il banner di un'immagine normale e `[BOOT] 1-2 … 8` e `*** R0374 PASS`.
- Avvio 2: come nel vecchio foglio: `[R0546 CAL] grant …`, `started`, `anchored period_us=…` (circa 20000), le due righe del passo 0, una riga ogni 6 secondi, `table end`. Nessuna riga `[R0449 KS]`.
- Avvio 3 e 4: una riga `[SMP] cores 1-3 arrived 3/3 …`, `[R0546] flip core: grant ok`, `started`, `anchored period_us=…`, poi righe di stato ogni 5 secondi con il blocco ` flip: on n=5 …`.

---

## Dopo la seduta, dimmi (con le tue parole)

1. **Quali avvii hai fatto** (1, 2, 3, e 4a/4b/4c se servivano) e che le catture sono in `logs/` con i nomi della tabella e le foto in `logs/r0546_r_foto/`.
2. **Per ogni avvio con una demo (3 e 4): è arrivato a `t=260` o si è bloccato? Se si è bloccato, a quale `t`?** E quando si è bloccato: **l'immagine si è congelata? La musica si è fermata?**
3. **Quando arriva a `t=260`: l'immagine e la musica erano normali?** (solo una frase; non si giudica il tearing.)
4. **Il passo 0** della calibrazione: quali schermate hai visto (A, B, 2, 3, 4, 5)? Mancava o era sbagliata qualcuna?
5. **Conferma di quale firmware hai usato**: `start4.elf` del 6 ottobre 2026 (e `fixup4.dat` dello stesso pacchetto), nessun `armstub*.bin`, `config.txt` di `main` senza modifiche? E: hai copiato i due file in `/home/francesco/aminds-target-images/fw-2026-10-06/`?
6. Qualsiasi cosa strana che hai notato, anche solo un dubbio.

**Nulla di questa seduta viene giudicato.** Dopo, leggo la sonda e confronto con quella del 9 ottobre, leggo le foto contro il righello (con la stessa regola di lettura della seduta (a)), e ti riferisco. Finché la nuova calibrazione non è letta, **i numeri proposti dopo la seduta (a) restano sospesi**.

**Durata:** circa 40 minuti in tutto (sonda 1 minuto, calibrazione 5 più le foto, controllo F 5; più i kernel di diagnosi se servono, e i cambi di scheda).

---

*Prima di questa (2026-10-16, notte), sostituita:* **Una seduta in attesa: R0546, seduta di diagnosi — perché il kernel F si blocca a `t=75`, da 1 a 3 avvii di *State of the Art*, da 5 a 15 minuti.** Nessun giudizio, nessuna foto. Il foglio qui sotto è la copia di `releases/R0546_Flip_Core/docs/run_sheet_diag.md` del ramo `r0546-gate3` (commit `0bfbccc2`).

## R0546, seduta di diagnosi

**Che cos'è.** Nella seduta (b) il kernel F si è bloccato a `t=75`, sia su *State of the Art* sia su *Capricorn One* (le tue parole: «l'immagine si è congelata, la musica si è fermata»). Il codice del core 0 non ha nessun punto in cui possa fermarsi così (l'indagine è in `releases/R0546_Flip_Core/docs/gate4_finding_b1_hang.md`). Il kernel F differisce dal kernel di misura M (che è arrivato a `t=260` senza problemi) per alcuni numeri. Hai scelto di **dividerli uno alla volta** (la tua risposta «1», cioè l'opzione A, la prima della lista). Questa seduta fa proprio questo.

**Nessun giudizio.** Non si guarda il tearing, non si fanno foto. Serve solo sapere **se e quando** ogni kernel si blocca.

**Questi tre kernel sono di diagnosi, non sono il prodotto.** Ognuno cambia un numero del kernel F, fuori dai numeri fissati per il flip core, solo per capire che cosa causa il blocco.

**La seduta è tua e solo tua** (è la prova sulla scheda vera: io non la faccio e non la simulo).

---

## I tre kernel (già pronti)

Li ho costruiti io il 2026-10-16 con lo script `releases/R0546_Flip_Core/tests/target/build_diag_images.sh`, da un clone pulito del commit `eb88800e…` del ramo `r0546-gate3`. Lo script ha superato tutti i suoi controlli. Ognuno è il kernel F con **una cosa in più cambiata** rispetto al precedente:

| kernel | che cosa cambia rispetto al kernel F |
|---|---|
| **D1** | la zona di rispetto per la lettura di temperatura (H_guard) torna a **12 ms**, il valore del kernel M (nel kernel F era 1 ms). Tutto il resto come F. |
| **D2** | come D1, e in più il momento del cambio (phi) torna a **0**, il valore del kernel M (nel kernel F era 4.907 µs prima). |
| **D3** | come D2, e in più **il taglio è spento**. |

**Si riconoscono dal banner** (la prima riga della cattura):
- D1 ha `r0546-diag-d1` e ` flip-cut=on flip-diag=D1`;
- D2 ha `r0546-diag-d2` e ` flip-cut=on flip-diag=D2`;
- D3 ha `r0546-diag-d3` e ` flip-diag=D2` senza `flip-cut` (D3 è D2 con il taglio spento: per questo dice `D2`).

| ordine | kernel | da copiare come `kernel8.img` | byte | sha256 (inizio) | disco in `/aminds/disks/` | cattura (in `logs/`) | fermati a |
|---|---|---|---|---|---|---|---|
| **1** | **D1** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-diag-d1/kernel8.img` | 933052 | `19737315bb3a8d36…` | `State of the Art (Spaceballs).adf` | `r0546_d1_sota.log` | **`t=260`** |
| **2** (solo se D1 si blocca) | **D2** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-diag-d2/kernel8.img` | 933052 | `0201d76bf15fa788…` | `State of the Art (Spaceballs).adf` | `r0546_d2_sota.log` | **`t=260`** |
| **3** (solo se D2 si blocca) | **D3** | `/home/francesco/projects/r0546-gate3-wt/build-r0546-diag-d3/kernel8.img` | 933076 | `d45a7db8b81e827d…` | `State of the Art (Spaceballs).adf` | `r0546_d3_sota.log` | **`t=260`** |

**Gli sha256 completi** (prima di copiare un kernel, se vuoi, controllalo con `sha256sum <file>`; sono anche in `releases/R0546_Flip_Core/tests/target/diag_images_r0546.txt`):

- `build-r0546-diag-d1`: 933052 byte, `19737315bb3a8d3668c79ccc89523f224d6873d69ce56e42f066305a5cf35e1a`
- `build-r0546-diag-d2`: 933052 byte, `0201d76bf15fa7881f1d8deebeccf36099b820f0fb5a3cf33ba7408670bf12ab`
- `build-r0546-diag-d3`: 933076 byte, `d45a7db8b81e827dcf8951cffedc6bcc7bf7a065e49b451491408e7b585dc81c`

**`config.txt` resta com'è** (nessuna modifica).

**Sempre una COPIA del dischetto sulla scheda, mai l'originale.** Il dischetto è una copia di `~/Amiga_Floppy/State of the Art (Spaceballs).adf`; l'originale non si tocca. In `/aminds/disks/` deve esserci **solo** quello, con il nome esatto; gli altri restano nella cartella `parcheggio`.

---

## L'ordine: quando fermarsi e quando andare avanti

1. **Comincia con D1**, fino a `t=260`.
2. **Se D1 arriva a `t=260`: fermati lì. La seduta è finita** (non servono D2 e D3).
3. **Solo se D1 si blocca**, scrivi a che `t` si è bloccato e passa a **D2**, fino a `t=260`.
4. **Se D2 arriva a `t=260`: fermati lì. La seduta è finita.**
5. **Solo se anche D2 si blocca**, scrivi a che `t` e passa a **D3**, fino a `t=260`. Dopo D3 la seduta è finita, in ogni caso.

**Un blocco non è un motivo per fermare la seduta: è proprio quello che stiamo cercando.** Quando un kernel si blocca, annota il `t` dell'ultima riga arrivata, aspetta circa 30 secondi per essere sicuro che non arrivi più niente, stacca l'alimentatore, chiudi la cattura e passa al kernel successivo.

**Che cosa vuol dire "si blocca":** le righe di stato smettono di arrivare (una ogni 5 secondi), e di solito l'immagine si congela e la musica si ferma, come nella seduta (b).

**Che cosa ferma davvero la seduta** (fermati e dimmelo, non ripetere):
- un **errore della cattura**: la cattura è vuota, o non si apre, o il file non viene scritto;
- un **errore del kernel**: il banner non è quello del kernel che hai copiato, oppure il kernel non parte affatto (nessuna riga dopo `[BOOT] 3`).

Tutto il resto (un `FATAL`, un `WARNING`, un blocco a qualsiasi `t`) **si annota e basta**: la cattura lo conserva, e io lo leggo dopo.

---

## Collegamenti e alimentazione (come l'ultima volta)

- Filo RX dell'adattatore seriale sul Pi GPIO14 (pin 8), il filo del Pico come sempre (Pico GP0 → GPIO15). **Masse comuni:** Pi pin 6, massa dell'adattatore e massa del Pico.
- **Mani a posto:** né tastiera, né mouse, né joystick durante gli avvii. **Non toccare niente.**
- Il Pi dal suo alimentatore; HDMI collegato come sempre, **allo stesso schermo delle sedute precedenti**.
- La scheda SD è la stessa per tutti gli avvii; cambia solo il `kernel8.img`. Il dischetto è sempre la copia di *State of the Art*.
- **Il firmware** dovrebbe essere quello di sempre (`start4.elf` del 18/06/2026, nessun `armstub*.bin`). **Se l'hai aggiornato, dimmelo prima di cominciare.** Alla fine ti chiederò di confermarlo.

## La cattura (come sempre)

Aprila **prima** di accendere, chiudila **dopo** lo spegnimento; il nome è quello della tabella (cambia a ogni avvio). Vanno bene tutti e due i modi:

```sh
picocom -b 115200 /dev/ttyUSB0 --logfile /home/francesco/projects/Aminds/logs/r0546_d1_sota.log
```

oppure

```sh
stty -F /dev/ttyUSB0 115200 raw -echo
cat /dev/ttyUSB0 | tee /home/francesco/projects/Aminds/logs/r0546_d1_sota.log
```

(Per D2 e D3 cambia il nome in `r0546_d2_sota.log` e `r0546_d3_sota.log`. Le righe di picocom stesso, all'inizio e alla fine, le tolgono gli strumenti. L'ultima riga tagliata dallo spegnimento non è un danno.)

Per seguire l'avvio in un secondo terminale (cambia il nome del file a ogni avvio):

```sh
watch -n 5 "grep -a '^\[R0449 KS\] t=' /home/francesco/projects/Aminds/logs/r0546_d1_sota.log | tail -1 | grep -aoE '^\[R0449 KS\] t=[0-9]+s|ratio=[0-9]+|flip: [a-z]+'"
```

Se il `t=` resta fermo per più di 15 secondi, il kernel si è bloccato: annota l'ultimo `t=`.

**L'avvio a freddo, ogni volta:** stacca l'alimentatore, **aspetta 5 secondi**, riattaccalo, con la cattura già aperta. La demo parte da sola.

## Che cosa è normale

- Il banner con `r0546-diag-d1` (o `-d2`, `-d3`) e ` smp-cores=on flip-core=on`; **una** riga `[SMP] cores 1-3 arrived 3/3 …`; poi tre righe `[R0546] flip core: grant ok (virt_h=2560)`, `[R0546] flip core: started (nbuf=5 cut=… phi=… m=1000)` e `[R0546] flip core: anchored period_us=…` (circa 20000).
- Nelle righe `[R0546] flip core: started` e nelle righe di stato: D1 dice `cut=1 … phi=-4907`; D2 dice `cut=1 … phi=0`; D3 dice `cut=0 … phi=0`.
- Righe di stato ogni 5 secondi, con un blocco ` flip: on n=5 …`.

---

## Dopo la seduta, dimmi (con le tue parole)

1. Quali kernel hai avviato, e che le catture sono in `logs/` con i nomi della tabella (`r0546_d1_sota.log`, e se servite `r0546_d2_sota.log` e `r0546_d3_sota.log`).
2. **Per ogni kernel avviato: è arrivato a `t=260`, oppure si è bloccato? Se si è bloccato, a quale `t`?**
3. **Quando si è bloccato: l'immagine si è congelata? La musica si è fermata?** (Per ogni kernel che si è bloccato.)
4. **Il firmware è lo stesso** delle ultime sedute (`start4.elf` del 18/06/2026, nessun `armstub*.bin`)?
5. Qualsiasi cosa strana che hai notato (anche solo un dubbio). La copio parola per parola, in italiano.

**Poi io leggo le catture sul PC** (non serve che tu faccia niente) e ti dico che cosa indicano. **Nessun avvio di questa seduta decide l'esito della release:** servono a capire la causa, e la decisione su che cosa fare dopo resta tua.

**Durata:** da circa 5 minuti (se D1 arriva a `t=260`) a circa 15 minuti (tutti e tre i kernel), più i cambi di scheda.

---

*Prima di questa (2026-10-16):* **Nessuna seduta in attesa (2026-10-16, sera): la seduta (b) di R0546 si è FERMATA al primo avvio** (il kernel F si blocca a `t=75`, anche su *Capricorn One*): è uno STOP con un risultato, non si ripete; aspetto la tua decisione sulla diagnosi. Il foglio qui sotto resta come storia.

*(Era)* **Una seduta in attesa: R0546, seduta (b) — il kernel finale del "flip core", quando vuoi, circa 45 minuti.** Tre avvii F (giudichi tu il tearing), tre avvii S di controllo, due avvii H (l'Oracolo sulla scheda), uno facoltativo G. È anche l'accettazione del milestone *Components on Cores*. Il foglio qui sotto è la copia di `releases/R0546_Flip_Core/docs/run_sheet_b.md` del ramo `r0546-gate3` (commit `c2c63c1e`).

## R0546, seduta (b)

**Che cos'è.** È la seconda e ultima seduta di R0546, il "flip core": il cambio d'immagine fatto dal core 2, nel momento in cui lo schermo è vuoto, e il taglio del quadro esattamente alla fine di ogni campo, per **togliere il tearing** che hai visto anche con R0543 («tearing uguale a prima, nessun peggioramento»). L'hai approvata il 2026-10-15 con le parole «R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b». **Questa volta si giudica:** decidi tu, con le tue parole, se il tearing è sparito.

**È anche l'accettazione del milestone *Components on Cores* sull'immagine finale** (la tua risposta «A4 b» di R0544): i tre avvii del kernel nuovo servono anche per la lettura della velocità, i tre avvii di controllo sono il confronto dello stesso giorno, e i due avvii "H" sono l'Oracolo sulla scheda su *Capricorn One* e *Workbench 1.3*.

**La seduta è tua e solo tua** (è la prova sulla scheda vera: io non la faccio e non la simulo). Io ho preparato i kernel, gli script che leggeranno le catture e questo foglio. **Se qualcosa si ferma come descritto sotto, non ripetere: mandami la cattura.**

---

## Prima di accendere: i numeri fissati dalla seduta (a) — puoi porre il veto

> **Valori fissati dalla seduta (a) — può porre il veto prima di accendere.**
> Li ho fissati io con le regole che hai approvato (ADR-0084 D11, la tua «Q7 a»), dalla calibrazione del 2026-10-15 (esito **O2**: il firmware applica il cambio d'immagine **all'inizio del quadro successivo**, mai a metà; nessuna condizione di arresto è scattata; il firmware, parole tue: «si non ho mai cambiato il firmware»). Sono scritti nell'ADR come "annotazione A-1" e dentro il kernel.
>
> | numero | valore | la regola, in parole semplici |
> |---|---|---|
> | **quanti quadri in memoria** (N) | **5** | il firmware ne concede 5 (il sesto, alla prova del passo 0, è stato rifiutato: hai visto la "4" due volte al posto della "5"). La regola: il numero più grande che il firmware concede e mostra davvero, fra 5 e 6. |
> | **il momento del cambio** (phi) | **4.907 µs prima** del momento di riferimento | dove la calibrazione ha visto apparire la "A" (passi 8 e 9), meno il ritardo massimo misurato della chiamata al firmware (1.907 µs). Con l'esito O2 questo numero sposta solo il ritardo dell'immagine, mai un tearing. |
> | **ogni quanto si rimette in passo con lo schermo** (n_1) | **dopo 100 quadri**, poi 400, 1.200 e ogni 1.200 | con O2 è fisso a 100; costa un quadro su 1.200 (0,08 %). |
> | **la zona di rispetto per la lettura di temperatura** (H_guard) | **1 ms** | il doppio della lettura più lunga misurata (17 µs), arrotondato al millisecondo. |
> | **quando un cambio è "in ritardo"** (L_late) | **10 ms** (mezzo quadro) | con O2 è mezzo quadro: il contatore `late` deve restare 0. |
> | **l'errore di passo** (`fanc`) | **stampato, non giudicato** | con O2 non ha soglia. |
> | **per quanto si tiene il quadro uscito dallo schermo** | **41 ms dopo la risposta del firmware** (due quadri più 1 ms) | non lo fisso io: è la regola ratificata (A-Q6 b), sicura sia che il firmware cambi al quadro dopo sia a quello dopo ancora. |
>
> **Se vuoi porre il veto su uno di questi numeri, dimmelo prima di accendere:** non si accende niente finché non me lo dici, e la release torna a te. Un numero cambiato dopo che esiste una cattura di questa seduta non è una correzione: è un risultato da riportare.

## Prima di accendere: quante volte un quadro si ripete o salta (misurato nella seduta (a))

> **Il kernel di misura del 2026-10-15** (avvio 2 della seduta (a): *State of the Art* fino a `t=260`, con il cambio al momento di riferimento non ancora calcolato e il taglio non ancora acceso) ha contato:
>
> - **su tutto l'avvio: 1.070 quadri ripetuti o saltati su 13.020, cioè l'8,22 %;**
> - **nel finale con i ballerini (da `t=220` a `t=255`): 161 su 1.753, cioè il 9,18 %.**
>
> Il modello aveva previsto, con cinque quadri, dal 13,5 al 15,1 %: la misura vera è più bassa. Nessun `FATAL`, nessun `WARNING`, `throttled` sempre 0, `ratio` 100 su tutte le 52 righe di stato.
>
> **Che cosa vuol dire.** Il computer Amiga produce un campo ogni 19,967 ms, lo schermo ne mostra uno ogni 20,000 ms: ogni tanto lo stesso quadro resta sullo schermo due volte (una "ripetizione") e poco dopo uno non viene mostrato mai (un "salto"). Sul finale, che lampeggia, una ripetizione seguita da un salto può sembrare **un lampo o uno scatto**. **Nessuna regola lo giudica** (la tua «A-Q4 b»): lo vedi tu, e se lo noti lo dici (vedi le domande alla fine). Il kernel di oggi ha numeri diversi (il momento del cambio e il taglio sono accesi), quindi le cifre di oggi possono essere un po' diverse: queste informano, non promettono.
>
> **L'avvio di misura non si ripete oggi:** è andato bene nella seduta (a).

---

## I kernel (già pronti)

Li ho costruiti io il 2026-10-15, da cloni puliti, con lo script `releases/R0546_Flip_Core/tests/target/build_flip_images.sh`, che ha superato tutti i suoi controlli:
- i kernel **F** (il flip core con il taglio) e **G** (il facoltativo, senza taglio) dal commit `14cceab06036…` del ramo `r0546-gate3`;
- i kernel **S** (il controllo: l'immagine di prima dei core, la stessa delle tue sedute di R0543) con la ricetta di R0543, dal commit `6c5b1c34…`; lo script ha anche controllato che sono identici byte per byte al commit nuovo costruito con un solo interruttore;
- i kernel **H** (l'Oracolo sulla scheda) con la ricetta di R0544, **senza modifiche**, dal commit `62c53946…`; lo script ha controllato che l'H costruito dal commit nuovo (con il flip core spento) è identico byte per byte, a parte l'identità del commit scritta dentro.

**Si riconoscono dal banner** (la prima riga della cattura): F ha `r0546-bench-f` e ` flip-core=on flip-cut=on`; S ha `r0546-bench-s` e niente `smp-cores`; H ha `r0544-bench-h` e ` board-hash=on id=62c539464045…`; G ha `r0546-bench-g` e ` flip-core=on` senza `flip-cut`.

| avvio | kernel | titolo | da copiare come `kernel8.img` | byte | sha256 (inizio) | disco in `/aminds/disks/` | cattura (in `logs/`) | fermati a |
|---|---|---|---|---|---|---|---|---|
| **1** | **F** | State of the Art | `/home/francesco/projects/r0546-gate3-wt/build-r0546-f-sota/kernel8.img` | 933076 | `3ad0408d9f6ad5f8…` | `State of the Art (Spaceballs).adf` | `r0546_b1_f_sota.log` | **`t=260`** |
| **2** | **F** | Capricorn One | `/home/francesco/projects/r0546-gate3-wt/build-r0546-f-capricorn/kernel8.img` | 933060 | `e43cebca1ab0ec56…` | `Capricorn One (Cydonia).adf` | `r0546_b2_f_capricorn.log` | **`t=205`** |
| **3** | **F** | Workbench 1.3 | `/home/francesco/projects/r0546-gate3-wt/build-r0546-f-wb13/kernel8.img` | 933028 | `1653ff1c8b8015dd…` | `Wb13_1.adf` | `r0546_b3_f_wb13.log` | **`t=200`** |
| | | **qui scrivi le tue risposte (sotto) prima di andare avanti** | | | | | | |
| **4** | **S** | State of the Art | `/home/francesco/projects/r0546-gate3-wt/build-r0546-s-sota/kernel8.img` | 913188 | `fc7da63a968b5406…` | `State of the Art (Spaceballs).adf` | `r0546_b4_s_sota.log` | **`t=180`** |
| **5** | **S** | Capricorn One | `/home/francesco/projects/r0546-gate3-wt/build-r0546-s-capricorn/kernel8.img` | 913180 | `3da90bee416a0b10…` | `Capricorn One (Cydonia).adf` | `r0546_b5_s_capricorn.log` | **`t=205`** |
| **6** | **S** | Workbench 1.3 | `/home/francesco/projects/r0546-gate3-wt/build-r0546-s-wb13/kernel8.img` | 913140 | `9d6e494e612f68c0…` | `Wb13_1.adf` | `r0546_b6_s_wb13.log` | **`t=200`** |
| **7** | **H** | Capricorn One | `/home/francesco/projects/r0546-gate3-wt/build-r0544-h-capricorn/kernel8.img` | 941928 | `77eecaf595330030…` | `Capricorn One (Cydonia).adf` | `r0546_b7_h_capricorn.log` | **3.100 righe `[BH]`** (o `t=205`) |
| **8** | **H** | Workbench 1.3 | `/home/francesco/projects/r0546-gate3-wt/build-r0544-h-wb13/kernel8.img` | 941896 | `32443646899412bd…` | `Wb13_1.adf` | `r0546_b8_h_wb13.log` | **3.100 righe `[BH]`** (o `t=205`) |
| **9** (facoltativo) | **G** | State of the Art | `/home/francesco/projects/r0546-gate3-wt/build-r0546-g-sota/kernel8.img` | 933068 | `d1ca7990e38b1864…` | `State of the Art (Spaceballs).adf` | `r0546_b9_g_sota.log` | **`t=180`** |

**Gli sha256 completi** (prima di copiare un kernel, se vuoi, controllalo con `sha256sum <file>`; sono anche in `releases/R0546_Flip_Core/tests/target/bench_images_r0546.txt`):

- `build-r0546-f-sota`: 933076 byte, `3ad0408d9f6ad5f8139b0d0f84bc13aa137133b14afc28904fe6c04b14b650eb`
- `build-r0546-f-capricorn`: 933060 byte, `e43cebca1ab0ec565f491a28ca35064d170da5bb33478991c4e0718c36a4d2c0`
- `build-r0546-f-wb13`: 933028 byte, `1653ff1c8b8015dd97b6ea4702407ff2ecb40cc0dacaf8ac504a8f2baee18dfb`
- `build-r0546-s-sota`: 913188 byte, `fc7da63a968b54069d55257d9538b97fb9edfd9646858cae1007bfddd083db6d`
- `build-r0546-s-capricorn`: 913180 byte, `3da90bee416a0b10764b0a31ccd8379de61c7d80d00cf38d5ad5c4dd5242423c`
- `build-r0546-s-wb13`: 913140 byte, `9d6e494e612f68c0f81b49dc3f9525556b36f11b23c1e0b6b5283dac95ed5e51`
- `build-r0544-h-capricorn`: 941928 byte, `77eecaf5953300301adb6d27a913729927fb876183c53a179de75525e957f08b`
- `build-r0544-h-wb13`: 941896 byte, `32443646899412bdc7749188b432dc6499e671f927a9c8854213253ca62c96f7`
- `build-r0546-g-sota` (facoltativo): 933068 byte, `d1ca7990e38b186463d046226f8b998eb6ee152f9d1b9afe66d141fa80ab182f`

**`config.txt` resta com'è** (nessuna modifica: la modalità a 50 Hz è quella di sempre).

**Sempre COPIE sulla scheda, mai gli originali.** I dischetti sono copie dei file di `~/Amiga_Floppy/`; gli originali non si toccano.

---

## Collegamenti e alimentazione (come l'ultima volta)

- Filo RX dell'adattatore seriale sul Pi GPIO14 (pin 8), il filo del Pico come sempre (Pico GP0 → GPIO15). **Masse comuni:** Pi pin 6, massa dell'adattatore e massa del Pico.
- **Mani a posto:** né tastiera, né mouse, né joystick durante gli avvii. **Non toccare niente.**
- Il Pi dal suo alimentatore; HDMI collegato come sempre, **allo stesso schermo delle sedute precedenti**.
- La scheda SD è la stessa per tutti gli avvii; cambiano il `kernel8.img` e il dischetto in `/aminds/disks/` (**solo** quello dell'avvio, con il nome esatto; gli altri nella cartella `parcheggio`).
- **Il firmware** dovrebbe essere quello di sempre (`start4.elf` del 18/06/2026, nessun `armstub*.bin`). **Se l'hai aggiornato, dimmelo prima di cominciare.** Alla fine ti chiederò di confermarlo.

## La cattura (come sempre)

Aprila **prima** di accendere, chiudila **dopo** lo spegnimento; il nome è quello della tabella. Vanno bene tutti e due i modi:

```sh
picocom -b 115200 /dev/ttyUSB0 --logfile /home/francesco/projects/Aminds/logs/r0546_b1_f_sota.log
```

oppure

```sh
stty -F /dev/ttyUSB0 115200 raw -echo
cat /dev/ttyUSB0 | tee /home/francesco/projects/Aminds/logs/r0546_b1_f_sota.log
```

(Le righe di picocom stesso, all'inizio e alla fine, le tolgono gli strumenti: la tua «D1 a». L'ultima riga tagliata dallo spegnimento non è un danno: la tua «R0542 riga tagliata: a.».)

Per seguire gli avvii F, S e G in un secondo terminale (cambia il nome del file a ogni avvio):

```sh
watch -n 5 "grep -a '^\[R0449 KS\] t=' /home/francesco/projects/Aminds/logs/r0546_b1_f_sota.log | tail -1 | grep -aoE '^\[R0449 KS\] t=[0-9]+s|ratio=[0-9]+|wk=[0-9/]+|flip: [a-z]+'"
```

Per gli avvii H (si contano le righe `[BH]`, non il `t=`):

```sh
watch -n 5 "grep -ac '^\[BH\]' /home/francesco/projects/Aminds/logs/r0546_b7_h_capricorn.log"
```

**L'avvio a freddo, ogni volta:** stacca l'alimentatore, **aspetta 5 secondi**, riattaccalo, con la cattura già aperta. La demo o il disco partono da soli.

---

## Gli avvii 1–3: il kernel nuovo (F) — qui guardi e giudichi tu

**L'ordine:** prima i tre F (l'immagine mentre l'occhio è fresco), poi le risposte, poi i tre S, poi i due H.

**Che cosa guardare** (le scene che hai indicato tu, «Q6»):

- **Avvio 1, *State of the Art*** (fino a `t=260`, circa 4 minuti e mezzo):
  - **le scritte all'inizio**;
  - **da `t=155` a `t=190`** (comincia a guardare da `t=155`);
  - **il finale con i ballerini, da circa `t=220` a `t=255`** (per questo l'avvio arriva a `t=260`).
- **Avvio 2, *Capricorn One*** (fino a `t=205`): l'immagine ferma e quando si muove.
- **Avvio 3, *Workbench 1.3*** (fino a `t=200`): la scrivania e quando qualcosa si muove sullo schermo.

**Che cosa notare:** il **tearing** (la riga orizzontale dove l'immagine sopra e quella sotto non combaciano), **lampi o scatti**, se l'immagine ti sembra **in ritardo**, e qualsiasi cosa sbagliata nell'**immagine** o nel **suono**.

**Due differenze volute, che non sono difetti:**
1. ogni quadro mostrato contiene **un campo solo** (prima, in alcuni momenti di *State of the Art*, un quadro mescolava le righe in alto di un campo con quelle del precedente);
2. l'immagine arriva **un po' più tardi** (al massimo circa un quadro, 20 ms) perché il cambio aspetta lo schermo vuoto.

**Quando fermarsi:** quando l'ultima riga di stato arriva al `t=` della tabella, stacca l'alimentatore e chiudi la cattura. Non fermarti prima (una cattura corta si ripete). L'avvio 1 è il più lungo (`t=260`): la misura della seduta (a) è arrivata a `t=260` senza danni alla seriale; se la cattura risultasse danneggiata, si ripete una volta.

## Dopo l'avvio 3: scrivi le tue risposte (prima di andare avanti)

Scrivile con le tue parole, in un messaggio o su un foglio, **prima** degli avvii S: così l'immagine è fresca. Per ogni titolo una parola sola fra quattro:

- *State of the Art*: il tearing, sulle scene indicate, è **sparito / meno / come prima / peggio**
- *Capricorn One*: il tearing è **sparito / meno / come prima / peggio**
- *Workbench 1.3*: il tearing è **sparito / meno / come prima / peggio**
- **immagine e suono, a parte il tearing, a parte "un campo per quadro" e a parte il piccolo ritardo voluti, come al solito: sì / no**
- **ho visto scatti o lampeggi, per esempio nel finale con i ballerini: sì / no**
- **ho notato che l'immagine è in ritardo: sì / no**
- **il firmware è lo stesso: sì / no**
- e qualsiasi altra cosa vuoi dire (la copio parola per parola, in italiano).

Se una tua risposta non sta in una di queste parole (per esempio «non come al solito» per un lampo soltanto), **ti chiederò quale intendi**: non la interpreto io.

---

## Gli avvii 4–6: il controllo (S) — nessun giudizio

Sono gli stessi kernel di prima dei core che hai già usato con R0543 (ricostruiti oggi con il nome `r0546-bench-s`). Servono a confrontare, lo stesso giorno, la velocità e lo stato della macchina. **Non serve guardare niente.** *State of the Art* si ferma a `t=180`, *Capricorn One* a `t=205`, *Workbench 1.3* a `t=200`.

## Gli avvii 7–8: l'Oracolo sulla scheda (H) — nessun giudizio

L'immagine "hash" calcola sulla scheda, quadro per quadro, la stessa impronta che calcola il PC: io poi le confronto. Prima *Capricorn One*, poi *Workbench 1.3* (l'ordine conta). **Quando fermarsi:** quando la cattura ha **almeno 3.100 righe `[BH]`** (il `watch` sopra) **oppure** la riga di stato arriva a `t=205`; poi stacca e chiudi la cattura.

## L'avvio 9 (facoltativo): G, senza il taglio

**Solo se**, per *State of the Art*, la tua risposta è stata **«meno»** o **«come prima»**. È lo stesso kernel nuovo con il taglio spento, *State of the Art* fino a `t=180`: serve a capire quale dei due tipi di tearing resta. Guarda le stesse scene (le scritte, `t=155`–`t=180`) e dimmi: il tearing è **sparito / meno / come prima / peggio** rispetto a prima di R0546. **Non cambia l'esito della seduta.**

---

## Che cosa è normale

- **F:** il banner con `r0546-bench-f … smp-cores=on flip-core=on flip-cut=on`; **una** riga `[SMP] cores 1-3 arrived 3/3 … core0-fp=ok …`; poi tre righe `[R0546] flip core: grant ok (virt_h=2560)`, `[R0546] flip core: started (nbuf=5 cut=1 phi=-4907 m=1000)` e `[R0546] flip core: anchored period_us=…` (circa 20000). Nelle righe di stato, al posto di ` vs: off`, un blocco che comincia con ` flip: on n=5 cut=1 mode=O2 phi=-4907 m=1000 …`, e ` wk=<numero>/0/1`: **il primo numero cresce** (è il core 1, Denise), **il secondo resta 0** (il core 2 fa il flip, non dorme più: è giusto così).
- **S:** niente `smp-cores` nel banner, ` vs: off` e ` wk=3/2/1` sempre uguale.
- **H:** il banner con `r0544-bench-h … smp-cores=on … board-hash=on id=62c539464045b701b1499b4ab0c6c9ef67e50bfe`, righe `[BH]` e `[BF]` (due per quadro) e, nelle righe di stato, un pezzo finale ` cores: kind=h …`.
- In tutti: righe di stato ogni 5 secondi; l'ultima riga può essere tagliata dallo spegnimento.

## Che cosa ferma la seduta — fermati e dimmelo, non ripetere

La macchina è deterministica: una ripetizione nasconderebbe la prova.

- Una riga che comincia con `FATAL`, **qualsiasi riga con `WARNING`** (anche `WARNING flip-mbox`, `flip-stall`, `flip-anchor`, `flip-offset`), un `[FAIL]`; un blocco (le righe smettono di arrivare); una cattura vuota o che finisce dopo `[BOOT] 3`.
- **In un kernel F:** un `throttled` diverso da `0x00000000` (il core 2 lavora sempre: se la scheda si scalda fino a rallentare è un risultato, non un avvio da rifare); la scritta ` flip: refused`; il primo numero di `wk` che non cresce.
- **Se l'immagine o il suono di un avvio F ti sembrano diversi dal solito** (a parte le due differenze volute): dimmelo, è uno STOP con un risultato.

## Che cosa si ripete — solo su mia indicazione, una volta per avvio

Una cattura danneggiata (un byte perso, un'interruzione), il disco o il kernel sbagliati, un `throttled` diverso da zero **in un avvio S o H**. **Ogni avvio si ripete al massimo una volta:** se la ripetizione dello stesso avvio è di nuovo da rifare, è uno STOP.

---

## La regola che decide, esattamente come l'hai ratificata (ADR-0084 D12.4)

> *"The outcome rules: his statement decides only if every combination has a declared outcome. Precedence: the first row that applies decides. Instrument means F1-F3 and F6 and the Oracle boots. A boot with capture damage, a wrong diskette, or `throttled` above 0 on an S or H boot is an invalid boot, repeated at most once per boot; a second invalid boot of the same kind is a STOP; every other validity failure is hard (row 1). The speedup reading's verdict (UNAMBIGUOUS, AMBIGUOUS exit 4) does not change this table.*
> *1. hard - a hang, a `FATAL`, any `WARNING`, a `[FAIL]`, a hash difference, a constant `wk`, `fmis` above 0, `throttled` above 0 on an F boot, R0543's tier 3, F5 failing, or any other V-rule failure: STOP with a finding, never repeated. 2. `firmware_same: no`: the sitting is not read. 3. no `statement.txt`: not a pass (silence is not consent). 4. tearing (worst title) as before or worse: STOP. 5. picture and sound otherwise not as usual: STOP. 6. an instrument failure (F1-F3, F6) and tearing not gone: STOP. 7. tearing less: PARTIAL, to Francesco, never accepted by the session; the default stays OFF. 8. F5 at ADR-0082 D3's tier 2 or undetermined, or an instrument failure with tearing gone: PARTIAL. 9. he saw flashing or stutter: PARTIAL. 10. otherwise: PASS. If `lag_noticed` is yes beside this row the outcome is "PASS, Q5 reopened (R-FLIP-LATENCY)": the freeze waits for his answer."*

**In parole semplici** (si legge dall'alto: vale la prima riga che si applica):

1. un guasto vero (un blocco, un `FATAL`, un `WARNING`, l'Oracolo che trova una differenza, la scheda che rallenta per il calore in un avvio F, il kernel nuovo più lento di quello di controllo oltre la soglia di R0543…): **STOP**;
2. il firmware è cambiato: la seduta **non si legge** (i numeri della seduta (a) non valgono più) e la release torna a te;
3. nessuna tua risposta: **non è un PASS** (il silenzio non è consenso);
4. il tearing, sul titolo peggiore, è **come prima** o **peggio**: **STOP**;
5. immagine o suono **non come al solito**: **STOP**;
6. uno strumento del flip non torna e il tearing non è sparito: **STOP**;
7. il tearing è **meno** ma non sparito: **PARZIALE** (decidi tu; io non lo accetto mai da solo);
8. la velocità solo "fascia 2" di R0543, o una misura indeterminata, o uno strumento che non torna con il tearing sparito: **PARZIALE**;
9. hai visto **scatti o lampeggi**: **PARZIALE** (il problema della cadenza torna aperto);
10. altrimenti: **PASS**. Se però hai notato l'immagine **in ritardo**, il PASS aspetta la tua decisione sul ritardo prima del congelamento.

**Se l'esito non è PASS**, l'immagine che si spedisce resta quella di oggi (senza flip core), e il ramo resta come prova. **La lettura della velocità** (l'accettazione del milestone) viene stampata **accanto** all'esito e non lo cambia.

---

## Dopo la seduta, dimmi (con le tue parole)

1. Che le catture sono in `logs/` con i nomi della tabella (`r0546_b1_f_sota.log` … `r0546_b8_h_wb13.log`, e `r0546_b9_g_sota.log` se hai fatto il facoltativo).
2. **Le tue risposte** dopo l'avvio 3 (il tearing per titolo, immagine e suono, scatti o lampeggi, il ritardo).
3. **Il firmware è lo stesso** delle ultime sedute (`start4.elf` del 18/06/2026, nessun `armstub*.bin`)?
4. Se hai fatto l'avvio 9: il tearing di G su *State of the Art*.
5. Qualsiasi cosa strana che hai notato (anche solo un dubbio).

**Poi io lancio sul PC** (non serve che tu faccia niente): il confronto dei due avvii H con l'host (`tools/board_compare_exit.sh`, con gli strumenti costruiti dalla stessa ricetta di R0544 in `build-r0544-cmp`), poi le due letture indipendenti della regola (Python e Perl, devono dare la stessa riga finale), con le tue risposte copiate parola per parola nel file `statement.txt`:

```sh
REFEXPORT_NEW=/home/francesco/projects/r0546-gate3-wt/build-r0544-cmp/refexport_new ORACLE=/home/francesco/projects/r0546-gate3-wt/build-r0544-cmp/oracle \
  bash tools/board_compare_exit.sh logs/r0546_b7_h_capricorn.log /home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom "/home/francesco/Amiga_Floppy/Capricorn One (Cydonia).adf" > logs/r0546_b7_h_capricorn.cmp.out
#   (lo stesso per r0546_b8_h_wb13 con Wb13_1.adf; e tests/check_cores_log_grammar.sh su ogni cattura H > .gram.out)
python3 -I -B releases/R0546_Flip_Core/tests/host/flip_sitting_rule.py logs/r0546_b{1_f_sota,2_f_capricorn,3_f_wb13,4_s_sota,5_s_capricorn,6_s_wb13}.log \
  --statement statement.txt --oracle logs/r0546_b7_h_capricorn.{log,cmp.out,gram.out} logs/r0546_b8_h_wb13.{log,cmp.out,gram.out} \
  --h-id 62c539464045b701b1499b4ab0c6c9ef67e50bfe --images releases/R0546_Flip_Core/tests/target/bench_images_r0546.txt --commit 14cceab0 --speedup [--g logs/r0546_b9_g_sota.log]
bash releases/R0546_Flip_Core/tests/host/flip_sitting_rule_2.sh  (gli stessi file)
```

**Durata:** circa 45 minuti in tutto (tre avvii F da 3,5–4,5 minuti, tre S da 3,5–4,5, due H da circa 2 minuti, più i cambi di scheda; il facoltativo circa 3,5 minuti).

---

*Prima di questa (2026-10-15, sera):* **Nessuna seduta in attesa.** La seduta (a) di R0546 è **FATTA il 2026-10-15**: calibrazione letta, esito **O2** (il firmware cambia l'immagine solo al vblank: nessuna cucitura in 64 foto), 5 buffer, nessuna condizione d'arresto; firmware «si non ho mai cambiato il firmware»; avvio di misura fino a `t=260` senza errori, ripetizioni e salti l'8,2 % dei cambi (9,2 % nel finale). Prossima: la seduta (b), il cui foglio arriva con il Gate 3 parte B.

*(Era)* **Una seduta in attesa: R0546, seduta (a) — la calibrazione del "flip core" e l'avvio di misura, quando vuoi, circa 20 minuti.** Due avvii a freddo: la calibrazione (circa 60 foto, tre per passo) e *State of the Art* fino a `t=260` col kernel di misura. Nulla viene giudicato. Il foglio qui sotto è la copia di `releases/R0546_Flip_Core/docs/run_sheet_a.md` del ramo `r0546-gate3` (commit `1d148fba`).

## R0546, seduta (a)

**Che cos'è.** È la prima delle due sedute di R0546 (il "flip core": il cambio d'immagine fatto da un core libero, il core 2, nel momento in cui lo schermo è vuoto, per togliere il tearing). L'hai approvata il 2026-10-15 con le parole «R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b». **La seduta è tua e solo tua** (è la prova sulla scheda vera: io non la faccio e non la simulo); io ho preparato i due kernel, gli script che leggeranno le catture e questo foglio.

**Nulla viene giudicato in questa seduta.** È una misura: serve a capire *come* il firmware applica il cambio d'immagine (subito, o solo all'inizio del quadro successivo) e *dove* cade, per scegliere poi i numeri del kernel finale. Se qualcosa non va come qui descritto, **non ripetere: mandami la cattura** e dimmi che cosa hai visto.

Ci sono **due avvii**:
1. **Calibrazione** (circa 3–5 minuti): uno schermo a strisce che cambia passo ogni 6 secondi. **Tu fai le foto** (circa 60).
2. **Misura** (circa 5 minuti): *State of the Art* con il kernel di misura, fino a `t=260`. **Nessuna foto.**

---

## I kernel (già pronti)

Li ho costruiti io il 2026-10-15 da un clone pulito del commit `66d4240fc1c2…` del ramo `r0546-gate3`, con lo script `releases/R0546_Flip_Core/tests/target/build_flip_images.sh`, che ha superato tutti i suoi controlli. **Si riconoscono dal banner** (la prima riga della cattura): il kernel di calibrazione ha `r0546-bench-c` e ` flip-cal=on`; quello di misura ha `r0546-bench-m`, ` flip-core=on` e ` smp-cores=on`.

| avvio | kernel | da copiare come `kernel8.img` | byte | sha256 | disco in `/aminds/disks/` | cattura (in `logs/`) | quando fermarsi |
|---|---|---|---|---|---|---|---|
| **1** | calibrazione `r0546-bench-c` | `/home/francesco/projects/r0546-gate3-wt/build-r0546-cal/kernel8.img` | 636892 | `87f1d3c43de095cb718801bbf0d32cc54969533e26c0515c6a46f49dac9bfb52` | nessuno (non legge dischi; puoi lasciare la cartella vuota) | `r0546_a1_cal.log` | dopo la riga `table end` **e** dopo aver fatto tutte le foto (sotto) |
| **2** | misura `r0546-bench-m` | `/home/francesco/projects/r0546-gate3-wt/build-r0546-m-sota/kernel8.img` | 933068 | `bd164895709fc0640c58ab34b86d228f0688fea4a2d69c3ffb28ec7ac0635923` | `State of the Art (Spaceballs).adf` (una **copia**) | `r0546_a2_m_sota.log` | **`t=260`** |

Prima di copiare un kernel, se vuoi, controllalo: `sha256sum <file>` deve dare esattamente il valore della tabella.

**`config.txt` resta com'è** (nessuna modifica: la modalità a 50 Hz è quella di sempre).

**Sempre COPIE sulla scheda, mai gli originali.** Il dischetto dell'avvio 2 è una copia di `~/Amiga_Floppy/State of the Art (Spaceballs).adf`; l'originale non si tocca.

---

## Collegamenti e alimentazione (come l'ultima volta)

- Filo RX dell'adattatore seriale sul Pi GPIO14 (pin 8), il filo del Pico come sempre (Pico GP0 → GPIO15). **Masse comuni:** Pi pin 6, massa dell'adattatore e massa del Pico.
- **Mani a posto:** né tastiera, né mouse, né joystick durante gli avvii.
- Il Pi dal suo alimentatore; HDMI collegato come sempre, **allo stesso schermo delle sedute precedenti**.
- La scheda SD è la stessa per i due avvii; cambia solo il `kernel8.img` (e, per l'avvio 2, il dischetto in `/aminds/disks/`, l'unico file lì dentro; gli altri nella cartella `parcheggio`).
- **Il firmware** dovrebbe essere quello di sempre (`start4.elf` del 18/06/2026, nessun `armstub*.bin`). **Se l'hai aggiornato, dimmelo prima di cominciare.** Alla fine ti chiederò: «il firmware è lo stesso?».

## La cattura (come sempre)

Aprila **prima** di accendere, chiudila **dopo** lo spegnimento; il nome è quello della tabella. Vanno bene tutti e due i modi:

```sh
picocom -b 115200 /dev/ttyUSB0 --logfile /home/francesco/projects/Aminds/logs/r0546_a1_cal.log
```

oppure

```sh
stty -F /dev/ttyUSB0 115200 raw -echo
cat /dev/ttyUSB0 | tee /home/francesco/projects/Aminds/logs/r0546_a1_cal.log
```

(Le righe di picocom stesso, all'inizio e alla fine, le tolgono gli strumenti: non serve fare niente a mano. L'ultima riga tagliata dallo spegnimento non è un danno.)

**L'avvio a freddo, ogni volta:** stacca l'alimentatore, **aspetta 5 secondi**, riattaccalo, con la cattura già aperta.

---

## Avvio 1: la calibrazione (con le foto)

### Che cosa vedrai

1. **Il passo 0 (la prova delle sei schermate), circa 25 secondi.** Lo schermo mostra, una dopo l'altra, **sei schermate**, ognuna per 2 secondi, e poi **tutte e sei di nuovo**:
   - strisce verticali bianche e nere con un riquadro nero al centro e dentro una grande **A**;
   - strisce verticali (spostate) con dentro una grande **B**;
   - poi una grande cifra **2**, una **3**, una **4**, una **5** (bianche su fondo nero, a tutto schermo).
   **Guarda e ricordati quali hai visto.** *(Corretto il 2026-10-15, sera, dopo la tua domanda: questo passo **misura** quanti buffer il firmware mostra; **il "5" può mancare ed è un risultato, non un errore**: se compare, la release userà 6 buffer, se manca 5. Ci si ferma solo se manca anche il "4".)* Dimmi anche se qualcuna era sbagliata (per esempio confusa, nera, o un'immagine diversa). Le foto del passo 0 sono **facoltative**: se ti è comodo, una foto per schermata va benissimo.

2. **I passi da 1 a 20, 6 secondi ciascuno (circa 2 minuti).** Lo schermo mostra **sempre la stessa immagine**: strisce verticali bianche e nere, il riquadro al centro con **A** o **B**, e **a volte una fascia orizzontale** in cui le strisce sono spostate. Sono normali tutte e due le cose: l'immagine intera (A o B) e la fascia. **In alto a sinistra c'è scritto il passo** (`STEP 01`, `STEP 02`, … `STEP 20`), e **sul bordo sinistro c'è un righello** con tacche e numeri di riga (000, 064, 128, …).

3. **Dopo il passo 20 il giro ricomincia da solo dal passo 1** (non finisce mai: si spegne a mano). Se ti sei perso un passo, **aspetta il giro dopo e rifallo**: non è un problema.

### Le foto (circa 60)

- **Tre foto per ogni passo da 1 a 20.** Va benissimo **una raffica da tre** (tre scatti di fila): l'immagine non cambia da un quadro all'altro. **Niente video.**
- **Scatta solo dopo che il numero del passo è sullo schermo da almeno un secondo** (quando appare `STEP 07`, conta "uno" e poi scatta).
- **Dove puntare il telefono:** di fronte allo schermo, **dritto** (non di sbieco), alla stessa altezza; deve entrare **tutta l'immagine**, in particolare **il numero del passo in alto a sinistra** e **il righello sul bordo sinistro**, da cima a fondo. Tieni fermo il telefono.
- **Luce normale, niente flash, niente "modalità notte"**, niente zoom digitale spinto. Se lo schermo riflette una lampada, spostati un poco.
- Le foto vanno tutte in una cartella sola: **`/home/francesco/projects/Aminds/logs/r0546_a_foto/`**. **I nomi dei file non contano** (lascia quelli del telefono): io riconosco il passo dal numero scritto sullo schermo nella foto. Se una foto è venuta male, scattane un'altra al giro dopo: non cancellare niente.

### Quando fermarsi

Spegni quando **hai tutte le foto** (tre per ogni passo, 1–20) **e** la cattura contiene la riga `[R0546 CAL] table end` (arriva subito dopo il passo 20 del primo giro, circa 2 minuti e mezzo dopo l'accensione). Per vederla in un secondo terminale:

```sh
watch -n 2 "grep -a '^\[R0546 CAL\]' /home/francesco/projects/Aminds/logs/r0546_a1_cal.log | tail -2"
```

Mostra le ultime righe della calibrazione: prima `grant`, `started`, `anchored`, poi `step 0 round 1/2`, `step 0 round 2/2`, poi una riga per passo (`step 1/20 …`, …), e dopo il passo 20 la tabella che finisce con `table end`. Va bene anche lasciarlo andare un giro o due in più.

---

## Avvio 2: la misura (*State of the Art*, nessuna foto)

1. Con la scheda sul PC: copia il kernel di misura come `kernel8.img` e metti in `/aminds/disks/` **solo** una copia di `State of the Art (Spaceballs).adf`.
2. Apri la cattura `r0546_a2_m_sota.log` e, se vuoi, il controllo del tempo:
   ```sh
   watch -n 5 "grep -a '^\[R0449 KS\] t=' /home/francesco/projects/Aminds/logs/r0546_a2_m_sota.log | tail -1 | grep -aoE '^\[R0449 KS\] t=[0-9]+s|ratio=[0-9]+|flip: [a-z]+'"
   ```
3. **Avvio a freddo.** **Non toccare niente.** La demo parte da sola.
4. Quando l'ultima riga di stato arriva a **`t=260`**, stacca l'alimentatore e chiudi la cattura (circa 5 minuti).

Questo kernel cambia l'immagine con il nuovo metodo ma **senza ancora i numeri giusti** (sono quelli che sceglieremo dopo questa seduta): **potresti vedere tearing o qualche scatto, ed è normale; non giudicare niente**. Serve a contare quante volte un quadro viene ripetuto o saltato, perché tu lo veda prima della seduta (b). Nelle righe di stato, al posto di ` vs: off` di una volta, c'è un blocco che comincia con ` flip: on n=…`.

Se questo avvio va storto (nessuna immagine, righe di stato che smettono di arrivare, una riga `FATAL`): **non ripeterlo**, mandami la cattura. Non rende invalida la calibrazione: in quel caso lo rifaremo una volta all'inizio della seduta (b).

---

## Che cosa è normale

- Avvio 1: nella cattura il banner con `r0546-bench-c … flip-core=on flip-cal=on`, poi le righe `[R0546 CAL] grant virt_h=… buffers=…`, `started`, `anchored period_us=…` (circa 20000), le due righe del passo 0, poi una riga ogni 6 secondi. Nessuna riga di stato `[R0449 KS]` (in questo avvio la macchina Amiga non gira).
- Avvio 2: il banner con `r0546-bench-m … smp-cores=on flip-core=on`, le righe `[R0546] flip core: grant ok …`, `started …`, `anchored …`, poi le solite righe di stato ogni 5 secondi con il blocco ` flip: on …`.
- Lo schermo dell'avvio 1 non mostra nessun gioco: solo strisce, righello, numero del passo e la lettera.

## Che cosa ferma la seduta — fermati e dimmelo, non ripetere

- Una riga che comincia con `FATAL`, un blocco (le righe smettono di arrivare), una cattura vuota.
- Nell'avvio 1: nessuna immagine a strisce, oppure al passo 0 manca anche il "4" (o compaiono schermate che non sono A, B, 2, 3, 4, 5). *(Il solo "5" mancante non ferma niente: vedi sopra.)*
- ~~Avvio 2 (misura): aspetta che io abbia letto la cattura della calibrazione~~ **Via libera (2026-10-15, sera):** la calibrazione è fatta; il firmware ha concesso 5 buffer (`grant virt_h=2560 buffers=5`, il "5" mostrato come "4"), e il kernel di misura prende da solo il numero concesso, quindi usa 5 buffer **così com'è**: l'avvio 2 si fa con il kernel della tabella, senza cambiamenti.
- Una riga `[R0546 CAL] anchor refused …` **non** è un motivo per ripetere: è un'informazione (la leggo io).

---

## Dopo la seduta, dimmi (con le tue parole)

1. Che le due catture sono in `logs/` (`r0546_a1_cal.log`, `r0546_a2_m_sota.log`) e le foto in `logs/r0546_a_foto/`.
2. **Passo 0:** hai visto tutte e sei le schermate (A, B, 2, 3, 4, 5)? Se no, quali mancavano o erano sbagliate?
3. **Il firmware è lo stesso** delle ultime sedute (`start4.elf` del 18/06/2026, nessun `armstub*.bin`)?
4. Qualsiasi cosa strana che hai notato (anche solo un dubbio).

**Nulla di questa seduta viene giudicato.** Dopo, io leggo le foto contro il righello e scrivo una tabella (la regola di lettura è fissata prima delle foto: una tacca del righello si legge al quarto, e due letture "coincidono" se distano al massimo 32 righe); poi due programmi indipendenti (uno in Python, uno in Perl) calcolano l'esito con la regola che hai approvato e devono dare lo stesso risultato. Se l'esito permette di proseguire, ti scriverò i numeri scelti (in un riquadro del foglio della seduta (b), dove potrai porre il veto) insieme alle cifre di ripetizioni e salti misurate nell'avvio 2; se invece una delle condizioni di arresto scatta, mi fermo e la release torna a te con il risultato.

**Durata:** circa 20 minuti in tutto (la calibrazione 3–5 minuti più le foto, la misura circa 5 minuti, più i cambi di scheda).

---

*Prima di questa (2026-10-15):* **Nessuna seduta in attesa.** La seduta R0543 (il "flip" dei core di default) è fatta e letta il 2026-10-15: **fascia 1 su tutti e tre i titoli**, prova di scrittura **PASS**, nessun `FATAL` né `WARNING`; R0543 è congelata e si unisce a `main` (ADR-0082 D3: fascia 1 più la tua parola). Il firmware: «il firmware non è cambiato» (V5 regge). Immagine e suono: «I kernerl F erano visivamente più gluidi e l'audio non era mai calante. Persiste il tearing..» e «tearing uguale a prima, nessun peggioramento»: il tearing è quello di prima (R0510-B), non una conseguenza dei core. Le altre sedute sono storia, più la seduta facoltativa R-DN6. La prossima release è R0544 (Cores Acceptance): il suo Gate 0 è scritto e aspetta le tue risposte Q1–Q9; anche la ricerca R0545 (bus e CIA) aspetta le tue domande. Nessuna di queste richiede una seduta sulla scheda adesso.

**FATTA il 2026-10-15 (la ripetizione degli avvii 7 e 8, la nota del 2026-10-14, sera):** hai rifatto gli avvii 7 e 8 con `wbtest.adf` = copia di `r0531_test.adf` (impronta `a450c571…`, giusta). **PROVA DI SCRITTURA: PASS.** Avvio 7: `gen=26`, 26 commit e 26 settori scritti, 0 errori; il controllo del dischetto (`adf_tools.py walk`) dà `dirs=33 errors=0 unref=0 bmx=0` e l'impronta del file è **uguale** a quella del primo avvio di R0531 (`e59b19eb…`: la scrittura è deterministica, ora con Denise sul core 1). Avvio 8: niente scritto (`gen=0`), stesso controllo, Workbench alla scrivania («il workbench all'avvio 8 è partito a t=65»). I due avvii della prima volta (con `Wb13_1.adf`, impronta `921ccb7e…`) erano un avvio non valido per disco sbagliato, come previsto dal foglio: ripetuti, non un difetto. I nomi dei file sono `…_bis` invece di `…1b/2b` (non conta). Resoconto: `releases/R0543_Cores_Default_Flip/docs/gate4_board_sitting.md`.

*(Era) Una seduta in attesa: la 0000000000000000000 (R0543, il "flip" dei core di default) — quando vuoi, circa 45 minuti.* **Fatta (vedi sopra).** Sei avvii a coppie (immagine di oggi S contro immagine con i core accesi F, *State of the Art*, *Capricorn One*, *Workbench 1.3*, nell'ordine S F F S S F), poi la prova di scrittura del dischetto (due avvii) e due avvii facoltativi di un minuto (*Bubble Bobble*, *MonkIsla_orig*); è stato eseguito *MonkIsla_orig* (una cattura con due avvii, senza `FATAL` né `WARNING`), *Bubble Bobble* no.

*Prima di questa (2026-10-13, dopo R0542):* **nessuna seduta in attesa.** La coppia W nuova (R0542, seduta (b), 2026-10-13) è fatta e letta: PASS. Anche la (b) nel suo insieme (H H W W) e la (c) danno PASS; R0542 è congelata. La prossima, se la vorrai, sarà quella di R0543 (il "flip" dei core di default, come release separata: l'hai confermato, «R0543: sì, accensione come release separata.»); per ora nessuna.

*Prima di questa (2026-10-13, mattina):* **(era) Una seduta in attesa: la 000000000000000000 (R0542, la nuova coppia W della seduta (b)) — quando vuoi, circa 15 minuti.** Due avvii a freddo con *State of the Art* e la nuova immagine W (profondità 32 e la "trattenuta" del core 1, l'emendamento A1 che hai ratificato il 2026-10-12). Gli avvii H 1 e 2 del 2026-10-12 restano validi e non si rifanno. La seduta (c) è già fatta (PASS, 2026-10-12).

*Prima di questa (2026-10-12):* **Una seduta in attesa: la 00000000000000000 (R0542, seduta (b)) — quando vuoi.** È la prima seduta di Denise sul core 1: quattro avvii a freddo con *State of the Art*, il confronto con l'host deciso da uno script. La seduta (c) (il campanello d'allarme, immagine K) verrà dopo: il suo foglio è la sezione 00000000000000000-c, subito sotto la (b), scritto il 2026-10-12 (Gate 3, parte B) — **da fare solo dopo che la (b) ha dato `PASS`**.

*Prima di questa (2026-10-11):* nessuna seduta in attesa. La 0000000000000000 (R0540, il Frozen Reference misurato sulla scheda) è fatta e letta il 2026-10-11: R0540 è congelata. Le altre sono storia, più la seduta facoltativa R-DN6. **Firmware (V5 di R0540), 2026-10-11: hai confermato "Firmware R0540: lo stesso" (`start4.elf` del 18/06/2026, nessun `armstub*.bin`); V5 regge, R-PROBE-FWREV non scatta.** R0541 (Denise sul core 1, la parte host) non ha richiesto nessuna seduta.

*Prima di questa (2026-10-10):* la 000000000000000 (R0539, il benchmark dell'immagine finale) è fatta e letta: fascia 1, R0539 congelata. La decisione di R0538 ("Go per SMP Substrate") non richiedeva sedute. **Firmware (V5 di R0539), 2026-10-10: Francesco ha confermato che il firmware era lo stesso (`start4.elf` del 18/06/2026, nessun `armstub*.bin`); V5 regge, R-PROBE-FWREV non scatta.** SMP Substrate è chiuso (2026-10-10); *Components on Cores* è aperto (R0540).

## 0000000000000000000. (FATTA) R0543: l'immagine finale con i core accesi — il benchmark prima e dopo, la prova di scrittura e due avvii facoltativi (quando vuoi, circa 45 minuti) — 2026-10-13

**FATTA il 2026-10-14/15:** sei avvii letti da due lettori indipendenti (Python e Perl) e riletti su copie ripulite e su un clone pulito: **fascia 1 su tutti e tre i titoli**. Su ogni titolo e in ogni blocco la velocità reale (`ratio`) dei kernel F è **100** (il kernel di oggi, S, sta a 80–94 nelle finestre che contano): *State of the Art* +17…+20 punti, *Capricorn One* +8,5 (+24 nella fase più pesante), *Workbench 1.3* +7…+11; lo stato della macchina (V7) è uguale in ogni finestra; nessun disturbo, `throttled` sempre 0, il passo più lungo di *State of the Art* è 199 righe (sotto la soglia di 255: R-FQ-BOARD non scatta). La previsione che avevo scritto prima delle catture ha retto. **Prova di scrittura: PASS** (dopo la ripetizione degli avvii 7 e 8, sopra). Facoltativi: *MonkIsla_orig* senza `FATAL` né `WARNING` (la cattura contiene due avvii, il lettore la segnala solo per la struttura); *Bubble Bobble* non fatto. Le tue parole: «il firmware non è cambiato»; «I kernerl F erano visivamente più gluidi e l'audio non era mai calante. Persiste il tearing..»; «tearing uguale a prima, nessun peggioramento». R0543 è congelata. Resoconto: `releases/R0543_Cores_Default_Flip/docs/gate4_board_sitting.md`. **Il testo che segue è quello scritto prima della seduta, tenuto come storia.**

**(Era in attesa, ora fatta.)** È la seduta di R0543, il "flip": l'immagine che si spedisce (quella che hai chiamato `ks`, con la ROM Kickstart) ora fa lavorare **Denise sul core 1**, come hai chiesto il 2026-10-13 («R0542: unisci a main al congelamento e accendi i core di default»; «R0543: sì, accensione come release separata.»). Il 2026-10-13 hai ratificato il piano con le parole «R0543: S1 a; S2 b; S3 sì; S4 MonkIsla_orig; S5 sì in blocco.» e hai scelto *MonkIsla_orig.adf* per il secondo avvio facoltativo. **La seduta è tua e solo tua** (è la validazione sulla scheda vera: io non la faccio e non la simulo): io ho solo preparato i kernel, gli script e questo foglio.

**Che cosa e perché, in breve.** Finora i core 1–3 erano accesi ma Denise lavorava sul core 0, come sempre. Ora il core 1 fa il lavoro di Denise e il core 0 va più veloce. Questa seduta risponde a una domanda sola: **l'immagine nuova (F) va almeno tanto veloce quanto l'immagine di oggi (S) e, come ho previsto, va in tempo reale (`ratio` 100) su tutti e tre i titoli, senza niente di peggio?** Si misura con sei avvii a coppie (S e F sugli stessi tre titoli). Poi la prova di scrittura del dischetto (il metodo di R0531) con l'immagine nuova, perché ora la scrittura sulla scheda avviene mentre il core 1 lavora; e, se ne hai voglia, due avvii di un minuto con altri due giochi. Se tutto torna, `r0543-gate3` si unisce a `main`; se no, `main` resta com'è (core spenti) e il ramo resta come prova.

**Un avvertimento sulla cartella (il tranello di CMake).** Ogni immagine si costruisce in una cartella *nuova con un nome nuovo*, e si leggono i due segni: la riga di configurazione `R0542 cores: ON` e la parola ` smp-cores=on` nel banner (per le immagini S, invece, `R0542 cores: OFF` e *nessuna* parola `smp-cores`). Lo script che ha costruito i kernel di questa seduta (`releases/R0543_Cores_Default_Flip/tests/target/build_bench_images.sh`) li ha controllati tutti e due per ogni immagine, e ha controllato che l'immagine S sia *esattamente* il commit del flip costruito con un solo interruttore (`-DAMINDS_SMP_CORES=OFF`): i due file sono identici byte per byte.

**I kernel sono pronti.** Li ho costruiti io il 2026-10-13, da cloni puliti, con lo script del Gate 3: le immagini F (e la prova di scrittura e i facoltativi) dal commit del flip `f4a805f848da…` del ramo `r0543-gate3`; le immagini S da `main` prima del flip, il commit `6c5b1c34…`. I nomi dentro le immagini sono `r0543-bench-s` (oggi) e `r0543-bench-f` (core accesi), della stessa lunghezza; **si riconoscono dal banner**: l'immagine F contiene ` smp-cores=on`, la S no. Lo script ha superato tutti i suoi controlli (banner, controllo dell'immagine di boot, controlli del lavoratore del core 1, il confronto byte per byte S contro "flip con un interruttore"). Gli sha256 completi sono qui sotto e in `/home/francesco/projects/Aminds/build-r0543-f-sota/bench_images_r0543.txt`.
| avvio | immagine | titolo | kernel da copiare come `kernel8.img` | byte | sha256 (inizio) | disco in `/aminds/disks/` | cattura (in `logs/`) | fermati a |
|---|---|---|---|---|---|---|---|---|
| **1** | **S (oggi)** | State of the Art | `/home/francesco/projects/Aminds/build-r0543-s-sota/kernel8.img` | 913188 | `48e98688918bdd89…` | `State of the Art (Spaceballs).adf` | `r0543_1_s_sota.log` | **`t=180`** |
| **2** | **F (core accesi)** | State of the Art | `/home/francesco/projects/Aminds/build-r0543-f-sota/kernel8.img` | 919832 | `3ecff8cb21db8a4d…` | `State of the Art (Spaceballs).adf` | `r0543_2_f_sota.log` | **`t=180`** |
| **3** | **F (core accesi)** | Capricorn One | `/home/francesco/projects/Aminds/build-r0543-f-capricorn/kernel8.img` | 919816 | `826c65de3f6d0d30…` | `Capricorn One (Cydonia).adf` | `r0543_3_f_capricorn.log` | **`t=205`** |
| **4** | **S (oggi)** | Capricorn One | `/home/francesco/projects/Aminds/build-r0543-s-capricorn/kernel8.img` | 913180 | `ba337db368fec872…` | `Capricorn One (Cydonia).adf` | `r0543_4_s_capricorn.log` | **`t=205`** |
| **5** | **S (oggi)** | Workbench 1.3 | `/home/francesco/projects/Aminds/build-r0543-s-wb13/kernel8.img` | 913140 | `58483cb120db974c…` | `Wb13_1.adf` | `r0543_5_s_wb13.log` | **`t=200`** |
| **6** | **F (core accesi)** | Workbench 1.3 | `/home/francesco/projects/Aminds/build-r0543-f-wb13/kernel8.img` | 919784 | `70141f6db23edcb2…` | `Wb13_1.adf` | `r0543_6_f_wb13.log` | **`t=200`** |
| **7** | **F (core accesi)** | prova di scrittura (1) | `/home/francesco/projects/Aminds/build-r0543-f-wbtest/kernel8.img` | 919784 | `b0b4990f8936a70e…` | `wbtest.adf` | `r0543_7_t_wbtest1.log` | **`t=255`** |
| **8** | **F (core accesi)** | prova di scrittura (2) | `/home/francesco/projects/Aminds/build-r0543-f-wbtest/kernel8.img` | 919784 | `b0b4990f8936a70e…` | `wbtest.adf` | `r0543_8_t_wbtest2.log` | **`t=60`** |
| **9** | **F (core accesi)** | Bubble Bobble (facoltativo) | `/home/francesco/projects/Aminds/build-r0543-f-bubble/kernel8.img` | 919800 | `e66ab84d5c8ca866…` | `Bubble Bobble.adf` | `r0543_9_o_bubble.log` | **`t=60`** |
| **10** | **F (core accesi)** | MonkIsla (facoltativo) | `/home/francesco/projects/Aminds/build-r0543-f-monkisla/kernel8.img` | 919800 | `06b1d30ce3da9df5…` | `MonkIsla_orig.adf` | `r0543_10_o_monkisla.log` | **`t=60`** |

**Gli sha256 completi** (anche sulla tabella le prime 16 cifre bastano per riconoscerli; prima di copiare un kernel, se vuoi, controllalo con `sha256sum <file>`):

- `build-r0543-s-sota`: 913188 byte, `48e98688918bdd894b8dc7ea9b5558a4c58c00136f5f647987805b7945ce5456`
- `build-r0543-s-capricorn`: 913180 byte, `ba337db368fec8724eab73a15bc7af25b6f403f739227a0bb31e0c382114f01e`
- `build-r0543-s-wb13`: 913140 byte, `58483cb120db974c8c8c2610ea414e0013ac14acadc9509db95bc16fa4f484d5`
- `build-r0543-f-sota`: 919832 byte, `3ecff8cb21db8a4ddb04693b4e21adbe36099f8cb3d7e833006d11cc0c4dc4cc`
- `build-r0543-f-capricorn`: 919816 byte, `826c65de3f6d0d30cf52054d35b3d7953c72fab929157769c28f96def9fcef7c`
- `build-r0543-f-wb13`: 919784 byte, `70141f6db23edcb25a6454d01fce92f544b045aa5669acd93fb0d38a02a7b2e9`
- `build-r0543-f-wbtest`: 919784 byte, `b0b4990f8936a70e5a166772c92981f00723db4a8e4f70f9c61452ea480139d7`
- `build-r0543-f-bubble`: 919800 byte, `e66ab84d5c8ca866207f447883eaab0426a6f843efca7fb6463f56a38fc7a3d5`
- `build-r0543-f-monkisla`: 919800 byte, `06b1d30ce3da9df53c87d9bfccd070155a1c76bbc8bebd54f7c961cb1315d16c`

**Importante: sempre COPIE sulla scheda, mai gli originali.** I dischetti sono copie dei file di `~/Amiga_Floppy/` (che non si toccano mai); in particolare **`wbtest.adf` è una copia di `~/Amiga_Floppy/r0531_test.adf`** (sha256 `a450c5719831c5ecd2904c34dd664109a3ccfb054ac0eef7e5ec28ca19f7f556`), esattamente come per R0531: l'avvio 7 *scrive* in quel file sulla scheda, quindi prima dell'avvio 7 la copia dev'essere fresca (stesso sha256 dell'originale).

**Collegamenti e alimentazione** (come l'ultima volta):
- Filo RX dell'adattatore sul Pi GPIO14 (pin 8), e il filo del Pico come sempre (Pico GP0 → GPIO15). **Masse comuni:** Pi pin 6, massa dell'adattatore e massa del Pico.
- La tastiera resta sul Pico, ma **mani a posto**: né tastiera, né mouse, né joystick durante gli avvii. **Non toccare niente.**
- Il Pi dal suo alimentatore; HDMI collegato come sempre.

**La scheda SD:**
- In `/aminds/disks/` deve esserci **solo** il dischetto dell'avvio (nome esatto, vedi la tabella); gli altri nella cartella `parcheggio`. La scheda è la stessa per tutti gli avvii.
- Il firmware è quello delle ultime sedute: nessun `armstub*.bin`, `start4.elf` del 18/06/2026. **Se l'hai aggiornato, dimmelo prima.** Dopo ti chiederò di confermarlo.

**La cattura** (aprila prima di accendere, chiudila dopo lo spegnimento; il nome è quello della tabella). Vanno bene tutti e due i modi:

```sh
stty -F /dev/ttyUSB0 115200 raw -echo
cat /dev/ttyUSB0 | tee /home/francesco/projects/Aminds/logs/r0543_1_s_sota.log
```

oppure **picocom, come l'hai usato il 2026-10-12** (115200 baud, `/dev/ttyUSB0`): le righe di picocom stesso, all'inizio e alla fine, le tolgono gli strumenti (la tua decisione D1, «R0542 seduta b: D1 a»); non serve fare niente a mano. **L'ultima riga tagliata dallo spegnimento** (senza a-capo finale) **non è un danno**: gli strumenti la mettono da parte e la stampano (la tua regola «R0542 riga tagliata: a.»).

Per seguire l'avvio in un secondo terminale (cambia il nome del file a ogni avvio):

```sh
watch -n 5 "grep -a '^\[R0449 KS\] t=' /home/francesco/projects/Aminds/logs/r0543_2_f_sota.log | tail -1 | grep -aoE '^\[R0449 KS\] t=[0-9]+s|ratio=[0-9]+|wk=[0-9/]+'"
```

mostra l'ultimo `t=`, il `ratio` e il `wk`.

**L'avvio a freddo, ogni volta:** stacca l'alimentatore, **aspetta 5 secondi**, riattaccalo, con la cattura già aperta. La demo parte da sola.

**Quando fermarsi.** Si guarda il **`t=` dell'ultima riga di stato** (`[R0449 KS] t=180s …`): quando arriva al numero della tabella, stacca l'alimentatore e chiudi la cattura. (Il `t=` corre più piano del tempo vero finché `ratio` è sotto 100: le immagini S ci mettono circa 3,5–4,5 minuti per i tre titoli grandi, le F circa 3,5 minuti; i facoltativi e il secondo avvio della prova di scrittura circa 1 minuto.) **Non fermarti prima** (una cattura corta si ripete) **e non lasciar andare molto oltre** (oltre i 3,5–4 minuti la ricezione della porta seriale può danneggiarsi: R-UART-RX-DAMAGE).

**L'ordine degli avvii** — è *S F F S S F*: *State of the Art* prima S poi F, *Capricorn One* prima F poi S, *Workbench 1.3* prima S poi F (così una deriva lineare nel tempo, il riscaldamento della scheda, si cancella fra i due bracci). Poi le due della prova di scrittura, poi i due facoltativi:

**Per ogni avvio:**
1. Con la scheda sul PC: in `/aminds/disks/` solo il dischetto della tabella (una copia) e il kernel della tabella copiato come `kernel8.img`.
2. Apri la cattura (nome della tabella) e il `watch`.
3. **Avvio a freddo** (sopra). **Non toccare niente.**
4. Al `t=` della tabella: stacca, chiudi la cattura.

**Dopo l'avvio 7 (prima dell'avvio 8!):** metti la scheda sul PC e **copia il file `wbtest.adf` della scheda come `~/Amiga_Floppy/card_r0543_1.adf`** (è il dischetto *scritto* dall'avvio 7: serve per il controllo del dischetto). **Non rimettere una copia fresca**: l'avvio 8 usa il file com'è stato lasciato (Workbench deve ripartire dal dischetto scritto, e `gen` deve restare 0). **Dopo l'avvio 8:** copia di nuovo il `wbtest.adf` della scheda come `~/Amiga_Floppy/card_r0543_2.adf`. Durante l'avvio 8 (circa un minuto) guarda lo schermo: **dimmi se Workbench è arrivato alla scrivania** (non è una cosa che la cattura mostra).

Gli avvii 9 e 10 sono **facoltativi** (un minuto ciascuno, *Bubble Bobble* e *MonkIsla_orig*, copie in `/aminds/disks/` una alla volta): non contano per il verdetto, servono a vedere che con i core accesi non cada nulla su due giochi diversi.

**Cosa è normale.**
- Nei kernel F: il banner con ` smp-cores=on`, **una** riga `[SMP] cores 1-3 arrived 3/3 … core0-fp=ok …`, nessun blocco ` cores:` (l'immagine finale non lo stampa), e in ogni riga di stato ` smp=3/3 wk=<numero>/2/1` dove **il primo numero di `wk` cresce** (di migliaia a ogni riga: è il core 1 che lavora). I kernel F vanno in tempo reale (`ratio` 100 se la previsione regge).
- Nei kernel S (l'immagine di oggi): niente `smp-cores` nel banner e `wk=3/2/1` **sempre uguale**.
- Le righe di stato di F sono un po' più lunghe di quelle di S: è normale.

**Che cosa ferma la seduta — fermati e dimmelo, non ripetere l'avvio.** La macchina è deterministica: una ripetizione nasconderebbe la prova. Sono un fermati-e-dimmelo: una riga che comincia con `FATAL`, un `WARNING`, un `[FAIL]`; un blocco (le righe di stato smettono di arrivare); una cattura vuota o che finisce dopo `[BOOT] 3`; in un kernel F la mancanza della riga `[SMP] … core0-fp=ok`; **un `wk` che non si muove (o si muove troppo piano) in un kernel F**, oppure **un `wk` che si muove in un kernel S**; una differenza fra S e F nello stato della macchina che lo script segnala (`pc`, `frame`, `gen`…, V7); un esito della prova di scrittura che non torna. **E, soprattutto, se l'immagine o il suono di un avvio F (o della prova di scrittura) ti sembrano diversi dal solito — un disturbo, un colore, un suono mancante o sbagliato — è uno STOP con un risultato: dimmelo subito, non si ripete e nulla si unisce a `main`.** Nessuno strumento sulla scheda confronta i pixel o il suono: li giudichi solo tu.

**Che cosa si ripete — solo su mia indicazione, dopo aver letto le catture, e se lo decidi tu:** una cattura danneggiata (un byte perso, un'interruzione), il disco o il kernel sbagliati, un `throttled` diverso da zero. Una cattura danneggiata non si aggiusta a mano: si ripete l'avvio. La riga tagliata dallo spegnimento alla fine **non** è un danno.

**La regola che decide, esattamente come l'hai ratificata** (ADR-0082 D6, la tua «sì, con 99 e 1.000»; la tua «S1 a» del 2026-10-13: un contatore d'uscita peggiore in F non può dare mai la fascia 1):

> *"Tier 1 = no unit adverse **and** `eff >= 99` in every unit (**99 is his**); **tier 2** (to Francesco, never accepted by the session) = no unit tier 3 and either `eff < 99` in some unit (the effect short) or an adverse unit covered by R0539's misprediction band or a V8 violation; **tier 3** (STOP) = an adverse unit not covered. A favourable difference is never a reason for tier 2. The title's tier is its worst unit, the outcome the worst title; `n(H) < 5` is undetermined."* — con una unità **avversa** se `dR < -1.0` oppure `dC > +2.0 %`; le unità sono H (le finestre con `ratio_S < 100`) e i suoi blocchi di 5 finestre; `wk` deve salire di almeno **1.000** per finestra dopo `t = 30` (anche questo è tuo).

In parole: **fascia 1** = su ogni titolo, in ogni blocco, F non è peggiore di S e la velocità reale è almeno 99 (cioè va in tempo reale); **fascia 2** = qualcosa di corto o di peggio ma spiegabile: **la decidi tu, io non la accetto mai**; **fascia 3** = STOP. Con la fascia 1 il flip si unisce a `main` **solo dopo che mi hai detto che immagine e suono erano come al solito** (vedi sotto): fino ad allora il verdetto è «fascia 1, in attesa della tua parola».

**La previsione, scritta prima di qualunque cattura** (ADR-0082 D7, non si modifica dopo): F va a `ratio` 100 (in tempo reale) in ogni finestra su *State of the Art*, *Capricorn One* e *Workbench 1.3*, quindi la mediana di `ratio_F` è almeno 99 in H e in ogni blocco, e la fascia è la 1. Il margine è 11,6 punti di risparmio sul titolo peggiore (serve un risparmio del 23,2 % su *Capricorn One*, 19,2 % su *State of the Art*, 10,1 % su *Workbench*; il core 1 ne ha dato il 34,8 % nella misura di R0542). Su *Workbench* non c'è una misura diretta: lì è una stima.

**Dopo la seduta, dimmi (con le tue parole):**
1. Che le catture sono in `logs/` con i nomi della tabella (`cat` o picocom, uguale), e i due file `card_r0543_1.adf` e `card_r0543_2.adf` in `~/Amiga_Floppy/`.
2. **Il firmware:** è lo stesso delle ultime sedute (`start4.elf` del 18/06/2026, nessun `armstub*.bin`)?
3. **Workbench è arrivato alla scrivania** nell'avvio 8?
4. **La domanda che chiedo a parole, e la fusione aspetta la tua risposta (il silenzio non è consenso): l'immagine e il suono degli avvii F (2, 3, 6), della prova di scrittura (7, 8) e degli eventuali facoltativi erano come al solito?** Se qualcosa era diverso è uno STOP con un risultato (vedi sopra).

**Poi io lancio sul PC** (non serve che tu faccia niente):
```sh
python3 -I -B releases/R0543_Cores_Default_Flip/tests/host/default_flip_rule.py benchmark logs/r0543_{1_s_sota,2_f_sota,3_f_capricorn,4_s_capricorn,5_s_wb13,6_f_wb13}.log /home/francesco/projects/Aminds/build-r0543-f-sota/bench_images_r0543.txt
bash releases/R0543_Cores_Default_Flip/tests/host/default_flip_rule_2.sh benchmark logs/r0543_{1_s_sota,2_f_sota,3_f_capricorn,4_s_capricorn,5_s_wb13,6_f_wb13}.log
python3 -I -B releases/R0531_Lost_Sector/tests/host/adf_tools.py walk ~/Amiga_Floppy/card_r0543_1.adf     # e _2, poi: default_flip_rule.py w <cat7> <cat8> <walk1> <walk2> [sha]
python3 -I -B releases/R0543_Cores_Default_Flip/tests/host/default_flip_rule.py o logs/r0543_9_o_bubble.log logs/r0543_10_o_monkisla.log
```
Sono due letture indipendenti (Python, e Perl con `Math::BigRat`) che devono dare lo stesso verdetto; poi ne leggo i numeri insieme a te.

**Durata:** circa 45 minuti in tutto (sei avvii da 3,5–4,5 minuti, due della prova di scrittura da 4–5 e 1 minuto, due facoltativi da 1 minuto, più i cambi di scheda).

## 000000000000000000. R0542: la nuova coppia W della seduta (b) — due avvii, immagine W nuova (quando vuoi, circa 15 minuti) — 2026-10-13

**FATTA il 2026-10-13:** le due catture (`r0542_w2_1.log`, `r0542_w2_2.log`) hanno il banner giusto (`cores-fw=on cores-depth=32`, identità `869a9fe7…`) e passano il controllo di grammatica. **`PASS over 3141` e `PASS over 3146` campi, `BF` tutti uguali (3.141 e 3.146), EXIT 0.** Per la prima volta la scheda ha eseguito l'attesa a coda piena: **circa 69.000 volte per avvio (69.114 e 69.061), circa 138.000 in tutto, con lo stesso risultato dell'host, bit per bit**; nessun `FATAL`, nessun `WARNING`. `fqw` 69.114 / 69.061, `ww` 3.004, `wws` 3.002 / 3.004, `fqt` 280.414.212 / 280.936.106 (registrati, non giudicati: circa 75 µs per attesa). La coppia è valida (`fqw > 0` e `wws > 0`). Firmware, parole tue: «Completata la seconda seduta con il kernel W. Ho usato picom e sempre lo stesso firmware.» (V5 regge.) Lettura: `docs/gate4_board_sittings.md` in `releases/R0542_Denise_Core1_Board/`.

**SEDUTA IN ATTESA.** Sostituisce gli avvii 3 e 4 della sezione (b) qui sotto; gli avvii 1 e 2 (H) di quella sezione sono fatti e restano validi.

**Che cosa e perché.** Il 2026-10-12 la coppia W (avvii 3bis e 4) è risultata **INVALID**: il core 0 aspettava il core 1 a fine quadro (`wws` > 0), ma non ha **mai** aspettato a coda piena (`fqw` = 0). Non era un difetto della scheda: con una coda di 256 righe, su questo titolo la coda non può riempirsi, qualunque cosa faccia il core 1 (il passo più lungo di *State of the Art* chiude 199 righe). Hai deciso (D3 b) un'immagine W nuova e hai ratificato l'emendamento A1 («R0542 A1: A1-Q1 sì a tutti i gruppi; A1-Q2 a; A1-Q4 a.»). La nuova W fa due cose in più, **solo lei**: usa **32** posti della coda invece di 256, e quando vede la coda crescere **trattiene il core 1** finché la coda è piena (oppure finché il core 0 smette di pubblicare per 200 µs, o al massimo 5 ms). Così il core 0 deve finalmente aspettare a coda piena. Le immagini H, C e K e la profondità 256 che hai ratificato non cambiano (l'ho verificato byte per byte). Servono **due avvii a freddo della nuova W**; il verdetto lo calcolano due script con la regola ratificata (sotto), usando anche i tuoi avvii H 1 e 2 del 2026-10-12.

**L'immagine è pronta.** L'ho costruita io il 2026-10-13 con lo script del Gate 3 (`releases/R0542_Denise_Core1_Board/tests/target/build_bench_images.sh 869a9fe7 /home/francesco/projects/Aminds --w2`) da un clone pulito del commit `869a9fe7d276` del ramo `r0542-a1`, con tutti gli avvisi trattati come errori. Lo script ha superato tutti i suoi controlli: le parole del banner (`smp-cores=on cores-fw=on cores-depth=32`), l'identità di build uguale al commit e senza `-dirty`, il controllo W1-W9 del codice del core 1 (18 mutanti presi) e il controllo "nessun `wfe` sul percorso del core 0" (16 mutanti presi). Nella stessa sede ho messo gli strumenti di confronto **di questa immagine** (`build-r0542-w2-cmp/`): servono a me dopo la seduta. **Le vecchie directory (`build-r0542-w-sota` e le altre) non vanno usate e non le ho toccate.** Il file `config.txt` sulla scheda resta com'è.

| avvio | immagine | kernel da copiare come `kernel8.img` | byte | sha256 | disco in `/aminds/disks/` | cattura | fermati a |
|---|---|---|---|---|---|---|---|
| **W2-1** | **W nuova** | `/home/francesco/projects/Aminds/build-r0542-w2-sota/kernel8.img` | 942 080 | `20e95de417a44d2c…` | `State of the Art (Spaceballs).adf` | `r0542_w2_1.log` | **3.100 righe `[BH]`** (o 205 s) |
| **W2-2** | **W nuova** | lo stesso | 942 080 | `20e95de417a44d2c…` | lo stesso | `r0542_w2_2.log` | **3.100 righe `[BH]`** (o 205 s) |

Lo sha256 completo: `20e95de417a44d2cfdc517ac2f11b954ccab9f19a67bb424ec74416c60f80eac` (anche in `/home/francesco/projects/Aminds/build-r0542-w2-sota/bench_images_r0542_w2.txt`). Prima di copiare il kernel, se vuoi, controlla le prime cifre con `sha256sum <file>`. **Attenzione:** il nome dentro l'immagine è ancora `r0542-bench-w`, come la vecchia; si riconosce dal banner, che ora contiene **`cores-depth=32`**: se nella prima riga della cattura (`=== Aminds IMAGE: r0542-bench-w [...]`) non c'è `cores-depth=32`, hai copiato il kernel vecchio: fermati e dimmelo (gli script rifiutano comunque una cattura senza quella parola, come «an old W image»).

**Una previsione, scritta prima della seduta** (ADR-0081 A1 D22.2): su **entrambi** gli avvii mi aspetto `fqw` > 0 (fra le migliaia e le decine di migliaia) e `wws` > 0 (vicino a `ww`), `fqt` diverso da zero, e le righe `[BH]` uguali a quelle dei tuoi avvii H. Se `fqw` restasse 0, vorrebbe dire che sulla scheda il core 0 è più lento, rispetto al core 1, di quanto la trattenuta tollera (lo dice l'emendamento, Context 4): la coppia sarebbe di nuovo INVALID e te lo porterei così com'è. È solo una previsione: il verdetto lo dà la regola.

**Collegamenti e alimentazione** (come il 2026-10-12):
- Filo RX dell'adattatore sul Pi GPIO14 (pin 8). **Masse comuni:** Pi pin 6 e massa dell'adattatore.
- Il Pi dal suo alimentatore; HDMI collegato come sempre.
- **Non toccare niente durante le prove.** Il Pico, la tastiera, il mouse e il joystick non servono: se sono collegati, nessun tasto, niente mouse, niente joystick.

**La scheda SD:**
- In `/aminds/disks/` deve esserci **solo** `State of the Art (Spaceballs).adf`, con esattamente questo nome, per tutti e due gli avvii. Gli altri dischi nella cartella `parcheggio`.
- Il firmware è quello delle ultime sedute: nessun `armstub*.bin`, `start4.elf` del 18/06/2026. **Se l'hai aggiornato, dimmelo prima.** Dopo ti chiederò di confermarlo.

**Quando fermarsi.** Come nella (b): **non** si guarda il `t=`, si contano le righe `[BH]` della cattura. In un secondo terminale:

```sh
watch -n 5 "grep -ac '^\[BH\]' /home/francesco/projects/Aminds/logs/r0542_w2_1.log"
```

(per il secondo avvio il nome diventa `r0542_w2_2.log`). **Fermati appena il numero arriva ad almeno 3.100.** Limite di tempo: **mai più di 205 secondi dall'accensione** (cronometro fatto partire quando ridai corrente). Mi aspetto 3.100 righe in circa 77–79 secondi di quadri più l'avvio (la vecchia W andava a 24,9 ms per quadro, la trattenuta aggiunge circa mezzo millisecondo): ben prima di 205 secondi. Se a 205 secondi le righe sono meno di 3.100, fermati lo stesso e dimmelo: con meno di 3.000 quadri l'avvio non passa.

**La cattura, ogni volta con il nome della tabella.** Aprila prima di accendere e chiudila dopo lo spegnimento. Va bene in tutti e due i modi:

```sh
stty -F /dev/ttyUSB0 115200 raw -echo
cat /dev/ttyUSB0 | tee /home/francesco/projects/Aminds/logs/r0542_w2_1.log
```

oppure **picocom, esattamente come l'hai usato il 2026-10-12** (115200 baud, `/dev/ttyUSB0`), salvando la cattura con il nome della tabella: per la tua decisione D1 («R0542 seduta b: D1 a») le righe di picocom stesso, all'inizio e alla fine, le tolgono gli strumenti; non serve fare niente a mano.

**Per ogni avvio:**
1. Con la scheda sul PC, controlla che in `/aminds/disks/` ci sia solo il disco della tabella e copia il kernel **nuovo** come `kernel8.img`.
2. Apri la cattura (con il nome dell'avvio) e il conteggio `watch` nel secondo terminale.
3. **Avvio a freddo:** stacca l'alimentatore, aspetta 5 secondi, riattaccalo, e fai partire il cronometro.
4. La demo parte da sola. **Non toccare niente.** (Lo schermo non si giudica, ma se vedi qualcosa di strano dimmelo.)
5. Quando il conteggio arriva ad almeno **3.100** (o a 205 secondi, se viene prima), stacca l'alimentatore e chiudi la cattura (Ctrl-C, o l'uscita di picocom come il 2026-10-12), poi il `watch`.

**Cosa è normale.** Come il 2026-10-12: una riga `[SMP] cores 1-3 arrived 3/3 … core0-fp=ok …`, poi righe `[BH]` e `[BF]` (due per quadro), e ogni 5 secondi una riga di stato che finisce con ` cores: kind=w fqw=… ww=… wws=… …`. **La differenza attesa:** ora il numero dopo `fqw=` dovrebbe crescere (il 2026-10-12 restava 0). A `t=60s` il pezzo ` cores: …` finisce su una riga da solo dopo il blocco `[R0454 KS] D8 …`: è normale.

**Che cosa ferma la seduta — fermati e dimmelo, non ripetere l'avvio.** La macchina è deterministica: una ripetizione nasconderebbe la prova. Sono un fermati-e-dimmelo: una riga che comincia con `FATAL`, un `WARNING`, un `[FAIL]`, un blocco (le righe `[BH]` smettono di crescere), una cattura vuota o che finisce dopo `[BOOT] 3`, la mancanza della riga `[SMP] cores 1-3 arrived 3/3 … core0-fp=ok …`, un banner senza `cores-depth=32`. **Una riga `FATAL cores-stall wait=fq …` sarebbe la prima volta in assoluto che l'attesa a coda piena gira sulla scheda e si blocca:** è la cosa più importante che la seduta possa trovare; la porto a te con la cattura (la regola R-Q3-RETURN, ratificata) e con l'analisi di chi l'ha causata, l'attesa o la trattenuta (l'emendamento dice che anche questo fa parte della scoperta), e mi fermo lì.

**Che cosa si ripete — solo su mia indicazione, dopo aver letto le catture, e se lo decidi tu:** una cattura danneggiata (un byte perso, un'interruzione), il disco o il kernel sbagliati. Una cattura danneggiata non si aggiusta a mano: si ripete l'avvio. Una riga tagliata dallo spegnimento alla fine **non** è un danno (la tua regola «R0542 riga tagliata: a.»). **Una coppia W con `fqw` = 0 o `wws` = 0 è INVALID, non un errore tuo:** la riporto così com'è e decidi tu.

**Gli avvii H del 2026-10-12 restano.** Gli avvii 1 e 2 (`logs/r0542_1_h.log`, `logs/r0542_2_h.log`) sono validi (`PASS over 3155` e `3168` quadri, con D1) e **non si rifanno**. I vecchi avvii W (`r0542_3_w.log`, danneggiato; `r0542_3bis_w.log`; `r0542_4_w.log`) sono **ritirati** e restano solo come documentazione: gli script ora li rifiutano («an old W image»).

**La regola che decide, esattamente come l'hai ratificata** (ADR-0080 D14, ripresa senza cambiamenti da ADR-0081 D14; la tua «A-Q3 c» del 2026-10-12; l'emendamento A1 non cambia la regola, A1 D22.1):

> *"Sitting (b): the hash image, State of the Art, two cold boots to at least 3,000 fields; PASS iff `board_compare.sh` prints `PASS over n fields` with n >= 3,000 on each, the two boots' `[BH]` lines are identical over the common prefix, no `FATAL` or `WARNING`, and every `[BF]` equals the host's frame hash; plus a forced-wait pair of boots (a fixed-LFSR delay before each replay, uniform in [0, 2^17) cycles, so that core 1 is the slower side and `fq` and `ww` run thousands of times) that must show the same stream and `fqw` > 0 and `ww` > 0 (a pair that never waited is INVALID, not a pass)."*
>
> **A-Q3 = (c):** la coppia W è valida solo se, nell'ultima riga di stato valida di **ciascun** avvio W, `fqw` > 0 **e** `wws` > 0. "Ogni `[BF]`" si legge come ogni `[BF]` che lo script dell'host determina (A-Q1 (lxxvi)).
>
> **A1 D22.1 (ratificato il 2026-10-12):** *"The rule is not changed: the pair is valid only if the last valid status line of each W boot shows `fqw > 0` and `wws > 0`; the stream equals boots 1-2's over the common prefix; `n >= 3,000` on each of boots 1-4 (as `cores_sitting_rule.py b` implements it and ADR-0081 D14.6 applies it); no `FATAL` or `WARNING`; every `[BF]` the host script determines equal. A pair for which either counter is 0 is INVALID, not a pass."* **A1 D21.2:** gli script richiedono ` cores-depth=32` nel banner di un avvio W e rifiutano una cattura W senza (una vecchia immagine W).

In parole semplici: ciascuno dei due nuovi avvii deve dare `PASS` su almeno 3.000 quadri nel confronto con l'host, con tutte le righe `[BF]` uguali; le loro righe `[BH]` devono essere identiche a quelle dei tuoi avvii H 1 e 2 fin dove arrivano tutte; nessun `FATAL` né `WARNING`; e in entrambi il core 0 deve aver aspettato davvero **a coda piena** (`fqw` > 0) **e a fine quadro** (`wws` > 0). Se tutto vale, la seduta (b) è **PASS** nel suo insieme (H 1-2 più la nuova coppia W). Se il confronto trova una differenza: **FAIL**. Se uno dei due contatori è 0: **INVALID**.

**Riga tagliata e picocom:** come nella (b) qui sotto («R0542 riga tagliata: a.» e «D1 a»): un'ultima riga incompleta per lo spegnimento si mette da parte e lo si scrive; le righe di picocom stesso all'inizio e alla fine non sono output della scheda.

**Dopo:** rimetti i tuoi dischi dalla cartella `parcheggio`. Dimmi:
- che le due catture sono in `logs/` (`r0542_w2_1.log`, `r0542_w2_2.log`);
- se hai cambiato qualcosa sulla scheda o nel firmware, e **conferma il firmware** (`start4.elf` del 18/06/2026, nessun `armstub*.bin`) con parole tue: le riporto così come sono;
- se hai usato `cat | tee` o picocom;
- se vuoi (non si giudica): se lo schermo o l'audio ti sono sembrati diversi dal solito.

Poi la sessione, sull'host: per ciascuna **nuova** cattura `REFEXPORT_NEW=build-r0542-w2-cmp/refexport_new ORACLE=build-r0542-w2-cmp/oracle bash tools/board_compare_exit.sh <cattura> <ROM> "<il disco>" > <risultato>` (gli strumenti della **nuova** immagine: la sua identità è `869a9fe7…`, e `board_compare.sh` rifiuta un'identità diversa — l'ho provato: con questi strumenti la vecchia cattura `r0542_3bis_w.log` viene rifiutata); per gli avvii H valgono i risultati del 2026-10-12 fatti con `build-r0542-cmp/` (identità `63fee210…`: due coppie di strumenti, una per identità, come dice A1 D22.6); `bash tests/check_cores_log_grammar.sh <cattura>`; poi `python3 -I -B releases/R0542_Denise_Core1_Board/tests/host/cores_sitting_rule.py b logs/r0542_1_h.log logs/r0542_2_h.log logs/r0542_w2_1.log logs/r0542_w2_2.log <i quattro risultati>` e il secondo lettore `cores_sitting_rule_b2.sh` con gli stessi argomenti, che devono dare lo stesso verdetto. Il ROM e il disco si leggono dove sono, mai copiati. Ti porto il verdetto (`PASS`, `FAIL`, `INVALID` o `DAMAGED`), le righe `PASS over …` e `BF: …` dei due nuovi avvii, e per ciascuno `fqw`, `ww`, `wws`, `fqt` e `fqt / fqw` (registrati, non giudicati). **La sessione si ferma a questo foglio.**

## 00000000000000000. R0542: Denise sul core 1, la seduta (b) — la scheda contro l'host, con il core 1 al lavoro (quando vuoi, circa 25 minuti) — 2026-10-12

**FATTA (2026-10-12 gli avvii H, 2026-10-13 la coppia W nuova): SEDUTA (b) PASS**, letta dai due lettori (`cores_sitting_rule.py b` e `cores_sitting_rule_b2.sh`). H1 e H2: `PASS over 3155` e `3168` campi, `BF` tutti uguali; W nuova: 3141 e 3146; le righe `[BH]` sono identiche in tutti e quattro gli avvii sui prefissi comuni. Tutte le catture finiscono con una riga tagliata dallo spegnimento («R0542 riga tagliata: a.»), messa da parte. I quattro avvii della prima coppia W (vecchia immagine) non contano. Firmware: «Firmware R0542 b: lo stesso».

> **2026-10-13:** gli avvii 1 e 2 (H) di questa sezione sono fatti e validi (D1 a). Gli avvii 3 e 4 (W) sono **sostituiti** dalla sezione 000000000000000000 qui sopra (la nuova immagine W, emendamento A1); le righe che seguono, sugli avvii 3 e 4 e sulla vecchia immagine W, restano come erano e non vanno più usate.

**Che cosa e perché.** Da oggi, nelle immagini di questa seduta, il disegno dello schermo (Denise) non lo fa più il core 0: lo fa il **core 1**, in parallelo. Questa è la prima volta che il core 1 esegue codice C sulla scheda. La seduta (b) serve a una cosa sola: **dimostrare che la scheda, così, calcola esattamente quello che calcola l'host**, riga per riga e quadro per quadro. Quattro avvii a freddo con *State of the Art*: due con l'immagine **H** (quella normale con l'hash) e due con l'immagine **W** (la stessa, ma il core 1 viene rallentato apposta prima di ogni riga, così il core 0 è costretto ad aspettarlo: è la prova che le attese funzionano anche sulla scheda). Il verdetto non lo do io a mano: lo calcola uno script con la regola ratificata da te (sotto, parola per parola), e un secondo lettore indipendente lo ripete.

**Le immagini sono pronte.** Le ho costruite io il 2026-10-12 con lo script del Gate 3 (`releases/R0542_Denise_Core1_Board/tests/target/build_bench_images.sh 63fee210`) da un clone pulito del commit `63fee210f2e0` del ramo `r0542-gate3`. Lo script ha superato tutti i suoi controlli: le parole del banner giuste per ogni immagine, l'identità di build uguale al commit e senza `-dirty`, e il controllo W1-W9 del codice che gira sul core 1 (con tutti i suoi mutanti presi). Nella stessa directory ho messo anche gli strumenti di confronto costruiti dallo stesso commit (`build-r0542-cmp/`): servono a me dopo la seduta. Prima di copiare un kernel, se vuoi, controlla le prime cifre dello sha256 con `sha256sum <file>`. **Il file `config.txt` sulla scheda resta com'è** per tutti e quattro gli avvii.

| avvio | immagine | kernel da copiare come `kernel8.img` | byte | sha256 | disco in `/aminds/disks/` | cattura | fermati a |
|---|---|---|---|---|---|---|---|
| **1** | **H** | `/home/francesco/projects/Aminds/build-r0542-h-sota/kernel8.img` | 941 944 | `7e5dd3c18a148bd1…` | `State of the Art (Spaceballs).adf` | `r0542_1_h.log` | **3.100 righe `[BH]`** |
| **2** | **H** | lo stesso | 941 944 | `7e5dd3c18a148bd1…` | lo stesso | `r0542_2_h.log` | **3.100 righe `[BH]`** |
| **3** | **W** | `/home/francesco/projects/Aminds/build-r0542-w-sota/kernel8.img` | 941 956 | `3f900ced735e1b6a…` | lo stesso | `r0542_3_w.log` | **3.100 righe `[BH]`** |
| **4** | **W** | lo stesso | 941 956 | `3f900ced735e1b6a…` | lo stesso | `r0542_4_w.log` | **3.100 righe `[BH]`** |

L'ordine è **H H W W**: va rispettato. Gli sha256 completi: H `7e5dd3c18a148bd1e7244f1df3fb0937f3b1360c612c5f5bda6651e6438ba2af`, W `3f900ced735e1b6ad494981699b2f8aa617f05df1cab8e6f5d89351eaf0b7931` (anche in `/home/francesco/projects/Aminds/build-r0542-cmp/bench_images_r0542.txt`). C'è anche una terza immagine, **C** (`build-r0542-c-sota/`, `r0542-bench-c`): **non va usata in questa seduta**, l'ho costruita solo per controllarne il codice.

**Collegamenti e alimentazione:**
- Filo RX dell'adattatore sul Pi GPIO14 (pin 8). **Masse comuni:** Pi pin 6 e massa dell'adattatore.
- Il Pi dal suo alimentatore; HDMI collegato come sempre.
- **Non toccare niente durante le prove.** Il Pico, la tastiera, il mouse e il joystick non servono: se sono collegati, nessun tasto, niente mouse, niente joystick.

**La scheda SD:**
- In `/aminds/disks/` deve esserci **solo** `State of the Art (Spaceballs).adf`, con esattamente questo nome, per tutti e quattro gli avvii. Gli altri dischi vanno nella cartella `parcheggio`, come nelle ultime sedute.
- Il firmware è come nelle ultime sedute: nessun `armstub*.bin`, `start4.elf` del 18/06/2026. **Se l'hai aggiornato, dimmelo prima.** Nella risposta ti chiederò di confermarlo di nuovo.

**Quando fermarsi, e quale orologio guardare.** Questa volta **non** si guarda il `t=` della riga di stato: si contano le righe `[BH]` della cattura (una per quadro). Mentre la cattura gira, in un secondo terminale:

```sh
watch -n 5 "grep -ac '^\[BH\]' /home/francesco/projects/Aminds/logs/r0542_1_h.log"
```

(per gli avvii 2, 3 e 4 il nome diventa `r0542_2_h.log`, `r0542_3_w.log`, `r0542_4_w.log`). **Fermati appena il numero arriva ad almeno 3.100.** C'è anche un limite di tempo: **mai più di 205 secondi dall'accensione** (guarda un cronometro, per esempio quello del telefono, fatto partire quando ridai corrente). Mi aspetto che 3.100 righe arrivino molto prima, in circa un minuto e mezzo su H e un po' di più su W, ma è una stima: questa immagine sulla scheda non l'ha mai fatta girare nessuno. Se a 205 secondi le righe sono meno di 3.100, fermati lo stesso e dimmelo: con meno di 3.000 quadri l'avvio non passa, per la regola che hai ratificato.

**La cattura, ogni volta con il nome della tabella.** Aprila prima di accendere e chiudila dopo lo spegnimento:

```sh
stty -F /dev/ttyUSB0 115200 raw -echo
cat /dev/ttyUSB0 | tee /home/francesco/projects/Aminds/logs/r0542_1_h.log
```

**Per ogni avvio:**
1. Con la scheda sul PC, controlla che in `/aminds/disks/` ci sia solo il disco della tabella e copia il kernel giusto come `kernel8.img`.
2. Apri la cattura (il comando sopra, con il nome dell'avvio) e il conteggio `watch` nel secondo terminale.
3. **Avvio a freddo:** stacca l'alimentatore, aspetta 5 secondi, riattaccalo, e fai partire il cronometro.
4. La demo parte da sola. **Non toccare niente.** Lo schermo mostra la demo come al solito (queste immagini disegnano: l'immagine non si giudica, ma se vedi qualcosa di strano dimmelo).
5. Quando il conteggio arriva ad almeno **3.100** (o a 205 secondi, se viene prima), stacca l'alimentatore e chiudi la cattura (Ctrl-C), poi chiudi il `watch`.

**Cosa è normale.** All'inizio, come a R0539, una sola riga `[SMP] cores 1-3 arrived 3/3 … core0-fp=ok …`. Poi tante righe `[BH]` e `[BF]` (due per quadro) e, ogni 5 secondi, una riga di stato che **finisce** con un pezzo nuovo: ` cores: kind=h …` sulle H, ` cores: kind=w …` sulle W. È giusto così.

**Se qualcosa non va, fermati e dimmelo — non ripetere l'avvio.** La macchina è deterministica: una ripetizione nasconderebbe la prova. Sono un **fermati-e-dimmelo**: una riga che comincia con `FATAL`, un `WARNING`, un `[FAIL]`, un blocco (le righe `[BH]` smettono di crescere), una cattura vuota o che finisce dopo `[BOOT] 3`, la mancanza della riga `[SMP] cores 1-3 arrived 3/3 … core0-fp=ok …`. Una riga `FATAL cores-stall …` in particolare è la cosa più importante che la seduta possa trovare: se compare, la domanda Q3 di R0540 torna a te (la regola R-Q3-RETURN, ratificata), e io mi fermo lì.
Si ripete **solo** su mia indicazione, dopo aver letto le catture: una cattura danneggiata (un byte perso, un'interruzione), il disco o il kernel sbagliati. Una cattura danneggiata non si aggiusta a mano: si ripete l'avvio. **Una coppia W che non ha mai aspettato è "INVALID"**: non è un errore tuo né della scheda, la riporto così com'è e decidi tu se ripetere.

**La regola che decide, esattamente come l'hai ratificata** (ADR-0080 D14, ripresa senza cambiamenti da ADR-0081 D14; la tua risposta "A-Q3 c" del 2026-10-12 decide come si legge "`ww` > 0"):

> *"Sitting (b): the hash image, State of the Art, two cold boots to at least 3,000 fields; PASS iff `board_compare.sh` prints `PASS over n fields` with n >= 3,000 on each, the two boots' `[BH]` lines are identical over the common prefix, no `FATAL` or `WARNING`, and every `[BF]` equals the host's frame hash; plus a forced-wait pair of boots (a fixed-LFSR delay before each replay, uniform in [0, 2^17) cycles, so that core 1 is the slower side and `fq` and `ww` run thousands of times) that must show the same stream and `fqw` > 0 and `ww` > 0 (a pair that never waited is INVALID, not a pass)."*
>
> **A-Q3 = (c):** la coppia W è valida solo se, nell'ultima riga di stato valida di **ciascun** avvio W, `fqw` > 0 **e** `wws` > 0 (`wws` conta le attese di fine quadro che hanno davvero aspettato). "Ogni `[BF]`" si legge come ogni `[BF]` che lo script dell'host determina (quelle prima dell'ultima riga `[BH]` valida), come hai ratificato con A-Q1 (lxxvi); quelle dopo si contano e si riportano.

In parole semplici: su ciascuno dei quattro avvii il confronto con l'host deve dire `PASS` su almeno 3.000 quadri, con tutte le righe `[BF]` uguali; le righe `[BH]` dei quattro avvii devono essere identiche fin dove arrivano tutte; nessun `FATAL` né `WARNING`; e sulle due W il core 0 deve aver aspettato davvero, in entrambi i modi. Se tutto questo vale: **PASS**, e si può fondere sul `main` il permesso "hash con il substrato" (dopo, se e quando decidi tu). Se il confronto trova una differenza: **FAIL**, il permesso viene tolto di nuovo e non si fonde niente.

**Riga tagliata (tua decisione del 2026-10-12, "R0542 riga tagliata: a."):** se una cattura finisce con una riga incompleta, senza a capo, la considero il taglio dello spegnimento: la metto da parte e lo scrivo ("cut tail (power-off), not compared"), e confronto tutte le righe prima; se coprono almeno 3.000 quadri e sono tutte uguali, l'avvio passa, mentre ogni altro difetto resta "danneggiato" come prima.

**Dopo:** rimetti i tuoi dischi dalla cartella `parcheggio`. Dimmi:
- che le quattro catture sono in `logs/`;
- se hai cambiato qualcosa sulla scheda o nel firmware, e **conferma il firmware** (`start4.elf` del 18/06/2026, nessun `armstub*.bin`), con parole tue: le riporto così come sono;
- se vuoi (non si giudica): se lo schermo o l'audio ti sono sembrati diversi dal solito.

Poi la sessione, sull'host, per ciascuna cattura esegue `REFEXPORT_NEW=build-r0542-cmp/refexport_new ORACLE=build-r0542-cmp/oracle bash tools/board_compare_exit.sh <cattura> <ROM> "<il disco>" > <risultato>` (la riga `EXIT n` la scrive lo script, non io a mano: è esattamente ciò che i due lettori leggono) (il ROM e il disco letti dove sono, mai copiati) e `bash tests/check_cores_log_grammar.sh <cattura>`, poi `python3 -I -B releases/R0542_Denise_Core1_Board/tests/host/cores_sitting_rule.py b <le quattro catture> <i quattro risultati>` e il secondo lettore `cores_sitting_rule_b2.sh` con gli stessi argomenti, che devono dare lo stesso verdetto. Ti porto il verdetto (`PASS`, `FAIL`, `INVALID` o `DAMAGED`), le quattro righe `PASS over …` e `BF: …` e, per le W, i numeri `fqw`, `ww`, `wws`. **D1 (2026-10-12, «R0542 seduta b: D1 a»):** il testo di picocom stesso (le 26 righe d'intestazione all'inizio e le righe «Terminating…», «Skipping tty reset…», «Thanks for using picocom» alla fine) non è output della scheda: gli strumenti lo tolgono, solo se identico e solo all'inizio e alla fine del file, e dicono «picocom header/trailer removed (not board output)»; poi vale la regola della riga tagliata come prima. Il nuovo paio W (D3 b) verrà con un foglio suo; la seduta (c) viene dopo, solo se la (b) dà PASS.

## 00000000000000000-c. R0542: Denise sul core 1, la seduta (c) — il campanello d'allarme, immagine K (circa 30 minuti) — 2026-10-12

**FATTA il 2026-10-12: SEDUTA (c) PASS** (letta dai due lettori). Le otto finestre di *Capricorn One* t=185–200 (due avvii) sono valide, **`T_P` da 77.609 a 80.625 cicli, tutte sotto 96.450**, `throttled=0`; la previsione era 76–81 k più 1–3 k. Nella stessa immagine il serial vale circa 127.300: spostare Denise sul core 1 fa risparmiare al core 0 circa il 37 % della riga. La sonda del core 1 (`k1`) è ok in tutti gli avvii; la replica peggiore dura 0,053 ms e 0,052 ms su *Capricorn One*, 0,077 ms su *State of the Art* (limite 1 ms). **Il campanello (R-GNG-TRIPWIRE) è rispettato e chiuso.** Nota: due avvii di *Capricorn One* sono andati oltre t=205 (fino a 220 e 210), catture integre; registrato, non giudicato. Firmware: «Il fiemware è sempre lo stesso».

> **Il 2026-10-12 Francesco ha autorizzato, con le parole «R0542: seduta c prima della b: sì.», che questa seduta (c) si faccia PRIMA che la (b) dia `PASS`** (eccezione registrata all'ordine S-1: i boot H e il boot 3bis hanno già mostrato la scheda calcolare esattamente come l'host; alla (b) manca solo la prova dell'attesa a coda piena, che con questi titoli non scatta). Le righe che seguono, scritte prima di questa autorizzazione, restano come erano.
>
> **ATTENZIONE: DA FARE SOLO DOPO CHE LA SEDUTA (b), QUI SOPRA, HA DATO `PASS`.** Prima la (b), poi io leggo le catture e ti porto il verdetto; solo se è `PASS` si fa questa. **Se la (b) dà `FAIL`, `INVALID` o `DAMAGED`, questa seduta NON si fa** (si torna prima alla (b)). Questo foglio è scritto adesso (Gate 3, parte B, 2026-10-12) perché sia pronto; stasera la seduta in attesa resta la (b).

**Che cosa e perché.** È la seduta che decide il milestone: il **campanello d'allarme** (la regola che hai ratificato con ADR-0077 D4 e ADR-0079 D5.4). Nell'immagine **K** il lavoro di Denise passa, quadro per quadro, dal core 0 al core 1 e ritorno, secondo una tabella fissa (`SSPSSPSSPSSPPPPP`: **S** = Denise sul core 0 come oggi, **P** = Denise sul core 1). L'immagine misura, nella fase più pesante di *Capricorn One* (le finestre `t=185`, `190`, `195`, `200`), quanti cicli costa al core 0 ogni riga di schermo quando Denise è sul core 1: è il numero `T` dei quadri P. **Il limite è `T` <= 96.450 cicli** (cioè `ratio` 100: il tempo reale). Ogni 5 secondi, dopo la solita riga di stato, l'immagine stampa tre righe nuove `[CK]` con i suoi contatori; il verdetto lo calcola uno script con la regola ratificata da te (sotto, parola per parola), e un secondo lettore indipendente lo ripete. **È anche la prima volta che il core 1 programma il suo contatore di prestazioni (la PMU)**: se non risponde, lo script lo scrive come "void"; non è un errore della seduta e non cambia il verdetto.

**Le immagini sono pronte.** Le ho costruite io il 2026-10-12 con lo script del Gate 3 (`releases/R0542_Denise_Core1_Board/tests/target/build_bench_images.sh 6a8142b3 /home/francesco/projects/Aminds --k`) da un clone pulito del commit `6a8142b380a3` del ramo `r0542-partb`. Lo script ha superato tutti i suoi controlli: le parole del banner giuste (`smp-cores=on cores-k=on`, il disco giusto), il controllo W1-W9 del codice che gira sul core 1 (con tutti i suoi 19 mutanti presi) e il controllo della struttura (nessun `wfe`/`wfi` sul percorso del core 0, con tutti i suoi 16 mutanti presi). Sono due kernel con lo stesso nome `r0542-bench-k`: cambia solo il disco scritto dentro. Prima di copiare un kernel, se vuoi, controlla le prime cifre dello sha256 con `sha256sum <file>`. **Il file `config.txt` sulla scheda resta com'è** per tutti e tre gli avvii.

| avvio | immagine | kernel da copiare come `kernel8.img` | byte | sha256 | disco in `/aminds/disks/` | cattura | fermati a |
|---|---|---|---|---|---|---|---|
| **1** | **K** | `/home/francesco/projects/Aminds/build-r0542-k-capricorn/kernel8.img` | 936 556 | `a9380091709a10f1…` | `Capricorn One (Cydonia).adf` | `r0542_c1_k.log` | **`t=205s`** |
| **2** | **K** | lo stesso | 936 556 | `a9380091709a10f1…` | lo stesso | `r0542_c2_k.log` | **`t=205s`** |
| **3** | **K** | `/home/francesco/projects/Aminds/build-r0542-k-sota/kernel8.img` | 936 564 | `3d879a1a933e8161…` | `State of the Art (Spaceballs).adf` | `r0542_c3_k.log` | **`t=180s`** |

L'ordine è **1, 2, 3**: due volte *Capricorn One*, poi una volta *State of the Art*. Gli sha256 completi: Capricorn One `a9380091709a10f1b5e4415c63e62efa771cbbb308aeb0068049653ce12f26ae`, State of the Art `3d879a1a933e81613082e0f67a178d17288060717ac84444119b9c1472034768` (anche in `/home/francesco/projects/Aminds/build-r0542-k-capricorn/bench_images_r0542_k.txt`). Le immagini H, W e C della seduta (b) **non** vanno usate qui.

**Una previsione, scritta prima della seduta** (come chiede la regola, ADR-0079 D5.4): mi aspetto `T` dei quadri P intorno a **76.000–81.000 cicli, più 1.000–3.000** per il costo di avere Denise sull'altro core. **Sopra circa 90.000** sarebbe il primo segno di un costo che il modello non prevedeva. **Il limite è 96.450.** È solo una previsione: il verdetto lo dà la regola, non questo numero.

**Collegamenti e alimentazione:**
- Filo RX dell'adattatore sul Pi GPIO14 (pin 8). **Masse comuni:** Pi pin 6 e massa dell'adattatore.
- Il Pi dal suo alimentatore; HDMI collegato come sempre.
- **Non toccare niente durante le prove.** Il Pico, la tastiera, il mouse e il joystick non servono: se sono collegati, nessun tasto, niente mouse, niente joystick. (Un tasto o un cambio disco stampano righe che falsano la misura.)

**La scheda SD:**
- Per ogni avvio, in `/aminds/disks/` deve esserci **solo il disco di quell'avvio**, con esattamente il nome della tabella: *Capricorn One (Cydonia).adf* per gli avvii 1 e 2, *State of the Art (Spaceballs).adf* per l'avvio 3. Gli altri dischi vanno nella cartella `parcheggio`, come nelle ultime sedute.
- Il firmware è come nelle ultime sedute: nessun `armstub*.bin`, `start4.elf` del 18/06/2026. **Se l'hai aggiornato, dimmelo prima.** Nella risposta ti chiederò di confermarlo di nuovo.

**Quale orologio guardare:** questa volta **sì**, il numero `t=…s` nella riga di stato della console (come a R0540), non l'orologio di casa e non un conteggio di righe. Nella fase pesante di *Capricorn One* la macchina va più lenta del tempo reale, quindi 205 secondi di `t` sono un po' più di 205 secondi veri (circa 4 minuti). **Fermati appena compare la riga con `t=205s`** (avvii 1 e 2) o **`t=180s`** (avvio 3): dopo quella riga ne arrivano altre tre `[CK]`; se riesci, aspetta che escano (un attimo), ma **non andare mai oltre**: niente catture oltre `t=205s` (la regola R-UART-RX-DAMAGE). Se lo spegnimento taglia a metà l'ultima riga, va bene (la tua regola "riga tagliata", sotto).

**La cattura, ogni volta con il nome della tabella.** Aprila prima di accendere e chiudila dopo lo spegnimento:

```sh
stty -F /dev/ttyUSB0 115200 raw -echo
cat /dev/ttyUSB0 | tee /home/francesco/projects/Aminds/logs/r0542_c1_k.log
```

(per gli avvii 2 e 3 il nome diventa `r0542_c2_k.log` e `r0542_c3_k.log`).

**Per ogni avvio:**
1. Con la scheda sul PC, controlla che in `/aminds/disks/` ci sia solo il disco della tabella e copia il kernel giusto come `kernel8.img`.
2. Apri la cattura (il comando sopra, con il nome dell'avvio).
3. **Avvio a freddo:** stacca l'alimentatore, aspetta 5 secondi, riattaccalo.
4. Il titolo parte da solo. **Non toccare niente.** Lo schermo mostra la demo o il gioco come al solito (l'immagine K disegna normalmente; non si giudica, ma se vedi qualcosa di strano dimmelo).
5. Quando la riga di stato mostra **`t=205s`** (avvii 1 e 2) o **`t=180s`** (avvio 3), stacca l'alimentatore e poi chiudi la cattura (Ctrl-C).

**Cosa è normale.** All'inizio, come a R0539, una sola riga `[SMP] cores 1-3 arrived 3/3 … core0-fp=ok …`. Poi, ogni 5 secondi, la riga di stato che **finisce** con un pezzo nuovo, ` cores: kind=k …`, e subito dopo **tre righe `[CK]`**: una che comincia con `[CK] <t> P`, una con `[CK] <t> S` e una con `[CK] <t> 1`. Una sola volta, dopo le righe `[CK]` di `t=200s`, una riga `[CH] 200 P …`. A `t=60s` la riga di stato è seguita dal blocco `[R0454 KS] D8 …` (come sempre) e il pezzo ` cores: kind=k …` finisce su una riga da solo, dopo quel blocco: è normale. Su questa immagine **non** ci sono righe `[BH]` né `[BF]`.

**Se qualcosa non va, fermati e dimmelo — non ripetere l'avvio.** La macchina è deterministica: una ripetizione nasconderebbe la prova. Sono un **fermati-e-dimmelo**: una riga che comincia con `FATAL`, un `WARNING`, un `[FAIL]`, un blocco (il `t=` smette di crescere), una cattura vuota o che finisce dopo `[BOOT] 3`, la mancanza della riga `[SMP] cores 1-3 arrived 3/3 … core0-fp=ok …`, la mancanza delle righe `[CK]` dopo una riga di stato. Una riga **`FATAL cores-stall …`** è la cosa più importante che la seduta possa trovare: se compare, la domanda Q3 di R0540 torna a te (la regola R-Q3-RETURN, ratificata) e io mi fermo lì. (Una riga `FATAL cores-class refused …` o `[R0542 KS] [FAIL] am_machine_cores_start` è invece un fermo dello strumento: anche lì mi fermo e te lo porto.)
Si ripete **solo** su mia indicazione, dopo aver letto le catture, **al massimo una volta** e solo se lo decidi tu: una cattura danneggiata (un byte perso, un'interruzione), il disco o il kernel sbagliati, una cattura che finisce prima di `t=205s` (o `180s`) perché l'hai fermata presto. Una cattura danneggiata non si aggiusta a mano: si ripete l'avvio.

**La regola che decide, esattamente come l'hai ratificata** (ADR-0080 D14, ripresa senza cambiamenti da ADR-0081 D14):

> *"Sitting (c): the tripwire image, Capricorn One to `t` = 205 s on two cold boots (plus State of the Art to 180 s on one); all eight windows `t` = 185-200 valid (`late == fields`, `throttled` = 0 on every status line, at least 80 counted fields of each class, the PMCCNTR/CNTPCT ratio of the P class within 1e-3 of the S class's) and each window's mean of class P's busy `T` at or below 96,450; any window above or invalid returns the milestone to him with the capture."*
>
> **"Counted fields"** si legge come gli intervalli contati (ADR-0081 D10.3, la tua A-Q1 (lxxiii)): su *Capricorn One* è la stessa cosa, un intervallo per quadro. Un intervallo non si conta se contiene una stampa o viene entro i 31 dopo una stampa (la riga di stato e le `[CK]` sono stampe).

In parole semplici: nei due avvii di *Capricorn One*, ciascuna delle otto finestre (`t=185`, `190`, `195`, `200`, due volte) deve essere **valida** (la macchina è rimasta indietro rispetto al tempo reale in tutti i quadri, `late == fields`; la scheda non è andata in protezione termica, `throttled=0x00000000`; almeno 80 intervalli contati di ciascun tipo, P e S; e i due orologi della scheda devono dare lo stesso ritmo nei quadri P e S, entro un millesimo), e in ciascuna la media `T` dei quadri P deve stare **a 96.450 o sotto**. Se tutto questo vale: **PASS** — Denise sul core 1 regge la fase più pesante. Se anche una sola finestra è sopra 96.450, o non è valida: **il milestone torna a te** con le catture e i numeri (ADR-0077 D4); io non propongo rimedi. In tutti e due i casi il codice dell'immagine K si può fondere sul `main` (è la prova), quando e se lo decidi tu (ADR-0081 D15.3); accendere i core per default resta una tua decisione a parte. L'avvio di *State of the Art* si registra e non si giudica.

**Cose che si registrano ma non fermano niente** (le ho dichiarate prima, ADR-0081 D14.5): la replica più lunga del core 1 sopra 1 ms (in quel caso alzo il margine Delta e lo scrivo; non si ripete niente); il 95° percentile di `T` sopra 96.450, o "indeterminato" alla risoluzione della tabella, con la media sotto; `fqw` diverso da zero; `T` dei quadri S lontano più di 7.934 cicli dal valore di R0537; `ee` > 0 in una finestra S; la PMU del core 1 "void"; una lettura dei contatori del core 1 "torn" o "span".

**Riga tagliata (tua decisione del 2026-10-12, "R0542 riga tagliata: a."):** se una cattura finisce con una riga incompleta, senza a capo, la considero il taglio dello spegnimento: la metto da parte e lo scrivo ("cut tail (power-off), not compared"), e leggo tutte le righe prima; ogni altro difetto resta "danneggiato" come prima.

**Dopo:** rimetti i tuoi dischi dalla cartella `parcheggio`. Dimmi:
- che le tre catture sono in `logs/`;
- se hai cambiato qualcosa sulla scheda o nel firmware, e **conferma il firmware** (`start4.elf` del 18/06/2026, nessun `armstub*.bin`), con parole tue: le riporto così come sono;
- se una cattura si è fermata prima di `t=205s` (o `180s`): se l'hai fermata tu o se la scheda si è bloccata (dai log non si può distinguere: un blocco è un fermo, una fermata anticipata si ripete);
- se vuoi (non si giudica): se lo schermo o l'audio ti sono sembrati diversi dal solito.

Poi la sessione, sull'host, per ciascuna cattura esegue `bash tests/check_cores_log_grammar.sh <cattura>`, poi `python3 -I -B releases/R0542_Denise_Core1_Board/tests/host/cores_sitting_rule.py c logs/r0542_c1_k.log logs/r0542_c2_k.log logs/r0542_c3_k.log` e il secondo lettore `bash releases/R0542_Denise_Core1_Board/tests/host/cores_sitting_rule_c2.sh` con gli stessi argomenti, che devono dare lo stesso verdetto. Ti porto il verdetto (`PASS`, `MILESTONE RETURNS TO FRANCESCO`, `DAMAGED` o `STOP`), le otto righe delle finestre con i loro `T`, e le cose registrate. **La sessione si ferma a questo foglio.**

## 0000000000000000. R0540: il Frozen Reference sulla scheda, accanto all'immagine di oggi (quando vuoi, circa 40 minuti) — 2026-10-11

**FATTA il 2026-10-11:** le sei catture sono integre (nessun `WARNING`, nessun `FATAL`, `throttled=0x00000000` e nessun byte perso in tutte) e passano il controllo di grammatica; le tre R (il Reference) non stampano né `[SMP]` né `pmu:` né `smp=`, come deve essere, e le tre F stampano `core0-fp=ok`. Un nome file era sbagliato: la seconda cattura è salvata come `r0540_2_r_sota.log`, ma il suo banner dice `r0540-bench-f`, quindi è l'avvio 2, F, *State of the Art*, come chiedeva il foglio. Ho deciso dal banner, non ho toccato il tuo file, e non cambia niente. **Non si giudica niente:** ecco i numeri. Il Reference sulla scheda va a `ratio` 100 (mediana) su *State of the Art*, 100 su *Workbench 1.3* (sempre al limite del tempo reale, quindi lì non c'è un rapporto di velocità) e **95,75 di media nella fase più pesante di *Capricorn One*** (t=185–200), che per caso coincide con il vecchio 95. L'immagine di oggi (F) va a 82, 93 e 76,50. **Dove entrambe le macchine sono davvero più lente del tempo reale, l'immagine di oggi va a circa 0,80 volte la velocità del Reference** (0,800 su *State of the Art*, su 3 finestre; 0,800 su *Capricorn One*, su 5 finestre). È il numero da tenere presente per Denise sul core 1 (R0541): la soglia del campanello d'allarme è `T <= 96.450`, cioè `ratio` 100, e il Reference stesso, lì, sta a 95,75. Il confronto porta la lotteria del layout (circa 6,3 %, una build per immagine), che non è stata annullata. Chiuse R-GNG-REFSTALE e R-REF-LINE. Non serve ripetere nulla. Il resoconto è in `releases/R0540_Cores_Allocation/docs/gate4_board_sitting.md`. **Il testo che segue è quello scritto prima della seduta, tenuto come storia.**

**Che cosa e perché.** Sei avvii a freddo, tre titoli, due immagini per titolo: **R** è il Frozen Reference (la macchina "congelata" che fa da metro di paragone) e **F** è l'immagine che usiamo oggi. Serve a misurare per la prima volta, sulla scheda, quanto va veloce il Reference: questi numeri diventano il termine di paragone di tutto il milestone. **Non si giudica niente:** non c'è una soglia da superare, si registrano solo i numeri (ADR-0079 D7, ratificato da te il 2026-10-11).

**Le immagini sono pronte.** Le ho costruite io il 2026-10-11 con lo script del Gate 3 (`releases/R0540_Cores_Allocation/tests/target/build_reference_images.sh 90ec97ed`), in sei directory nuove:
- **R** (il Reference) viene dal commit `40be259d` (l'ultimo commit in cui la macchina è identica a quella del Reference) più le due correzioni di `reference/corrections/`. Lo script ha verificato, prima di costruire, che il risultato è identico file per file a `reference/` (`IDENTITY: PASS`).
- **F** (l'immagine di oggi) viene dal commit `90ec97ed` di `main`.

Lo script ha superato tutti i suoi controlli: la prova di identità e i 54 controlli sulle sei immagini. Ho costruito le sei immagini tre volte da zero, e tutte e tre le volte sono uscite identiche byte per byte. Prima di copiare un kernel, se vuoi, controlla le prime cifre dello sha256 con `sha256sum <file>`. **Il file `config.txt` sulla scheda resta com'è per tutti e sei gli avvii:** non va toccato, è lo stesso per R e per F.

| avvio | immagine | kernel da copiare come `kernel8.img` | byte | sha256 | disco in `/aminds/disks/` | cattura | fermati a |
|---|---|---|---|---|---|---|---|
| **1** | **R** (Reference) | `/home/francesco/projects/Aminds/build-r0540-r-sota/kernel8.img` | 874 380 | `a77e9aac219fdc2c…` | `State of the Art (Spaceballs).adf` | `r0540_1_r_sota.log` | `t=180s` |
| **2** | **F** (oggi) | `/home/francesco/projects/Aminds/build-r0540-f-sota/kernel8.img` | 913 188 | `72519426127d9f6c…` | `State of the Art (Spaceballs).adf` | `r0540_2_f_sota.log` | `t=180s` |
| **3** | **F** (oggi) | `/home/francesco/projects/Aminds/build-r0540-f-capricorn/kernel8.img` | 913 180 | `8642d3808d77d825…` | `Capricorn One (Cydonia).adf` | `r0540_3_f_capricorn.log` | **`t=205s`** |
| **4** | **R** (Reference) | `/home/francesco/projects/Aminds/build-r0540-r-capricorn/kernel8.img` | 874 372 | `5ea17ddf8719d4af…` | `Capricorn One (Cydonia).adf` | `r0540_4_r_capricorn.log` | **`t=205s`** |
| **5** | **R** (Reference) | `/home/francesco/projects/Aminds/build-r0540-r-wb13/kernel8.img` | 874 340 | `6c8f836ac79f5328…` | `Wb13_1.adf` (una copia fresca) | `r0540_5_r_wb13.log` | `t=200s` |
| **6** | **F** (oggi) | `/home/francesco/projects/Aminds/build-r0540-f-wb13/kernel8.img` | 913 140 | `f98c3837c6b72dde…` | `Wb13_1.adf` (una copia fresca) | `r0540_6_f_wb13.log` | `t=200s` |

L'ordine è **R F F R R F**: va rispettato. Gli sha256 completi sono in `logs/r0540_bench_images_run3.txt`.

**Collegamenti e alimentazione:**
- Filo RX dell'adattatore sul Pi GPIO14 (pin 8). Masse comuni: Pi pin 6 e massa dell'adattatore.
- Il Pi dal suo alimentatore; HDMI collegato come sempre.
- **Non toccare niente durante le prove.** Il Pico, la tastiera, il mouse e il joystick non servono: se sono collegati, nessun tasto, niente mouse, niente joystick.

**La scheda SD:**
- Per ogni avvio, in `/aminds/disks/` deve esserci **solo il disco di quel titolo**, con esattamente il nome della tabella. Gli altri dischi vanno nella cartella `parcheggio`, come nelle ultime sedute.
- **Workbench (avvii 5 e 6):** usa una **copia** di `Wb13_1.adf`, non l'originale, e fanne **una copia fresca dall'originale prima dell'avvio 5 e di nuovo prima dell'avvio 6**, così le due immagini partono dallo stesso identico disco. Workbench arriva al desktop e resta lì.
- Il firmware è come nelle ultime sedute: nessun `armstub*.bin`, `start4.elf` del 18/06/2026. **Se l'hai aggiornato, dimmelo prima.** Nella risposta ti chiederò di confermarlo di nuovo.

**Quale orologio guardare:** il numero `t=…s` nella riga di stato della console, non l'orologio di casa. Va più lento del tempo reale (sul Reference forse un po' di più), quindi tre minuti di `t` sono un po' più di tre minuti veri. In tutto circa 20 minuti di catture e 40 con i cambi (stima dai tempi di R0537).

**La cattura, ogni volta con il nome della tabella.** Aprila prima di accendere e chiudila dopo lo spegnimento:

```sh
stty -F /dev/ttyUSB0 115200 raw -echo
cat /dev/ttyUSB0 | tee /home/francesco/projects/Aminds/logs/r0540_1_r_sota.log
```

(per l'avvio 2 il nome diventa `r0540_2_f_sota.log`, e così via come in tabella).

**Per ogni avvio:**
1. Con la scheda sul PC, metti in `/aminds/disks/` il disco giusto e copia il kernel giusto come `kernel8.img`.
2. **Avvio a freddo:** stacca l'alimentatore, aspetta 5 secondi, riattaccalo, con la cattura già aperta.
3. Il titolo parte da solo. **Non toccare niente** finché la riga di stato mostra il `t=` della tabella.
4. Stacca l'alimentatore e chiudi la cattura (Ctrl-C).

**Cosa è normale e cosa no.** Sulle immagini **R** la console è un po' diversa: **non** c'è la riga `[SMP] cores 1-3 arrived …` e nella riga di stato **non** ci sono `pmu:` e `smp=`. È giusto così: il Reference non ha quelle parti. Sulle immagini **F** invece la riga `[SMP] cores 1-3 arrived 3/3 … core0-fp=ok …` deve esserci, una volta, come a R0539.

**Se qualcosa non va, fermati e dimmelo — non ripetere l'avvio.** La macchina è deterministica: una ripetizione nasconderebbe la prova. Sono un **fermati-e-dimmelo**: un `WARNING`, un `FATAL`, un blocco silenzioso, un avvio **R** che non arriva al titolo (la demo, il gioco o il desktop di Workbench), e su un avvio **F** una cattura vuota, una cattura che finisce dopo `[BOOT] 3`, o la mancanza della riga `[SMP] cores 1-3 arrived 3/3 … core0-fp=ok …`.
Si ripete **solo** su mia indicazione, dopo aver letto le catture: una cattura danneggiata (un byte perso, un'interruzione), il disco o il kernel sbagliati, o `throttled` diverso da zero. Una cattura danneggiata non si aggiusta a mano: si ripete l'avvio.

**Dopo:** rimetti i tuoi dischi dalla cartella `parcheggio`. Dimmi:
- che le sei catture sono in `logs/`;
- se hai cambiato qualcosa sulla scheda o nel firmware, e **conferma il firmware** (`start4.elf` del 18/06/2026, nessun `armstub*.bin`), con parole tue: le riporto così come sono;
- se vuoi (non è richiesto e non si giudica): se l'immagine o l'audio di un avvio R ti sono sembrati diversi da quelli dell'avvio F vicino.

Poi la sessione esegue `python3 -I -B releases/R0540_Cores_Allocation/tests/host/reference_sitting_rule.py --identity-proof releases/R0540_Cores_Allocation/tests/target/reference_identity.out --firmware-note "<le tue parole>" logs/r0540_1_r_sota.log logs/r0540_2_f_sota.log logs/r0540_3_f_capricorn.log logs/r0540_4_r_capricorn.log logs/r0540_5_r_wb13.log logs/r0540_6_f_wb13.log`, un secondo lettore lo ripete, e ti porto le tabelle con la scritta "non si giudica niente": per ogni titolo la velocità del Reference e dell'immagine di oggi finestra per finestra e, dove il Reference non è frenato dal tempo reale (cioè è in ritardo in tutti i campi della finestra), il rapporto tra le due. La riga R-GNG-REFSTALE si chiude al Gate 4.

## 000000000000000. R0539: il benchmark dell'immagine finale, prima e dopo il "flip" (quando vuoi, circa 25 minuti) — 2026-10-10

**FATTA il 2026-10-10:** le quattro catture sono integre (nessun `WARNING`, nessun `FATAL`, nessun byte perso dopo il banner) e passano il controllo di grammatica. Le due immagini F stampano la riga `[SMP] cores 1-3 arrived 3/3 ... core0-fp=ok`: l'FPU del core 0 non ha dato trap, e così si chiude R-C0-EL3FP. La regola dà **fascia 1 su entrambi i titoli**: in *State of the Art* e in *Capricorn One* la differenza di `ratio` è 0 punti e quella dei cicli per quadro +0,09 % e −0,13 %, e anche ogni blocco da 5 finestre sta dentro la fascia 1 (nella fase più pesante di *Capricorn One*, −0,33 %). La lotteria del layout, che davamo per probabile, non si è vista. Il flip si può mantenere: R-SMP-FLIP è chiusa e R0539 è congelata. Resta una cosa che non so spiegare e che ho solo registrato: gli eventi L1D per quadro sono circa il 3–5 % più bassi sulle F (riga R-FLIP-L1D); non pesa sulla regola. Una domanda: il firmware sulla scheda è rimasto quello dell'ultima volta (`start4.elf` del 2026-06-18, nessun `armstub*.bin`)? Dai log non si può leggere. Non serve ripetere nulla. Il resoconto è in `releases/R0539_SMP_Flip/docs/gate4_board_sitting.md`. **Il testo che segue è quello scritto prima della seduta, tenuto come storia.**

**Da fare.** Quattro avvii a freddo, due titoli, due immagini per titolo. Una è l'immagine **prima** del flip (**S**: costruita dal commit `2f9bf3c6`, R0538, i core 1–3 restano parcheggiati); l'altra è l'immagine **dopo** il flip (**F**: costruita dal commit del ramo `r0539-gate3`, i core 1–3 rilasciati in attesa, FP/SIMD abilitato anche sul core 0, una sola riga `[SMP]` all'avvio). Si misura se il flip costa velocità nelle due fasi dove la scheda è sotto il tempo reale (*State of the Art*, *Capricorn One*). L'ordine è **S F F S**. Il verdetto non lo do io a mano: lo calcola `flip_sitting_rule.py` con la regola dichiarata prima (ADR-0078 D6, ratificato da te il 2026-10-10: "A-Q1: sì; C1 a; C8 ramo"): tier 1 passa; tier 2 va a te e la sessione non lo accetta mai; tier 3 si ferma.

**Le immagini sono pronte.** Le ho costruite io il 2026-10-10 con lo script del Gate 3 (`releases/R0539_SMP_Flip/tests/target/build_bench_images.sh 2c576e89`), in quattro directory nuove. S viene dal commit `2f9bf3c6` (R0538) ed F dal commit `2c576e89` del ramo `r0539-gate3`. Lo script ha superato tutti i suoi 12 controlli, tra cui: le F hanno i core 1–3 accesi, le S no, e le due S sono identiche byte per byte a quelle costruite dalla base. Il registro della costruzione è in `logs/r0539_build_bench_images.log`. Prima di copiare un kernel, se vuoi, controlla le prime cifre dello sha256 con `sha256sum <file>`.

**Collegamenti e alimentazione:**
- Filo RX dell'adattatore sul Pi GPIO14 (pin 8). Masse comuni: Pi pin 6 e massa dell'adattatore.
- Il Pi dal suo alimentatore; HDMI collegato come sempre.
- **Non toccare niente durante le prove.** Il Pico non serve: se è collegato, nessun tasto, niente mouse, niente joystick.

**La scheda SD:**
- Per ogni avvio, in `/aminds/disks/` deve esserci **solo il disco di quel titolo**, con esattamente quel nome. Gli altri dischi vanno nella cartella `parcheggio`, come per R0532, R0536 e R0537.
- Il firmware è come nelle ultime sedute: nessun `armstub*.bin`, `start4.elf` del 18/06/2026. Se l'hai aggiornato, dimmelo prima. La scheda è la stessa per tutti e quattro gli avvii.

| avvio | arm | kernel da copiare come `kernel8.img` | byte | sha256 | disco in `/aminds/disks/` | cattura | fermati a |
|---|---|---|---|---|---|---|---|
| **1** | **S** (prima) | `/home/francesco/projects/Aminds/build-r0539-s-sota/kernel8.img` | 891 996 | `d42c8c23afe97d66…` | `State of the Art (Spaceballs).adf` | `r0539_1_s_sota.log` | `t=180s` |
| **2** | **F** (dopo) | `/home/francesco/projects/Aminds/build-r0539-f-sota/kernel8.img` | 913 188 | `15f66ad5b203e243…` | `State of the Art (Spaceballs).adf` | `r0539_2_f_sota.log` | `t=180s` |
| **3** | **F** (dopo) | `/home/francesco/projects/Aminds/build-r0539-f-capricorn/kernel8.img` | 913 180 | `8d6175bd0ca638b7…` | `Capricorn One (Cydonia).adf` | `r0539_3_f_capricorn.log` | **`t=205s`** |
| **4** | **S** (prima) | `/home/francesco/projects/Aminds/build-r0539-s-capricorn/kernel8.img` | 891 988 | `abea63aeb0ec0e41…` | `Capricorn One (Cydonia).adf` | `r0539_4_s_capricorn.log` | **`t=205s`** |

**Quale orologio guardare:** il numero `t=…s` nella riga di stato della console, non l'orologio di casa. Va più lento del tempo reale: in tutto circa 25 minuti (è una stima dai tempi di R0537).

**La cattura, ogni volta con il nome della tabella.** Aprila prima di accendere e chiudila dopo lo spegnimento:

```sh
stty -F /dev/ttyUSB0 115200 raw -echo
cat /dev/ttyUSB0 | tee /home/francesco/projects/Aminds/logs/r0539_1_s_sota.log
```

**Per ogni avvio:**
1. Con la scheda sul PC, metti in `/aminds/disks/` il disco giusto e copia il kernel giusto come `kernel8.img`.
2. **Avvio a freddo:** stacca l'alimentatore, aspetta 5 secondi, riattaccalo, con la cattura già aperta.
3. Il titolo parte da solo. **Non toccare niente** finché la riga di stato mostra il `t=` della tabella.
4. Stacca l'alimentatore e chiudi la cattura (Ctrl-C).

**Se qualcosa non va, fermati e dimmelo — non ripetere l'avvio.** La macchina è deterministica: una ripetizione nasconderebbe la prova. Due firme silenziose sono possibili sulle immagini F (R-C0-EL3FP, ADR-0078 D3.4) e non sono la stessa cosa:
- **cattura vuota** (nemmeno il banner) sull'avvio 2 o 3, mentre gli avvii 1 e 4 funzionano: l'accesso a `CPTR_EL2` del core 0 è finito in EL3;
- **cattura che finisce dopo `[BOOT] 3`, senza `[BOOT] 4`:** la lettura di `fpcr` del core 0 è stata intercettata (`CPTR_EL3.TFP` o `CPTR_EL2.TFP`).
Anche un `WARNING`, un `FATAL`, un blocco, o l'assenza della riga `[SMP] cores 1-3 arrived 3/3 … core0-fp=ok …` su un avvio F sono un **fermati-e-dimmelo**. L'immagine di prima resta sulla scheda, e `-DAMINDS_SMP=OFF` è il ripiego.
Si ripete **solo** un avvio con la cattura danneggiata (un byte perso, un'interruzione), il disco o il nome dell'immagine sbagliati, o `throttled` diverso da zero.

**Dopo:** rimetti i tuoi dischi dalla cartella `parcheggio`. Dimmi che le quattro catture sono in `logs/` e se hai notato qualcosa di diverso dal solito. Poi la sessione esegue `python3 -I -B releases/R0539_SMP_Flip/tests/host/flip_sitting_rule.py logs/r0539_1_s_sota.log logs/r0539_2_f_sota.log logs/r0539_3_f_capricorn.log logs/r0539_4_s_capricorn.log` e ti porta il verdetto: tier 1 chiude R-SMP-FLIP e il flip va in produzione; tier 2 lo decidi tu; tier 3 mi fermo e costruisco F′.


## 00000000000000. R0537: quanto lavora Denise, riga per riga (quando vuoi, circa 20 minuti) — 2026-10-10

**FATTA il 2026-10-10:** le quattro catture sono integre e complete (anche *Capricorn One* fino a t=230 s, senza byte persi). Denise occupa il 43,6 % della riga in *State of the Art*, il 35,7 % in *Capricorn One* e il 40,4 % in *Workbench 1.3*. L'anteprima della formula di R0538 sta sotto la riga in tempo reale in ogni titolo (la fase più pesante, il `$2000` di *Capricorn One*, a circa 76.000 cicli contro 96.450): è la lettura di R0537, non la decisione. Su L3 hai deciso (a) ("L3: a"): la chiusura del tempo si valuta sulla somma delle quattro classi per finestra, con tolleranza 0,2 % (il caso peggiore è 0,01 %); gli errori per classe restano registrati senza tolleranza. È una regola cambiata dopo aver visto i dati che la facevano fallire, e lo dice il registro. Con questa regola L1–L7 reggono in tutti e quattro gli avvii e R0537 è congelata. Non serve ripeterla. Il resoconto è in `releases/R0537_Line_Profile/docs/gate4_board_sitting.md`.

Quattro avvii di tre kernel quasi uguali, uno per ogni titolo del set di prova. Ogni kernel misura, riga per riga, quanto tempo spendono Denise, Paula, l'uscita video e il resto della macchina. Sono i numeri su cui R0538 deciderà se andare avanti con più core. Sullo schermo e nell'audio non deve cambiare niente rispetto al solito; sulla console compaiono righe `[LP]` e un campo ` lp:`. I numeri li leggo io.

**Collegamenti e alimentazione:**
- Filo RX dell'adattatore sul Pi GPIO14 (pin 8).
- Masse comuni: Pi pin 6 e massa dell'adattatore.
- Il Pi dal suo alimentatore; HDMI collegato come sempre.
- **Non toccare niente durante le prove.** Il Pico non serve: se è collegato, nessun tasto, niente mouse, niente joystick.

**La scheda SD:**
- Per ogni avvio, in `/aminds/disks/` deve esserci **solo il disco di quel titolo**, con esattamente quel nome. Gli altri dischi vanno nella cartella `parcheggio`, come per R0532 e R0536.
- Il firmware è come nelle ultime sedute: nessun `armstub*.bin`, `start4.elf` del 18/06/2026. Se l'hai aggiornato, dimmelo prima.

| avvio | kernel da copiare come `kernel8.img` | byte | sha256 | disco in `/aminds/disks/` | cattura | fermati a |
|---|---|---|---|---|---|---|
| **1** | `/home/francesco/projects/Aminds/build-r0537-k-lp-sota-rpi4/kernel8.img` | 949 724 | `645c7fdda8c7b5c1…` | `State of the Art (Spaceballs).adf` | `r0537_sota_1.log` | `t=180s` |
| **2** | lo stesso dell'avvio 1 (secondo avvio a freddo) | | | lo stesso | `r0537_sota_2.log` | `t=180s` |
| **3** | `/home/francesco/projects/Aminds/build-r0537-k-lp-capricorn-rpi4/kernel8.img` | 949 724 | `3ec14d2d4b8f62af…` | `Capricorn One (Cydonia).adf` | `r0537_capricorn_1.log` | **`t=205s`** |
| **4** | `/home/francesco/projects/Aminds/build-r0537-k-lp-wb13-rpi4/kernel8.img` | 949 700 | `1224a43e519d4ff2…` | `Wb13_1.adf` (una copia) | `r0537_wb13_1.log` | `t=180s` |

**Quale orologio guardare:** il numero `t=…s` nella riga di stato della console, non l'orologio di casa. Va più lento del tempo reale, quindi tre minuti di `t` sono un po' più di tre minuti veri.

**La cattura, ogni volta con il nome della tabella.** Aprila prima di accendere e chiudila dopo lo spegnimento:

```sh
stty -F /dev/ttyUSB0 115200 raw -echo
cat /dev/ttyUSB0 | tee /home/francesco/projects/Aminds/logs/r0537_sota_1.log
```

**Per ogni avvio:**
1. Con la scheda sul PC, metti in `/aminds/disks/` il disco giusto e copia il kernel giusto come `kernel8.img`.
2. **Avvio a freddo:** stacca l'alimentatore, aspetta 5 secondi, riattaccalo, con la cattura già aperta.
3. Il titolo parte da solo. **Non toccare niente** finché la riga di stato mostra il `t=` della tabella e, dopo di essa, sono uscite altre sei righe `[LP]`.
4. Stacca l'alimentatore e chiudi la cattura (Ctrl-C).

**Workbench (avvio 4):** usa una **copia** di `Wb13_1.adf`, non l'originale. Non toccare niente: Workbench arriva al desktop e resta lì.

**Se nella cattura compare `WARNING` o `FATAL`, o se l'immagine si blocca:** fermati e dimmelo.

**Dopo:** rimetti i tuoi dischi dalla cartella `parcheggio`. Dimmi che le quattro catture sono in `logs/` e se hai notato qualcosa di diverso dal solito.


## 0000000000000. R0536: quanto costa sincronizzare i core (quando vuoi, circa 10 minuti) — 2026-10-10

**FATTA il 2026-10-10:** le due catture sono integre e passano il controllo di grammatica, e tutte e sei le regole della prova sono rispettate in entrambi gli avvii. All'avvio i core si sono passati più di due milioni di blocchi di dati senza un solo errore. Un'andata e ritorno fra due core costa circa 470 cicli, cioè circa 0,3 µs: più della vecchia stima (40–200 ns), ma ben sotto il microsecondo. Il Cortex-A72 non ha le istruzioni atomiche LSE, come diceva il manuale. Durante *State of the Art* la sincronizzazione "ombra" a ogni riga costa al core 0 meno dell'1 % di una riga, e nessun core è mai arrivato in ritardo. I due avvii danno numeri quasi identici. Una nota: la cattura è durata circa 3 minuti e mezzo, non 3, perché il foglio diceva `t=175s`, che è il tempo dell'Amiga, più lento di quello reale quando la demo è pesante. Non ha fatto danni: nessun byte perso. La prossima volta il foglio dirà quale orologio guardare. Il resoconto è in `releases/R0536_Barrier_Instrument/docs/gate4_board_sitting.md`; R0536 è congelata. La prossima è R0537, il profilo per riga, sullo stesso kernel.

Un solo kernel, K-BAR, avviato **due volte**. Ogni avvio fa due cose:
- **All'avvio**, prima di Kickstart, misura i quattro modi in cui i core possono aspettarsi a vicenda e controlla che ogni dato passato fra i core arrivi giusto. Sono righe `[BAR]`.
- **Mentre gira *State of the Art***, gli altri core fanno, a turni, la sincronizzazione "ombra" a ogni riga di schermo, leggendo i dati veri senza usarli. Sulla riga di stato compare un campo nuovo, ` bar:`.

L'Amiga calcola esattamente le stesse cose; cambia solo il tempo. I numeri li leggo io.

**Collegamenti e alimentazione:**
- Filo RX dell'adattatore sul Pi GPIO14 (pin 8).
- Masse comuni: Pi pin 6 e massa dell'adattatore.
- Il Pi dal suo alimentatore; HDMI collegato come sempre.
- **Non toccare niente durante la prova.** Il Pico non serve: se è collegato, nessun tasto, niente mouse, niente joystick.

**La scheda SD:**
- In `/aminds/disks/` deve esserci **solo** `State of the Art (Spaceballs).adf`, con esattamente questo nome. Gli altri dischi vanno nella cartella `parcheggio`, come per R0532.
- Il firmware è come nelle ultime sedute: nessun `armstub*.bin`, `start4.elf` del 18/06/2026. Se l'hai aggiornato, dimmelo prima.

| kernel da copiare come `kernel8.img` | byte | sha256 | banner |
|---|---|---|---|
| `/home/francesco/projects/Aminds/build-r0536-k-bar-rpi4/kernel8.img` | 941 220 | `509263cdb185540a…` | `… kickstart=yes … smp=on smp-bar=on disk=State of the Art (Spaceballs).adf` |

**Cattura: un nome per ogni avvio**, `r0536_B1.log` e `r0536_B2.log`. Aprila prima di accendere e chiudila dopo lo spegnimento:

```sh
stty -F /dev/ttyUSB0 115200 raw -echo
cat /dev/ttyUSB0 | tee /home/francesco/projects/Aminds/logs/r0536_B1.log
```

**Per ogni avvio:**
1. **Avvio a freddo:** stacca l'alimentatore, aspetta 5 secondi, riattaccalo, con la cattura già aperta.
2. *State of the Art* parte da solo. **Non toccare niente per circa 3 minuti**, finché la riga di stato mostra `t=175s`.
3. Stacca l'alimentatore e chiudi la cattura (Ctrl-C).

Tra il primo e il secondo avvio non cambia niente: stesso kernel, stessa scheda. Cambia solo il nome della cattura.

**Se nella cattura compare `WARNING` o `FATAL`, o se l'immagine si blocca:** fermati e dimmelo.

**Dopo:** rimetti i tuoi dischi dalla cartella `parcheggio`. Dimmi che le due catture sono in `logs/` e se hai notato qualcosa di diverso dal solito sullo schermo o nell'audio.


## 000000000000. R0535: il rilascio dei core 1–3 (quando vuoi, circa 15 minuti) — 2026-10-09

**FATTA il 2026-10-09:** tutte e tre le catture sono integre e passano il controllo di grammatica. Nell'avvio 2 i core 1, 2 e 3 sono partiti tutti dalla tabella del firmware: arrivano a EL2 in 5–6 µs, si agganciano alle tabelle del core 0, l'FPU funziona, la pila è a posto, e poi restano fermi (`wk=3/2/1` per tutti i 185 secondi, come previsto). Nell'avvio 3 il core 2 (accesso sbagliato) e il core 3 (`hvc`, preso da EL2) hanno dato esattamente gli errori attesi, con il `WARNING` su tutte le 37 righe di stato, e l'Amiga è andata avanti fino in fondo. Il core 0 non ne risente: `ratio` 100 in ogni finestra, nessuno sfarfallio. Il protocollo di rilascio è confermato sul silicio. Il resoconto è in `releases/R0535_Secondary_Release/docs/gate4_board_sitting.md`; R0535 è congelata.

È la prima volta che il progetto fa partire i core 1–3. Tre avvii di Kickstart **senza dischetto**: lo schermo resta fermo su "inserisci il disco", che è il carico di lavoro, sempre uguale, che misuriamo. I core rilasciati non fanno niente per l'Amiga: si preparano, lo dicono e aspettano.
- **Avvio 1, K-OFF:** il kernel normale, come controllo.
- **Avvio 2, K-SMP:** i core 1–3 vengono rilasciati. Ognuno stampa una riga `[SMP]`, e sulla riga di stato compare `smp=3/3`.
- **Avvio 3, K-SMP-FAULT:** come l'avvio 2, ma dopo circa 2 secondi i core 2 e 3 fanno apposta un errore. Si fermano, e su ogni riga di stato compare un `WARNING`. **L'Amiga deve continuare come prima.**

**Collegamenti e alimentazione:**
- Filo RX dell'adattatore sul Pi GPIO14 (pin 8).
- Masse comuni: Pi pin 6 e massa dell'adattatore.
- Il Pi dal suo alimentatore; HDMI collegato come sempre.
- **Il Pico e la tastiera non servono.**

**La scheda SD:**
- Il firmware deve essere come l'ultima volta: nessun `armstub*.bin`, `start4.elf` del 18/06/2026. Se l'hai aggiornato, dimmelo prima.
- In `/aminds/disks/` non deve esserci un file chiamato `r0535-none.adf`. Gli altri dischi possono restare dove sono: questi kernel cercano proprio quel nome, non lo trovano, e quindi partono senza dischetto.

| avvio | kernel da copiare come `kernel8.img` | byte | sha256 | banner |
|---|---|---|---|---|
| **1 – K-OFF** | `/home/francesco/projects/Aminds/build-r0535-k-off-rpi4/kernel8.img` | 891 948 | `71b3df4e1ae4051e…` | `r0535-k-off … disk=r0535-none.adf` |
| **2 – K-SMP** | `/home/francesco/projects/Aminds/build-r0535-k-smp-rpi4/kernel8.img` | 915 116 | `0f61d3ddf675fd34…` | `r0535-k-smp … smp=on` |
| **3 – K-SMP-FAULT** | `/home/francesco/projects/Aminds/build-r0535-k-smp-fault-rpi4/kernel8.img` | 915 140 | `f721b868f09030f3…` | `r0535-k-smp-fault … smp=on smp-fault-test=on` |

**Cattura: un nome diverso per ogni avvio** (`r0535_P1.log`, `r0535_P2.log`, `r0535_P3.log`). Aprila prima di accendere e chiudila dopo lo spegnimento:

```sh
stty -F /dev/ttyUSB0 115200 raw -echo
cat /dev/ttyUSB0 | tee /home/francesco/projects/Aminds/logs/r0535_P1.log
```

**Per ogni avvio:**
1. **Avvio a freddo:** stacca l'alimentatore, aspetta 5 secondi, riattaccalo, con la cattura già aperta.
2. Aspetta **circa 3 minuti**, finché la riga di stato mostra `t=180s` o più.
3. Guarda lo schermo HDMI: deve restare fermo sulla schermata di Kickstart. **Dimmi se negli avvii 2 o 3 sfarfalla, si blocca o cambia, mentre nell'avvio 1 no.**
4. Stacca l'alimentatore e chiudi la cattura (Ctrl-C).

**Tra un avvio e l'altro:** con la scheda sul PC, copia il kernel dell'avvio successivo come `kernel8.img`.

**Se nell'avvio 2 un core non arriva:** non è un guasto. Nella cattura c'è scritto a quale passo si è fermato, e il core 0 continua comunque. Fai lo stesso anche l'avvio 3 e dimmelo.

**Dopo:** dimmi che le tre catture sono in `logs/` e cosa hai visto sullo schermo. I valori li leggo io.


## 00000000000. R0534: la sonda della scheda (quando vuoi, circa 5 minuti) — 2026-10-09

**FATTA il 2026-10-09:** la sonda è andata a buon fine, cattura completa e nessun blocco, e dopo la sonda l'avvio è arrivato a `R0374 PASS`. Il confronto con lo stub pubblicato dà NO MATCH (10 finestre su 15 uguali), ma i registri sono tutti quelli dello stub: l'ipotesi è «mista». GIC-400 r0p1, cache L2 da 1 MiB. Il resoconto è in `releases/R0534_Substrate_Probe/docs/gate4_board_sitting.md`; R0534 è congelata.

Un kernel speciale che **legge e stampa e non cambia niente**. All'accensione, prima di tutto il resto, stampa i valori che la ricerca non poteva confermare:
- come il firmware ha preparato i core;
- la versione del controller delle interruzioni (GIC);
- la dimensione della cache;
- le parole di memoria su cui aspettano i core 1–3, che restano fermi.

Non c'è Kickstart e non c'è gioco: dopo la sonda parte la solita prova di avvio.

**Collegamenti e alimentazione:** gli stessi di sempre.
- Filo RX dell'adattatore sul Pi GPIO14 (pin 8).
- Masse comuni: Pi pin 6 e massa dell'adattatore.
- Il Pi dal suo alimentatore.
- Il Pico e la tastiera non servono.

**La scheda SD:** come l'ultima volta. Nessun `armstub*.bin`, `start4.elf` del 18/06/2026, e il `config.txt` di sempre. Se nel frattempo hai aggiornato il firmware, dimmelo prima. Copia come `kernel8.img`:

| kernel | byte | sha256 | banner |
|---|---|---|---|
| `/home/francesco/projects/Aminds/build-r0534-probe-rpi4/kernel8.img` | 615 372 | `e08a98500468d5b3…` | `r0534-probe … kickstart=no … substrate-probe=on …` |

**Cattura:** aprila prima di accendere.

```sh
stty -F /dev/ttyUSB0 115200 raw -echo
cat /dev/ttyUSB0 | tee /home/francesco/projects/Aminds/logs/r0534_P1.log
```

**Prova:**
1. **Avvio a freddo.** Il Pi è spento: stacca l'alimentatore, aspetta 5 secondi, riattaccalo.
2. Aspetta la riga `*** R0374 PASS`. Se invece la console smette di scrivere, aspetta 30 secondi di silenzio.
3. Spegni e chiudi la cattura (Ctrl-C).

**Se si blocca:** non è un guasto. Vuol dire che una delle letture rischiose ha bloccato il processore. L'ultima riga che contiene `reading … - the output stops here …` dice quale, e da quella preparo un secondo kernel che la salta. Dimmelo e basta: la scheda non può subire danni.

**Dopo:** dimmi che la cattura è in `logs/`. I valori li leggo io.


## 0000000000-b. Ripetizione della parte 3 (K-hash) — 2026-10-08

**FATTA il 2026-10-08:** la ripetizione da 5 minuti è nulla di nuovo per un guasto di trasmissione. La terza, da 90 secondi come chiede la specifica, dà `PASS over 4092 fields`. R0532 è congelata e R-PRES-COPY è chiusa.

La parte 3 di stasera è nulla per un guasto di trasmissione: due byte NUL e una riga persa sul cavo USB-seriale, mentre la scheda non segnala perdite. Si ripete solo questa parte; il resto della seduta vale.

**Collegamenti, alimentazione e masse: come sempre**
- Pico GP0 (pin 1) → Pi GPIO15 (pin 10).
- Masse comuni: Pico pin 3, Pi pin 6 e massa dell'adattatore.
- Filo RX dell'adattatore sul Pi GPIO14 (pin 8).
- Il Pi dal suo alimentatore, il Pico dal Pi.
- Tastiera sul Pico prima di accendere.

**Prima di cominciare:**
1. Sulla scheda SD: in `/aminds/disks/` deve esserci solo `State of the Art (Spaceballs).adf`, come stasera.
2. Kernel da copiare come `kernel8.img`: `/home/francesco/projects/Aminds/build-r0532g3a2-hash/kernel8.img` (912 040 byte, sha256 `12fddc4179ea09fb…`). Il banner deve dire `r0532-hash … board-hash=on id=16ffce03…`, senza `-dirty`.
3. Se puoi, controlla che il connettore dell'adattatore USB-seriale sia ben inserito e che il cavo non passi accanto all'alimentatore. È solo una precauzione contro un altro guasto di trasmissione.

**Cattura, con un nome nuovo:** aprila prima di accendere e chiudila (Ctrl-C) dopo lo spegnimento.

```sh
stty -F /dev/ttyUSB0 115200 raw -echo
cat /dev/ttyUSB0 | tee /home/francesco/projects/Aminds/logs/r0532_S3b.log
```

**Prova:**
1. Accendi.
2. Non toccare niente per **5 minuti**.
3. Spegni.

Il confronto con il PC lo faccio io dal file.

**Dopo:** rimetti i tuoi dischi dalla cartella `parcheggio`.

## 0000000000. Seduta R0532 – rimedio A2 (quando vuoi, circa 25 minuti) — 2026-10-08

**FATTA il 2026-10-08 (sera):** K è più veloce di C di **7,2 punti** di `ratio` e di 6,7 rispetto a R0528; la regola ratificata dice "il rimedio funziona". La parte 3 è nulla per un guasto di trasmissione alla riga 10.830 (10.830 quadri confrontati, tutti uguali): va ripetuta, salvo tua decisione.

Quattro avvii di *State of the Art*, sempre senza toccare niente:
- **C**, il controllo: la versione di oggi più i contatori della CPU.
- **K**, il candidato: C più l'allineamento delle righe.
- **K-hash**: K in versione "hash", per confrontare la scheda con il PC.
- **R**: R0528 con i contatori. È facoltativo, ma serve per chiudere la questione della velocità persa con R0528.

Su ogni riga di stato ora compare un campo nuovo, `pmu:`; i numeri li leggo io.

**Collegamenti, alimentazione e masse: come sempre**
- Pico GP0 (pin 1) → Pi GPIO15 (pin 10).
- Masse comuni: Pico pin 3, Pi pin 6 e massa dell'adattatore. Senza masse comuni la tastiera non ha riferimento e la console mostra spazzatura.
- Filo RX dell'adattatore sul Pi GPIO14 (pin 8).
- Il Pi dal suo alimentatore, il Pico dal Pi.
- Tastiera sul Pico prima di accendere.

**Prima, sulla scheda SD dal PC:** in `/aminds/disks/` deve esserci **solo** `State of the Art (Spaceballs).adf`, con esattamente questo nome. Tutti gli altri `.adf` vanno nella cartella `parcheggio`: le cartelle vengono ignorate, quindi nessun tuo disco viene toccato.

| | kernel da copiare come `kernel8.img` | byte | sha256 | banner |
|---|---|---|---|---|
| **1 – C** | `/home/francesco/projects/Aminds/build-r0532g3a2-ctl/kernel8.img` | 894 060 | `9066c17906841f44…` | `r0532-ctl … disk=State of the Art (Spaceballs).adf` |
| **2 – K** | `/home/francesco/projects/Aminds/build-r0532g3a2-bench/kernel8.img` | 891 996 | `4ab0bb435b1649e3…` | `r0532-bench … disk=State of the Art (Spaceballs).adf` |
| **3 – K-hash** | `/home/francesco/projects/Aminds/build-r0532g3a2-hash/kernel8.img` | 912 040 | `12fddc4179ea09fb…` | `r0532-hash … board-hash=on id=16ffce03…` (senza `-dirty`) |
| **4 – R** (facoltativa) | `/home/francesco/projects/Aminds/build-r0532g3a2-ins/kernel8.img` | 894 612 | `2a79bcd2a910b4c5…` | `r0528-ins … disk=State of the Art (Spaceballs).adf` |

**Cattura: ogni volta un nome diverso.** L'8 ottobre una cattura è stata sovrascritta da una sessione vuota. La cattura va aperta **prima** di accendere e lasciata aperta fino a dopo lo spegnimento:

```sh
stty -F /dev/ttyUSB0 115200 raw -echo
cat /dev/ttyUSB0 | tee /home/francesco/projects/Aminds/logs/r0532_S1.log
```

(`r0532_S2.log`, `r0532_S3.log` e `r0532_S4.log` per le parti successive.)

**Tra una parte e l'altra:**
1. Spegni il Pi dal suo alimentatore.
2. Togli la scheda.
3. Sul PC copia il kernel della parte successiva come `kernel8.img` (sovrascrivi).
4. Rimetti la scheda.
5. Chiudi la cattura precedente (Ctrl-C) e apri quella nuova.
6. Accendi.

Leggi prima il banner: se è sbagliato, fermati e dimmelo.

**Parte 1 — C, cattura `r0532_S1.log`:** accendi, *State of the Art* parte da solo. Non toccare niente finché la riga di stato non mostra **`t=125s`** (circa 3 minuti), poi spegni. Guarda e ascolta: le linee orizzontali che avevi notato, strappi dell'immagine, buchi nell'audio.

**Parte 2 — K, cattura `r0532_S2.log`:** come la parte 1, fino a `t=125s`. Dimmi se ti è sembrato diverso da C, in meglio o in peggio.

**Parte 3 — K-hash, cattura `r0532_S3.log` (obbligatoria):** accendi e non toccare niente per **5 minuti**, poi spegni. Il confronto con il PC lo faccio io dal file.

**Parte 4 — R, cattura `r0532_S4.log` (facoltativa, circa 4 minuti in più):** come la parte 1, fino a `t=125s`.

**Dopo:** rimetti i tuoi dischi dalla cartella `parcheggio`. Dimmi cosa hai visto e sentito nelle parti 1 e 2 (e 4, se l'hai fatta). I numeri li leggo io; la regola di giudizio è quella ratificata (A2, spec r3 §6).

Provenienza (per me): C = `443065d0`; K e K-hash = `16ffce03` (`git diff --stat 443065d0 16ffce03 -- src include`: 5 file, solo l'allineamento, i pin e le asserzioni); R = `d5420e39` + `iii.patch` (sha256 `ce0d88d6…`).

## 000000000. Seduta R0532 + R0531 (quando vuoi, circa 25 minuti) — 2026-10-08

**FATTA il 2026-10-08:** Parte A — R0532 più lento di R0528 di 1,5–1,8 punti di `ratio` (torna a Gate 3); Parte B — scritture integre (33 cartelle, 0 errori, `gen` 26 come sull'host), Workbench riparte, nessuna scrittura al secondo avvio: R0531 congelata.

Due prove: **(A)** quanto della velocità persa con R0528 recupera R0532 (copia
ridotta + `memcpy` più veloce); **(B)** che le scritture su disco non perdano più
settori (R0531).

**Collegamenti, alimentazione e masse: come sempre** — Pico GP0 (pin 1) → Pi
GPIO15 (pin 10); masse comuni Pico pin 3, Pi pin 6 e massa dell'adattatore;
filo RX dell'adattatore sul Pi GPIO14 (pin 8); il Pi dal suo alimentatore, il
Pico dal Pi; tastiera sul Pico prima di accendere.

**Prima, sulla scheda SD dal PC** — in `/aminds/disks/` solo due dischi:
1. I tuoi dischi in `parcheggio`, come l'altra volta.
2. `State of the Art (Spaceballs).adf` con esattamente questo nome.
3. **`wbtest.adf` = una copia di `~/Amiga_Floppy/r0531_test.adf`** (il disco di
   prova che ho preparato: Workbench 1.3 che all'avvio crea da solo dieci
   cartelle T1…T10, sha256 `a450c571…`).

| | kernel da copiare come `kernel8.img` | byte | sha256 | banner |
|---|---|---|---|---|
| **A1** | `/home/francesco/projects/Aminds/build-r0528-bench-rpi4/kernel8.img` | 891 420 | `e67a2ebcb9220751…` | `r0528-bench … disk=State of the Art (Spaceballs).adf` |
| **A2** | `/home/francesco/projects/Aminds/build-r0532-bench-rpi4/kernel8.img` | 892 212 | `46a81f0987d16a65…` | `r0532-bench … disk=State of the Art (Spaceballs).adf` |
| **B** | `/home/francesco/projects/Aminds/build-r0531-bench-rpi4/kernel8.img` | 892 172 | `43f04101d7f5678a…` | `r0531-bench … disk=wbtest.adf` |

Cattura, ogni volta prima di accendere (cambia solo il nome):

```sh
stty -F /dev/ttyUSB0 115200 raw -echo
cat /dev/ttyUSB0 | tee /home/francesco/projects/Aminds/logs/r0532_A1.log
```

**Parte A — la velocità (circa 6 minuti):**
1. Kernel **A1**, cattura `r0532_A1.log`, accendi: State of the Art parte da
   solo. **2 minuti** senza toccare niente, poi spegni e chiudi la cattura.
2. Kernel **A2**, cattura `r0532_A2.log`, stessa cosa: **2 minuti**, spegni.
   Dimmi se A2 ti è sembrato uguale ad A1 (artefatti, audio).

**Parte B — le scritture (circa 12 minuti), kernel B, cattura `r0531_B.log`
aperta per tutta la parte, anche durante gli spegnimenti:**
1. Accendi e **non toccare niente**: niente mouse, niente tastiera. Workbench
   parte e crea da solo le cartelle. Aspetta **3 minuti**, poi spegni.
2. Togli la scheda, copia `/aminds/disks/wbtest.adf` sul PC come
   `~/Amiga_Floppy/card_r0531_1.adf`, rimetti la scheda così com'è.
3. **Riaccendi**: Workbench deve arrivare al desktop. Ancora senza toccare
   niente, aspetta **1 minuto**, spegni e chiudi la cattura.
4. Copia di nuovo `/aminds/disks/wbtest.adf` come
   `~/Amiga_Floppy/card_r0531_2.adf`.

**Dopo:** rimetti i tuoi dischi da `parcheggio`. **Dimmi** se Workbench è
arrivato al desktop al punto 3. Il resto (cartelle presenti, settori, numeri)
lo controllo io dai file.

## 00000000. Seduta R0530 + R0528 (quando vuoi, circa 25 minuti) — 2026-10-07

**FATTA il 2026-10-07:** Workbench si riavvia dopo le scritture (R0530 confermata); State of the Art identico con R0528 (nessun artefatto nuovo), costo circa 2–3 punti di `ratio` (R0532 lo affronta). Trovata una scrittura persa (la cartella A): R0531.

Due cose in una seduta: **(1)** la conferma che il blocco di Workbench dopo
"scrivi e riavvia" è sparito (R0530); **(2)** la nuova presentazione di R0528
(video e audio escono dal registro a fine passo): non deve cambiare nulla di
quello che vedi e senti.

**Collegamenti, alimentazione e masse: come sempre** — Pico GP0 (pin 1) → Pi
GPIO15 (pin 10); masse comuni Pico pin 3, Pi pin 6 e massa dell'adattatore
(senza masse comuni la tastiera non ha riferimento e la console mostra
spazzatura); filo RX dell'adattatore sul Pi GPIO14 (pin 8); il Pi dal suo
alimentatore, il Pico dal Pi; **tastiera sul Pico prima di accendere**.

**Prima, sulla scheda SD dal PC** — in `/aminds/disks/` devono restare **solo
due dischi, tutti e due copie**:
1. Sposta tutti gli altri `.adf` nella cartella `parcheggio` (le cartelle
   vengono ignorate: nessun tuo disco può essere toccato).
2. Copia `~/Amiga_Floppy/Wb13_1.adf` come `wbtest.adf` (sovrascrivi).
3. Lascia (o copia da `~/Amiga_Floppy/`) `State of the Art (Spaceballs).adf`
   con esattamente questo nome.

| | kernel da copiare come `kernel8.img` | byte | sha256 | banner |
|---|---|---|---|---|
| **Parte 1** | `/home/francesco/projects/Aminds/build-r0530-bench-rpi4/kernel8.img` | 889 124 | `9467c787014fd9ab…` | `r0530-bench … disk=wbtest.adf` |
| **Parte 2** | `/home/francesco/projects/Aminds/build-r0528-bench-rpi4/kernel8.img` | 891 420 | `e67a2ebcb9220751…` | `r0528-bench … disk=State of the Art (Spaceballs).adf` |

Cattura (aperta **prima** di accendere e fino alla fine della parte, anche
durante gli spegnimenti; cambia solo il nome):

```sh
stty -F /dev/ttyUSB0 115200 raw -echo
cat /dev/ttyUSB0 | tee /home/francesco/projects/Aminds/logs/r0528_P1.log
```

Il **cambio disco** è Ctrl + Windows sinistro + Alt sinistro, **una pressione
alla volta**: la console scrive `disk change requested` e circa 2 secondi dopo
`insert at field …`. Se compare più di una riga per una pressione, o nessuna
entro 3 secondi, fermati e dimmelo.

**Parte 1 — kernel `r0530-bench`, cattura `r0528_P1.log`:**
1. Accendi, apri una Shell, `makedir df0:A` e `makedir df0:B` (dopo ognuno
   aspetta che la luce del drive si spenga e altri 10 secondi).
2. **Spegni e riaccendi.** Workbench deve arrivare fino in fondo. Shell:
   `dir df0:` → **A e B**.
3. Il riferimento per la Parte 2: **un cambio disco** (entra State of the Art),
   e **solo dopo** la riga `insert at field …` fai **Ctrl-Amiga-Amiga** (Ctrl +
   Windows sinistro + Windows destro, o Menu): l'Amiga riparte da State of the
   Art. Guarda e ascolta **90 secondi**, poi spegni e chiudi la cattura.

**Tra le parti:** spegni il Pi, togli la scheda, sul PC copia il kernel della
Parte 2 come `kernel8.img` e **sovrascrivi di nuovo `wbtest.adf`** con una
copia fresca di `Wb13_1.adf` (la Parte 1 ci ha scritto); controlla che in
`/aminds/disks/` ci siano ancora solo i due dischi; rimetti la scheda; apri la
cattura `r0528_P2.log` prima di dare corrente.

**Parte 2 — kernel `r0528-bench`, cattura `r0528_P2.log`:**
1. Accendi: State of the Art parte da solo. Guarda e ascolta **90 secondi**.
2. **Un cambio disco** (entra `wbtest.adf`) e, solo dopo `insert at field …`,
   **Ctrl-Amiga-Amiga**: Workbench fino al desktop. Chiudi la cattura.

**Cosa guardare:** tra la Parte 1 e la Parte 2, State of the Art deve essere
**uguale**: stessi difetti di oggi e nessuno nuovo (strappi, una banda diversa
da quella solita, buchi o crepitii nell'audio, qualcosa che salta nei passaggi
pesanti). In alcuni punti, già oggi, la fascia alta dell'immagine può restare
indietro di un quadro o due: è il comportamento attuale, non una novità.

**Dopo:** rimetti i tuoi dischi da `parcheggio`. **Dimmi** se Workbench si è
riavviato al passo 2 della Parte 1 e se hai notato differenze tra le due
State of the Art. I numeri dalle catture li leggo io.

## 0000000. R0529: il cambio disco nel tempo dell'Amiga — 2026-10-05

**FATTA il 2026-10-05:** cambio disco con 2 s di drive vuoto, nessuna scrittura passata sull'altro disco, A e B sopravvissute allo spegnimento. R0529 congelata. Il blocco di Workbench dopo il riavvio è R-WB1, riprodotto sul PC: lo indago io.

Prova sulla scheda che il cambio disco adesso lascia il drive vuoto per 2
secondi e che nessuna scrittura passa più da un disco all'altro; e, prima di
tutto, lo spegnimento e la riaccensione che a R0525 erano mancati. Un kernel,
una cattura, circa 12 minuti. Kernel dal commit pulito `b0e17550`, controllo
dell'immagine 40/0.

**Collegamenti, alimentazione e masse: come sempre** — Pico GP0 (pin 1) → Pi
GPIO15 (pin 10); masse comuni Pico pin 3, Pi pin 6 e massa dell'adattatore;
filo RX dell'adattatore sul Pi GPIO14 (pin 8); Pico col firmware normale
(`build-rp2040/aminds_kbd.uf2`, `b7de1f53…`); il Pi dal suo alimentatore, il
Pico dal Pi. **Tastiera sul Pico prima di accendere.**

**Prima, sulla scheda SD dal PC** (la cartella deve contenere **solo due
dischi, tutti e due copie**):
1. In `/aminds/disks/` crea una cartella `parcheggio` e spostaci dentro tutti
   gli altri `.adf` (anche `ORIGINAL_Wb13_1.adf`, `MonkIsla.adf`, i giochi). Le
   cartelle vengono ignorate: nessun disco tuo può essere toccato.
2. Copia `~/Amiga_Floppy/Wb13_1.adf` in `/aminds/disks/wbtest.adf`
   (**sovrascrivi** quello vecchio: deve essere una copia fresca).
3. Copia `~/Amiga_Floppy/Bubble Bobble.adf` in `/aminds/disks/swapb.adf`.
4. Kernel: `/home/francesco/projects/Aminds/build-r0529-bench-rpi4/kernel8.img`
   (889 172 byte, sha256 `423e3167e501d417…`) come `kernel8.img`. All'avvio la
   console deve scrivere `r0529-bench … disk=wbtest.adf`.

**Cattura, aperta prima di accendere e per tutta la seduta** (anche durante lo
spegnimento del passo 3):

```sh
stty -F /dev/ttyUSB0 115200 raw -echo
cat /dev/ttyUSB0 | tee /home/francesco/projects/Aminds/logs/r0529_B.log
```

**Una regola per tutta la seduta:** il cambio disco è **Ctrl + Windows
sinistro + Alt sinistro**, **una pressione alla volta**. Se dopo una pressione
compare più di una riga `disk change requested`, smetti e dimmelo. Se non ne
compare nessuna entro 3 secondi, riprova una volta sola, poi dimmelo.

1. Accendi: parte Workbench. Apri una **Shell** (mouse, poi tastiera).
2. `makedir df0:A`, aspetta che la **luce del drive si spenga** e altri 10
   secondi; poi `makedir df0:B`, stessa attesa.
3. **Spegni e riaccendi.** Riapri la Shell: `dir df0:` → devono esserci
   **A e B**.
4. `makedir df0:C`, aspetta la luce spenta. **Cambio disco, una volta.**
   Sulla console: il disco esce, e **circa 2 secondi dopo** entra
   `swapb.adf`. Guarda cosa fa lo schermo nei 2 secondi e dimmelo (una
   richiesta di AmigaDOS è normale, come su un Amiga vero).
5. **Cambio disco, una volta**: torna `wbtest.adf` (sempre 2 secondi di
   drive vuoto). `dir df0:` → **A, B e C**.
6. *Facoltativo, l'ultimo (solo sulle copie):* `makedir df0:D` e **subito**,
   appena torna il prompt, il cambio disco. Se compare la richiesta *"You MUST
   replace volume…"* **non premere Cancel**: dopo la riga `insert at field …`
   fai il cambio disco ancora una volta per riportare `wbtest.adf`, poi
   `dir df0:` (D può esserci o no: va bene in tutti e due i casi).
7. Chiudi la cattura (Ctrl-C). Copia dalla scheda `wbtest.adf` e `swapb.adf`
   in `~/Amiga_Floppy/` come `card_wbtest_r0529.adf` e
   `card_swapb_r0529.adf`. Poi rimetti i tuoi dischi da `parcheggio` nella
   cartella (e il tuo `MonkIsla.adf` originale, se non l'hai già fatto).

**Dimmi** cosa hai visto ai passi 3, 4, 5 (e 6 se l'hai fatto). Il confronto
dei dischi e la lettura della cattura li faccio io.

## 000000. R0524 + R0525: una seduta, due kernel — 2026-10-04

**FATTA il 2026-10-04:** Parte A `PASS over 12339 fields` (R0524 confermata sulla scheda); Parte B interrotta — il cambio disco istantaneo ha fatto passare una scrittura su Monkey Island (R0529 lo corregge).

Serve a due cose: il confronto scheda-PC della coda di input divisa in due
(R0524, Parte A) e la prova sulla scheda del nuovo percorso di scrittura dei
dischi (R0525, Parte B: scrittura, cambio disco, spegnimento). Tutti e due i
kernel: controllo dell'immagine 40/0, dal commit pulito `1a040dfa`.

**Collegamenti, alimentazione e masse: come nella seduta R0522** — Pico GP0
(pin 1) → Pi GPIO15 (pin 10); masse comuni Pico pin 3, Pi pin 6 e massa
dell'adattatore; filo RX dell'adattatore sul Pi GPIO14 (pin 8); Pico col
firmware normale (`build-rp2040/aminds_kbd.uf2`, `b7de1f53…`, già sopra); il
Pi dal suo alimentatore, il Pico dal Pi.

**Prima di tutto, sulla scheda SD dal PC:** copia
`~/Amiga_Floppy/Wb13_1.adf` in `/aminds/disks/` **con il nome `wbtest.adf`**.
È il disco su cui la Parte B scrive: così il tuo `ORIGINAL_Wb13_1.adf` resta
intatto.

| | kernel da copiare come `kernel8.img` | byte | sha256 | banner |
|---|---|---|---|---|
| **A** | `/home/francesco/projects/Aminds/build-r0525-rpi4/kernel8.img` | 910 872 | `bea1f92ef74e65b6…` | `r0525-hash … disk=joy.adf board-hash=on id=1a040dfa…` (senza `-dirty`) |
| **B** | `/home/francesco/projects/Aminds/build-r0525-bench-rpi4/kernel8.img` | 889 068 | `373789beeb397845…` | `r0525-bench … disk=wbtest.adf` |

Cattura, come l'ultima volta, nella cartella `logs` (cambia solo il nome):

```sh
stty -F /dev/ttyUSB0 115200 raw -echo
cat /dev/ttyUSB0 | tee /home/francesco/projects/Aminds/logs/r0525_A.log
```

**Parte A — kernel A, Bubble Bobble, circa 3 minuti** (cattura `r0525_A.log`):
1. Tastiera sul Pico, avvia la cattura, accendi. Al titolo premi **1**.
2. Stacca la tastiera, attacca il **joystick**, gioca circa **un minuto**.
3. Rimetti la tastiera, **Ctrl-Amiga-Amiga** (Ctrl + Windows sinistro +
   Windows destro, o Menu). Premi di nuovo **1**, rimetti il joystick, gioca
   **un altro minuto**.
4. Chiudi la cattura (Ctrl-C), spegni. Non cambiare disco.

**Parte B — kernel B, Workbench, circa 10 minuti** (cattura `r0525_B.log`;
lasciala aperta per tutta la parte, anche durante lo spegnimento del passo 7):
1. Accendi: parte Workbench da `wbtest.adf`. Apri una **Shell** come nelle
   sedute di scrittura di settembre (mouse per aprirla, poi la tastiera).
2. Scrivi `makedir df0:A` e aspetta **10 secondi**.
3. Scrivi `makedir df0:C` e **subito dopo**, appena torna il prompt, fai il
   **cambio disco: Ctrl + Windows sinistro + Alt sinistro**. Sulla console
   compare `inserted: <nome>`.
4. Ripeti il cambio disco finché la console non scrive
   **`inserted: wbtest.adf`**. Passano tutti i dischi della cartella, uno
   dopo l'altro: è normale, e se un gioco chiede qualcosa ignoralo.
5. Nella Shell: `dir df0:` — devono esserci **A** e **C**.
6. Scrivi `makedir df0:B` e aspetta **10 secondi**.
7. **Spegni e riaccendi** (la cattura resta aperta). Riapri la Shell e
   scrivi `dir df0:` — devono esserci **A, C e B**.
8. Chiudi la cattura (Ctrl-C).

**Dimmi** se ai passi 5 e 7 le cartelle c'erano, e che le due catture sono in
`logs/`. Il confronto della Parte A e la lettura della Parte B li faccio io.

## 00000. R0522: la scheda contro l'host — la seduta che chiude il milestone — 2026-10-04

**FATTA il 2026-10-04: `PASS over 17702 fields`** — scheda e PC identici su
ogni quadro (circa 6 minuti, 1 613 eventi di joystick e tastiera, un
Ctrl-Amiga-Amiga); costo dell'immagine hash circa 4 %. R0522 congelata,
R-0068-BOARD chiusa (`releases/R0522_Board_Hash/docs/gate4_board_sitting.md`).

R0522 è pronta sull'host (Gate 3 e 4). Il kernel `r0522-hash` stampa sulla
console, per ogni quadro, l'impronta di tutta la macchina e ogni evento di
tastiera e joystick; io rifaccio la stessa partita sul PC con gli stessi
eventi e confronto le impronte quadro per quadro. Uguali per almeno un minuto
(3 000 quadri), con tastiera, joystick e un Ctrl-Amiga-Amiga in mezzo, chiude
R-0068-BOARD, l'ultima riga che il milestone deve prima della chiusura.

**Collegamenti, alimentazione e masse: come nella seduta R0520** — Pico GP0
(pin 1) → Pi GPIO15 (pin 10); masse comuni Pico pin 3, Pi pin 6 e massa
dell'adattatore; filo RX dell'adattatore sul Pi GPIO14 (pin 8); Pico col
firmware normale (`build-rp2040/aminds_kbd.uf2`, `b7de1f53…`, già sopra);
Bubble Bobble come `/aminds/disks/joy.adf`, come sempre. Il Pi si alimenta
dal suo alimentatore; il Pico dal Pi.

Due kernel (tutti e due controllo dell'immagine 40/0, compilati dal commit
pulito `96a8c61b`):

| | kernel da copiare come `kernel8.img` nella partizione di boot | byte | sha256 | banner |
|---|---|---|---|---|
| **B** (bench) | `/home/francesco/projects/Aminds/build-r0522-bench-rpi4/kernel8.img` | 885 924 | `0f80d9a2c7698acd…` | `r0522-bench` |
| **H** (hash) | `/home/francesco/projects/Aminds/build-r0522-rpi4/kernel8.img` | 909 256 | `d2db3f58d3fb8446…` | `r0522-hash … board-hash=on id=96a8c61b…` (senza `-dirty`) |

La cattura, ogni volta (cambia solo il nome del file):

```sh
stty -F /dev/ttyUSB0 115200 raw -echo
cat /dev/ttyUSB0 | tee ~/r0522_costo_B.txt
```

1. **Costo, giro B**: kernel B, tastiera sul Pico ma **non toccarla**.
   Cattura `~/r0522_costo_B.txt`, accendi, lascia arrivare il gioco al
   titolo e aspetta circa **un minuto**; poi spegni e chiudi la cattura
   (Ctrl-C).
2. **Costo, giro H**: uguale, con il kernel H e la cattura
   `~/r0522_costo_H.txt`. Niente tasti.
3. **Il disco sul PC: già fatto** (2026-10-04, `~/Amiga_Floppy/Bubble Bobble.adf`,
   sha256 `782971fe0598be3e…`, lo stesso che la scheda ha caricato come
   `joy.adf` nelle sedute precedenti). Non serve ricopiarlo: la scheda stampa
   l'impronta del disco all'avvio e la confronto io; solo se fosse diversa ti
   chiederò di ricopiarlo.
4. **Il confronto**: kernel H ancora sulla scheda, **tastiera** sul Pico.
   Cattura `~/r0522_confronto.txt`, accendi.
   - Al titolo premi **1**. Poi stacca la tastiera, attacca il **joystick**,
     e gioca circa **due minuti**.
   - Stacca il joystick, attacca la tastiera e fai **Ctrl-Amiga-Amiga**: Ctrl
     + Windows sinistro + Windows destro (o il tasto Menu, se la tastiera
     non ha il Windows destro). Il gioco riparte da capo.
   - Premi di nuovo **1**, rimetti il joystick e gioca **un altro minuto**.
   - Poi chiudi la cattura (Ctrl-C) e spegni. **Non cambiare disco**: il
     kernel H rifiuta il cambio e lo scrive.
5. **Mandami** le tre catture: `~/r0522_costo_B.txt`, `~/r0522_costo_H.txt`,
   `~/r0522_confronto.txt` (basta che siano lì).

Il controllo lo faccio io: `tools/board_compare.sh` dice `PASS over n
fields`, oppure il primo quadro diverso. Nella cattura guardo anche
`bh_waits=`, `bh_max=`, `bh_drops=` (deve restare 0), `tx_stalls=` e,
dai due giri di costo, `ratio` tra 10 e 20 secondi (con `gen=0` in tutti e due).

## 0000. R0520 sulla scheda (quando vuoi) — 2026-10-03

**FATTA il 2026-10-03**: collisioni OK, tastiera e joystick attraverso la coda senza rifiuti (`in_refused=0`); velocità come R0519 (`releases/R0520_HAL_Models_Barrier/docs/gate4_board_sitting1.md`).

R0472 è **congelata** (il joystick funziona, J1–J7). R0520 è **congelata
sull'host**: le collisioni hardware tornano a funzionare anche sulla scheda
(R-DN9) e tastiera e joystick arrivano all'Amiga a ogni fine riga attraverso
una coda. Sulla scheda non è ancora mai girata. Una seduta, uguale alla terza
del joystick, con il kernel nuovo:

1. Kernel: `/home/francesco/projects/Aminds/build-r0520-joy-rpi4/kernel8.img`
   (885 636 byte, sha256 `2049115f0dfdd65e…`, banner `r0520-joystick`,
   controllo dell'immagine 40/0) al posto di `kernel8.img` nella partizione
   di boot; Bubble Bobble come `joy.adf`, come nella terza seduta.
2. Pico con il firmware normale (`build-rp2040/aminds_kbd.uf2`,
   `b7de1f53…`), già sopra; collegamenti, alimentazione e masse come nella
   terza seduta (Pico GP0 pin 1 → Pi GPIO15 pin 10; masse comuni Pico pin 3,
   Pi pin 6, adattatore; filo RX dell'adattatore sul Pi GPIO14 pin 8).
3. Cattura `~/r0520_s1_uart.txt`, accendi, inizia con la tastiera (tasto 1),
   poi gioca con il joystick per circa tre minuti.
4. Mandami la cattura e dimmi: tastiera e joystick rispondono come prima?
   nemici e bolle si toccano come devono? Nella riga di stato guardo anche
   `in_refused=` (deve restare 0) e `ratio` contro la terza seduta.

## 000. Joystick: il firmware con il "quirk" (niente hub)

Hai proposto il quirk e l'ho fatto. Il joystick si scollega quando il Pico
gli chiede la descrizione dei suoi tasti: adesso, **solo per il tuo
joystick** (`0079:181c`), il Pico **non la chiede più** e usa quella che
avevamo già letto dal PC. Tutti gli altri dispositivi restano come prima.
Se il joystick resta collegato, è risolto; se si scollega lo stesso, la causa
è la corrente e nessun firmware la risolve
(`releases/R0472_Joystick_Delivery_Path/specs/joystick_firmware.md` §10).

**Parte A — FATTA il 2026-10-03: il joystick resta collegato e manda i suoi report** (`docs/gate4_diag2.md`). Resta la parte B.

**Parte A — solo il Pico (2 minuti), per vedere se resta collegato**

1. Flasha il firmware diagnostico nuovo: BOOTSEL premuto mentre colleghi il
   Pico al PC, copia
   `/home/francesco/projects/Aminds/build-rp2040-diag/aminds_kbd.uf2`
   (101 376 byte, sha256 `15f11914…`) su RPI-RP2.
2. Pico sul banco **alimentato come oggi**; filo RX dell'adattatore sul
   **Pico GP4 (pin 6)**, masse come oggi (comuni con il Pico).
3. Cattura: `stty -F /dev/ttyUSB0 115200 raw -echo; cat /dev/ttyUSB0 | tee ~/r0472_diag3_quirk.txt`
4. **Joystick sul Pico, poi dai corrente.** Aspetta 10 s, poi muovi lo stick
   nelle quattro direzioni e premi i due tasti di fuoco. Ctrl-C.
5. Se compaiono righe `[DIAG] C-PAD3: report ...`, il joystick è rimasto
   collegato: passa alla parte B. Se compare `PANIC`, fermati e mandami la
   cattura.

**Parte B — il gioco (solo se A è andata bene)**

1. Flasha il firmware normale nuovo:
   `/home/francesco/projects/Aminds/build-rp2040/aminds_kbd.uf2`
   (65 536 byte, sha256 `b7de1f53…`).
2. Filo RX dell'adattatore di nuovo sul **Pi GPIO14 (pin 8)**; Pico GP0
   (pin 1) → Pi GPIO15 (pin 10); masse comuni (Pico pin 3, Pi pin 6,
   adattatore). Kernel `build-r0472-rpi4/kernel8.img` (banner
   `r0472-joystick`), con un gioco da joystick come `joy.adf`.
3. Cattura `~/r0472_s3_uart.txt`, joystick sul Pico, accendi; guarda che
   `kbd_packets` salga quando muovi lo stick; gioca J2–J7 della prima
   seduta (direzioni, diagonali, fuoco).
4. Mandami le due catture e cosa hai visto.

## 00. Seduta diagnostica del joystick (breve, solo Pico) — 2026-10-03

La seconda seduta ha detto che il Pico non "monta" mai il Competition Pro:
zero pacchetti, mentre tastiera e mouse funzionano con lo stesso firmware
(`releases/R0472_Joystick_Delivery_Path/docs/gate4_sitting2.md`). Il
firmware diagnostico stampa, su un secondo filo, il registro della libreria
USB del Pico: mi dice a quale passo il joystick si ferma.

1. **Flasha il firmware diagnostico:** Pico scollegato dal banco, BOOTSEL
   premuto mentre lo colleghi al PC, poi copia
   `/home/francesco/projects/Aminds/build-rp2040-diag/aminds_kbd.uf2`
   (98 816 byte, sha256 `b5181aa3d93a910b…`) sull'unità RPI-RP2.
2. **Rimetti il Pico sul banco come oggi**, alimentato **esattamente come
   oggi** (lo stesso modo con cui tastiera e mouse funzionano).
3. **Sposta un solo filo:** il filo RX dell'adattatore USB-seriale che oggi
   va al Pi (GPIO14, pin 8) va sul **Pico GP4 (pin 6)**. La massa
   dell'adattatore resta dov'è: è già comune con il Pico (Pico pin 3, Pi
   pin 6). Il Pi non serve per questa prova, ma se il Pico prende
   alimentazione dal Pi, il Pi deve restare acceso.
4. **Avvia la cattura** prima di dare corrente:
   ```sh
   stty -F /dev/ttyUSB0 115200 raw -echo
   cat /dev/ttyUSB0 | tee ~/r0472_diag_pico.txt
   ```
5. **Joystick sul Pico, poi dai corrente.** Deve comparire la riga
   `=== aminds_kbd DIAG ...`. Aspetta 10 secondi.
6. **Stacca il joystick, aspetta 3 secondi, ricollegalo.** Aspetta 10 secondi.
7. **Per confronto:** stacca il joystick e collega la **tastiera**. Aspetta 10
   secondi (qui il registro deve arrivare fino a `[DIAG] HID mount`).
8. Ferma la cattura (Ctrl-C) e **mandami** `~/r0472_diag_pico.txt`.

Dopo la prova: riflasha il firmware normale
(`build-rp2040/aminds_kbd.uf2`, `c27afdec…`) e rimetti il filo RX sul Pi
(GPIO14, pin 8).

## 0. Dopo la prima seduta R0472 (2026-10-03)

**Esito della prima seduta** (`releases/R0472_Joystick_Delivery_Path/docs/gate4_sitting1.md`):

- **Il pad non è mai stato visto dal Pico.** Dopo lo scambio tastiera → pad,
  `kbd_packets` resta fermo a 33 per oltre due minuti, con il collegamento
  pulito (zero errori). Qualunque pad HID montato manda almeno un pacchetto,
  anche quando viene rifiutato. Quindi TinyUSB non l'ha mai montato come HID.
  Il firmware non c'entra: l'immagine ricompilata da zero contiene lo stesso
  codice del gamepad agli stessi indirizzi.
- **La macchina nuova ha perso tempo reale nel gioco.** Da t ≈ 50 s tutti i
  campi sono in ritardo e l'anticipo scende fino a −3,4 s (`ratio` 95–99). È
  il segnale che R0518 aveva registrato (R-DN6). Non so ancora se dipenda da
  R0518 o da Bubble Bobble, che sulla scheda non era mai girato.

### Fatto dopo la prima seduta

Il tuo joystick (Speedlink COMPETITION PRO EXTRA USB, `0079:181c`) l'ho letto
dalla VM: è un HID standard, ma **lo stick muove gli assi X/Y e non la croce
"hat"**. Su tua parola ("continua") la mappatura C-PAD1 ora legge anche gli
assi (soglia: il quarto esterno della corsa, convenzione C-PAD2). Il firmware
del Pico è ricompilato e collaudato sull'host (90 controlli, 0 errori).

### Seconda seduta R0472 — il joystick, con il firmware nuovo

1. **Riflasha il Pico:** BOOTSEL premuto mentre lo colleghi al PC, poi copia
   `/home/francesco/projects/Aminds/build-rp2040/aminds_kbd.uf2` (64 000
   byte, sha256 `c27afdec2e3aab40…`, ricompilato da zero il 2026-10-03 alle 16:18) sull'unità RPI-RP2.
2. **Kernel:** stesso percorso e stesso nome della prima seduta, ma
   **ricompilato il 2026-10-03 alle 16:22** sulla macchina di R0519
   (880 492 byte, sha256 `9b2308e60349ce16…`, controllo dell'immagine 40/0):
   `/home/francesco/projects/Aminds/build-r0472-rpi4/kernel8.img`
   (banner `r0472-joystick`), con il gioco come `/aminds/disks/joy.adf`.
   Copialo di nuovo nella partizione di boot: quello della prima seduta è
   più vecchio.
3. **Collegamenti, alimentazione e masse:** come nella prima seduta.
4. **Prova a freddo:** collega il **joystick** al Pico **prima** di dare
   alimentazione, avvia la cattura
   (`stty -F /dev/ttyUSB0 115200 raw -echo; cat /dev/ttyUSB0 | tee ~/r0472_s2_uart.txt`),
   poi accendi. Guarda il valore di `kbd_packets`: se sale (anche di un
   pacchetto al secondo), il Pico ha montato il joystick.
5. Se il gioco parte con il fuoco, gioca: J2–J7 della prima seduta. Se vuole
   il tasto 1, stacca il joystick, attacca la tastiera, premi 1, poi rimetti
   il joystick: così vediamo anche il collegamento a caldo.
6. **Mandami** l'esito e la cattura.

### Seduta facoltativa: confronto di velocità (R-DN6), solo tastiera

Due kernel, lo stesso disco `joy.adf`, lo stesso banco, **la tastiera sul
Pico** (il pad non serve). Per ciascuno: copia il kernel nella partizione di
boot al posto di `kernel8.img`, avvia la cattura, accendi, premi **1** per
iniziare lo stage 1, poi lascia andare il gioco per **due minuti** senza
toccare niente.

| giro | kernel da copiare | banner atteso | cattura |
|---|---|---|---|
| A | `/home/francesco/projects/Aminds/build-r0472-ref-rpi4/kernel8.img` (macchina prima di R0518) | `r0472-ref` | `~/r0472_ref_uart.txt` |
| B | `/home/francesco/projects/Aminds/build-r0472-rpi4/kernel8.img` (macchina di R0519, ricompilato alle 16:22) | `r0472-joystick` | `~/r0472_new_uart.txt` |

La cattura, per ogni giro:

```sh
stty -F /dev/ttyUSB0 115200 raw -echo
cat /dev/ttyUSB0 | tee ~/r0472_ref_uart.txt     # nel giro B: ~/r0472_new_uart.txt
```

Collegamenti, alimentazione e masse come nella prima seduta: Pico GP0 (pin 1)
→ Pi GPIO15 (pin 10), masse comuni (Pico pin 3, Pi pin 6, massa
dell'adattatore), console da GPIO14 (pin 8), la tastiera sulla porta USB del
Pico.

**Mandami** le due catture, e dimmi se in uno dei due giri il gioco o la
musica ti sembrano più lenti. Con questo confronto so se il rallentamento è
di R0518 o del gioco.

*Da sapere (trovato il 2026-10-03, R-DN9):* il kernel B ha un difetto che A
non ha. Sulla scheda, le collisioni hardware tra sprite e playfield non
arrivano mai al gioco (il registro `CLXDAT` resta sempre a zero). Se Bubble
Bobble le usa, nel giro B potresti vedere cose strane (un nemico che non ti
colpisce, una bolla che attraversa un nemico). Se succede, scrivimelo: è
questo difetto e non serve un'altra prova. R0520 lo corregge.

## 1. Ratificato (2026-10-02, sera)

Manifest v2.1, Roadmap v2.1 e ADR-0063/0064/0065 rev. 11 sono in vigore;
R0510-B parcheggiata fino a *Components on Cores* per tua scelta. La prima
release implementativa dello Skeleton (R0517, loop di linea e barriera) è
congelata il 2026-10-03; R0518 (Denise staccata, ADR-0066 ratificata lo
stesso giorno) è implementata e collaudata sull'host: le tre demo identiche
al golden, ε = 0. Nessuna decisione aperta oggi.

**Nome dell'immagine cambiato.** Da R0518 la macchina sulla scheda è quella
nuova (Denise come processo separato). Il comando qui sotto la compila con il
nome `r0518-bench`, così una cattura non può essere attribuita alla macchina
vecchia. Le righe sono identiche a quelle di prima; sull'host la macchina
nuova costa il 17 % in più di tempo (Denise rigioca la riga sullo stesso core,
finché *Components on Cores* non la sposta). Sulla scheda non è misurato:
se in una seduta vedi la demo rallentare rispetto a `r0510c-bench`, dimmelo.

## 2. R0510-B: seduta negativa, ritirata — immagine da usare d'ora in poi: `r0518-bench` (prima `r0510c-bench`)

La tua terza seduta (banda in alto peggiorata, tearing dentro il quadro,
musica che finisce prima) ha dato i numeri che servivano: ogni riallineamento
ha aspettato un periodo intero (il tag del firmware ritorna ≥ 1,5 ms dopo il
vsync), e un terzo dei flip è uscito in ritardo fino a un campo, perché un
singolo passo della macchina (un blit che tiene il bus) dura fino a 14 ms e
il poll non può girare. Il flip va emesso **fuori** dal loop della macchina:
da un interrupt timer o da un altro core. Dettagli e opzioni nel documento
della release.

**Ritirata come default la sera stessa.** Per qualunque seduta futura
(R0472, R-WB1) ricompila così — è il comportamento di R0510-A (50 Hz, flip
immediato) con il codice di R0510-B dormiente:

```sh
cd /home/francesco/projects/Aminds
git pull
cmake -B build-rpi4-kickstart -S src/hal/rpi4 \
      -DCMAKE_TOOLCHAIN_FILE="$(pwd)/tools/rpi4-baremetal.toolchain.cmake" \
      -DAMINDS_KICKSTART_ROM=ON \
      -DAMINDS_IMAGE_NAME=r0518-bench \
      -DAMINDS_DISK_IMAGE="State of the Art (Spaceballs).adf" \
      -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF
cmake --build build-rpi4-kickstart -j4
```

**Una scelta tua, senza fretta:** per il flip asincrono serve un interrupt
timer su core 0 — con il GIC del firmware (la stessa decisione sulle fonti
che attende l'SMP Substrate) oppure con `enable_gic=0` e l'instradamento
legacy, da verificare nel datasheet BCM2711 — oppure si aspetta che la
presentazione vada su un altro core (Components on Cores), che è dove v2.1
la mette. Fino ad allora R0510-B resta parcheggiata e la banda di R0510-A
resta dichiarata.

## 3. Sedute board rimaste (quando vuoi)

- **R0472** joystick: un gamepad USB sul Pico, i criteri nel documento
  della release — oppure abbandono.
- **R-WB1** Workbench: il puntatore "busy" che resta su dopo
  scrittura-poi-lettura; cinque righe di stato con il puntatore su.
