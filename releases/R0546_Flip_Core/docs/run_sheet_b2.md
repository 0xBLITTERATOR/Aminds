# R0546, seduta (b) ripetuta: il kernel finale del "flip core" con la correzione D9 — il tuo giudizio dell'immagine, il controllo e l'Oracolo sulla scheda (quando vuoi, circa 45 minuti) — scritto il 2026-10-31

> **Nota del 2026-10-31, prima della seduta (richiesta di Francesco: «ripulissi e cancellassi tutte le build vecchie e che da oggi in poi tutte le build che fai vengano distribuite sempre dentro la stessa directory»).** I nove kernel di questo foglio sono stati copiati, con gli stessi byte (sha256 verificati, `SHA256SUMS` accanto), in `/home/francesco/aminds-target-images/` come `kernel8-r0546-c<N>-<kernel>-<titolo>.img`; l'albero di build `build-r0546-b2/` è stato spostato in `/home/francesco/aminds-build/r0546-b2/` (gli strumenti H restano in `build-r0544-cmp/` lì dentro). Ogni altra build dei due alberi di lavoro è stata cancellata. I percorsi più sotto vanno letti così; la copia in `NEXT_BENCH_SITTING.md` su `main` porta già quelli nuovi.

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
4. **i kernel sono nuovi e stanno in una cartella nuova**, `build-r0546-b2/`. **Non usare i kernel del 15 ottobre** (quelli in `build-r0546-f-sota/` ecc., senza `b2`): sono quelli che si bloccano.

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

**Si riconoscono dal banner** (la prima riga della cattura): F ha `r0546-bench-f` e ` flip-core=on flip-cut=on`; S ha `r0546-bench-s` e niente `smp-cores`; H ha `r0544-bench-h` e ` board-hash=on id=62c539464045…`; G ha `r0546-bench-g` e ` flip-core=on` senza `flip-cut`. **Il kernel F di oggi e quello del 15 ottobre hanno lo stesso nome e lo stesso banner**: si distinguono dalla cartella (`build-r0546-b2/`), dallo sha256 e, nella cattura, dalla riga `[R0546] flip core: started (nbuf=5 cut=1 phi=-6112 m=1000)` (quello vecchio diceva `phi=-4907`).

| avvio | kernel | titolo | da copiare come `kernel8.img` | byte | sha256 (inizio) | disco in `/aminds/disks/` | cattura (in `logs/`) | fermati a |
|---|---|---|---|---|---|---|---|---|
| **1** | **F** | State of the Art | `/home/francesco/projects/r0546-gate3-wt/build-r0546-b2/build-r0546-f-sota/kernel8.img` | 933076 | `adc969dca5dd9404…` | `State of the Art (Spaceballs).adf` | `r0546_c1_f_sota.log` | **`t=260`** |
| **2** | **F** | Capricorn One | `/home/francesco/projects/r0546-gate3-wt/build-r0546-b2/build-r0546-f-capricorn/kernel8.img` | 933060 | `10a821b3697ee4ca…` | `Capricorn One (Cydonia).adf` | `r0546_c2_f_capricorn.log` | **`t=205`** |
| **3** | **F** | Workbench 1.3 | `/home/francesco/projects/r0546-gate3-wt/build-r0546-b2/build-r0546-f-wb13/kernel8.img` | 933028 | `5564ebd95517f447…` | `Wb13_1.adf` | `r0546_c3_f_wb13.log` | **`t=200`** |
| | | **qui scrivi le tue risposte (sotto) prima di andare avanti** | | | | | | |
| **4** | **S** | State of the Art | `/home/francesco/projects/r0546-gate3-wt/build-r0546-b2/build-r0546-s-sota/kernel8.img` | 913188 | `fc7da63a968b5406…` | `State of the Art (Spaceballs).adf` | `r0546_c4_s_sota.log` | **`t=180`** |
| **5** | **S** | Capricorn One | `/home/francesco/projects/r0546-gate3-wt/build-r0546-b2/build-r0546-s-capricorn/kernel8.img` | 913180 | `3da90bee416a0b10…` | `Capricorn One (Cydonia).adf` | `r0546_c5_s_capricorn.log` | **`t=205`** |
| **6** | **S** | Workbench 1.3 | `/home/francesco/projects/r0546-gate3-wt/build-r0546-b2/build-r0546-s-wb13/kernel8.img` | 913140 | `9d6e494e612f68c0…` | `Wb13_1.adf` | `r0546_c6_s_wb13.log` | **`t=200`** |
| **7** | **H** | Capricorn One | `/home/francesco/projects/r0546-gate3-wt/build-r0546-b2/build-r0544-h-capricorn/kernel8.img` | 941928 | `77eecaf595330030…` | `Capricorn One (Cydonia).adf` | `r0546_c7_h_capricorn.log` | **3.100 righe `[BH]`** (o `t=205`) |
| **8** | **H** | Workbench 1.3 | `/home/francesco/projects/r0546-gate3-wt/build-r0546-b2/build-r0544-h-wb13/kernel8.img` | 941896 | `32443646899412bd…` | `Wb13_1.adf` | `r0546_c8_h_wb13.log` | **3.100 righe `[BH]`** (o `t=205`) |
| **9** (facoltativo) | **G** | State of the Art | `/home/francesco/projects/r0546-gate3-wt/build-r0546-b2/build-r0546-g-sota/kernel8.img` | 933068 | `f1605adc1c3ef2fa…` | `State of the Art (Spaceballs).adf` | `r0546_c9_g_sota.log` | **`t=180`** |

**Gli sha256 completi** (prima di copiare un kernel, **controllalo** con `sha256sum <file>`: il kernel F di oggi e quello del 15 ottobre sono quasi uguali; sono anche in `releases/R0546_Flip_Core/tests/target/bench_images_r0546.txt`):

- `build-r0546-b2/build-r0546-f-sota`: 933076 byte, `adc969dca5dd9404d705374051e3fc9f2c07b420c20a846a7bd51e87bb953d4f`
- `build-r0546-b2/build-r0546-f-capricorn`: 933060 byte, `10a821b3697ee4cac21e00749844cb451eb7795d6dc79b375aa3570b909a15c8`
- `build-r0546-b2/build-r0546-f-wb13`: 933028 byte, `5564ebd95517f447b117c139e699264527ec6ef5192eaec41c8999cabf21cb85`
- `build-r0546-b2/build-r0546-s-sota`: 913188 byte, `fc7da63a968b54069d55257d9538b97fb9edfd9646858cae1007bfddd083db6d`
- `build-r0546-b2/build-r0546-s-capricorn`: 913180 byte, `3da90bee416a0b10764b0a31ccd8379de61c7d80d00cf38d5ad5c4dd5242423c`
- `build-r0546-b2/build-r0546-s-wb13`: 913140 byte, `9d6e494e612f68c0f81b49dc3f9525556b36f11b23c1e0b6b5283dac95ed5e51`
- `build-r0546-b2/build-r0544-h-capricorn`: 941928 byte, `77eecaf5953300301adb6d27a913729927fb876183c53a179de75525e957f08b`
- `build-r0546-b2/build-r0544-h-wb13`: 941896 byte, `32443646899412bdc7749188b432dc6499e671f927a9c8854213253ca62c96f7`
- `build-r0546-b2/build-r0546-g-sota` (facoltativo): 933068 byte, `f1605adc1c3ef2fac4d33e407615eeff082fe7afbf0b6ee7b6fdc0f41b41eef3`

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

**Poi io lancio sul PC** (non serve che tu faccia niente): il confronto dei due avvii H con l'host (`tools/board_compare_exit.sh`, con gli strumenti costruiti dalla stessa ricetta di R0544 in `build-r0546-b2/build-r0544-cmp`), poi le due letture indipendenti della regola (Python e Perl, devono dare la stessa riga finale), con le tue risposte copiate parola per parola nel file `statement.txt`:

```sh
REFEXPORT_NEW=/home/francesco/projects/r0546-gate3-wt/build-r0546-b2/build-r0544-cmp/refexport_new ORACLE=/home/francesco/projects/r0546-gate3-wt/build-r0546-b2/build-r0544-cmp/oracle \
  bash tools/board_compare_exit.sh logs/r0546_c7_h_capricorn.log /home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom "/home/francesco/Amiga_Floppy/Capricorn One (Cydonia).adf" > logs/r0546_c7_h_capricorn.cmp.out
#   (lo stesso per r0546_c8_h_wb13 con Wb13_1.adf; e tests/check_cores_log_grammar.sh su ogni cattura H > .gram.out)
python3 -I -B releases/R0546_Flip_Core/tests/host/flip_sitting_rule.py logs/r0546_c{1_f_sota,2_f_capricorn,3_f_wb13,4_s_sota,5_s_capricorn,6_s_wb13}.log \
  --statement statement.txt --oracle logs/r0546_c7_h_capricorn.{log,cmp.out,gram.out} logs/r0546_c8_h_wb13.{log,cmp.out,gram.out} \
  --h-id 62c539464045b701b1499b4ab0c6c9ef67e50bfe --images releases/R0546_Flip_Core/tests/target/bench_images_r0546.txt --commit 8ca283b1 --speedup [--g logs/r0546_c9_g_sota.log]
bash releases/R0546_Flip_Core/tests/host/flip_sitting_rule_2.sh  (gli stessi file)
```

**Durata:** circa 45 minuti in tutto (tre avvii F da 3,5–4,5 minuti, tre S da 3,5–4,5, due H da circa 2 minuti, più i cambi di scheda; il facoltativo circa 3,5 minuti).
