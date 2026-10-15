# BOZZA - scheda della seduta di accettazione (Oracolo sulla scheda, due avvii) - da rifinire a R0546

**Stato: BOZZA, non è la scheda.** Per la tua risposta A4 (b) ("R0544 A-Q1: A1 a; A2 a; A3 a; A4 b; A5 sì in blocco.") le sedute di accettazione si fanno **sull'immagine finale di R0546**: questa pagina è scritta adesso e **sarà rifinita e inserita in `NEXT_BENCH_SITTING.md` a R0546**, per il commit di R0546 (le immagini, i nomi dei file, i sha256, il comando esatto). Qui non c'è nessuna immagine pronta: la ricetta (`tests/target/build_hash_images.sh <commit>`) le costruisce a R0546. Non tocco `NEXT_BENCH_SITTING.md` adesso. La validazione sulla scheda è di Francesco soltanto (CLAUDE.md): la sessione si ferma alla seduta.

## Che cosa e perché
La scheda calcola, con Denise sul core 1, quello che calcola l'host, ora anche su *Capricorn One* e *Workbench 1.3* (su *State of the Art* l'avevamo già visto a R0542). **Due avvii a freddo**, circa 3.100 quadri ciascuno (circa un minuto e mezzo di cattura), circa 10 minuti in tutto. **Dichiarato:** si vede il primo minuto di ciascun titolo, non la fase pesante ("scheda: primo minuto").

## Immagini pronte (le costruisce la sessione, a R0546)
Tabella da riempire a R0546: avvio 1 *Capricorn One*, avvio 2 *Workbench 1.3*; il kernel da copiare come `kernel8.img`; byte; sha256; disco; nome della cattura; "fermati a 3.100 righe `[BH]`". L'ordine conta: prima *Capricorn One*, poi *Workbench 1.3*.

## Collegamenti
RX dell'adattatore su GPIO14 (pin 8), masse comuni, HDMI come sempre; niente Pico, tastiera, mouse o joystick. **La SD:** in `/aminds/disks/` solo il disco dell'avvio, con il nome esatto (`Capricorn One (Cydonia).adf`, poi `Wb13_1.adf`); gli altri nella cartella `parcheggio`. Firmware `start4.elf` del 18/06/2026 senza `armstub*.bin` (conferma a parole tue, riportate così come sono). `config.txt` invariato.

## Per ogni avvio
1. Copia il kernel giusto.
2. Apri picocom (115200, `/dev/ttyUSB0`) salvando con il nome della tabella (le righe di picocom le tolgono gli strumenti: tua decisione "D1 a").
3. `watch -n 5 "grep -ac '^\[BH\]' <cattura>"`.
4. Avvio a freddo (stacca, 5 secondi, riattacca, cronometro). Non toccare niente.
5. Fermati a **almeno 3.100** righe `[BH]` oppure a **205 secondi**; stacca; chiudi la cattura.

## Che cosa è normale
Una riga `[SMP] cores 1-3 arrived 3/3 ... core0-fp=ok`; righe `[BH]` e `[BF]`; in coda alla riga di stato ` cores: kind=h ...`; l'ultima riga può essere tagliata dallo spegnimento (tua decisione "riga tagliata: a.").

## Fermati e dimmelo, non ripetere
`FATAL`, `WARNING`, `[FAIL]`, un blocco, una cattura vuota o ferma a `[BOOT] 3`, la riga `[SMP]` mancante. Si ripete solo su indicazione (un byte perso, il disco o il kernel sbagliato).

## La regola esatta (ADR-0083 D2) e in parole semplici
Per ogni avvio: il confronto con l'host dice `PASS` su **almeno 3.000 quadri**, le righe `[BF]` uguali (al più 2 "non confrontate"), nessun `FATAL` né `WARNING`, il banner con `smp-cores=on` e `board-hash=on id=<il commit>` pulito. Meno di 3.000 quadri a 205 secondi è un fallimento "di tempo" (*Workbench 1.3* non ha mai girato con l'immagine hash), non si aggiusta. Una differenza di hash o un blocco: mi fermo e ti dico, non ripeto. Il verdetto lo stampa `tests/host/board_oracle_rule.py` (e lo rilegge un secondo lettore).

## Dopo
Dischi rimessi; catture in `logs/`; conferma del firmware; e (non si giudica) se lo schermo o l'audio sono sembrati diversi.

*Insieme a questa seduta, a R0546, servono anche i 3 avvii dell'immagine nuova sui tre titoli e un avvio fresco dell'immagine "prima del flip" nello stesso giorno (la lettura della velocità, D1.9): circa 25-40 minuti in tutto, una stima.*
