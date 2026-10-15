# R0546, seduta (b): il kernel finale del "flip core" — il tuo giudizio dell'immagine, il controllo e l'Oracolo sulla scheda (quando vuoi, circa 45 minuti) — scritto il 2026-10-15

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
