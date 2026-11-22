R0565 - GATE 1: COSA E' RATIFICATO (2026-11-22)

Le tue parole, come ricevute: "ok ratifico a priori tutto quello che avrai da richiedermi al punto 2".
Sono registrate in docs/gate0/risposte.md con i loro limiti. Coprono i testi del Gate 1 cosi' come sono
committati, finche' restano dentro le tue decisioni Q1-Q11. Sotto c'e' cosa coprono, una riga ciascuno, e poi
i cinque punti che non coprono, ora decisi da te.

(Aggiornato il 2026-11-22, dopo il Gate 2 cieco, tentativo 1: le correzioni del Gate 2 non cambiano nessuna regola
e sono in docs/gate2/response_1.md. La convenzione C-IL6 ora si chiama C-IL7, perche' il nome C-IL6 era gia'
stato usato da R0431. Non resta nessun punto da decidere.)

RATIFICATO DALLE TUE PAROLE
1. ADR-0031 A3 (Pang): la scrittura di DSKLEN che avvia il DMA chiude il cancello WORDSYNC, anche a trasferimento
   in corso (CC-42; la tua Q7 a).
2. ADR-0022 A2 (Double Dragon, Shinobi): SDR in uscita, 16 sottoflussi del Timer A e poi SP. Timer fermo o
   one-shot: si arma lo stesso (CC-43). SPMODE a 0: la trasmissione si abbandona (CC-44). Tue Q5 a/a.
   La CC-45 l'hai decisa tu (punto 2 qui sotto).
3. ADR-0016 A1 (Toki): chip RAM ripetuta fino a $1FFFFF, indirizzo AND $7FFFF (CC-46; tua Q2 a). L'overlay
   della ROM resta solo a $000000 (H-M6, gia' ratificata). Gli strumenti leggono la stessa decodifica della CPU. (Gate 2: WinUAE mette la ROM fino a $1FFFFF
   mentre l'overlay e' attivo; e' registrato come dissenso, R-CHIP-OVL. La regola non cambia.)
4. ADR-0026 A3 (Lionheart): la formula di node0072 a DDFSTOP $D8 in hires: 44 e 50 parole. node0085 e' il
   dissenso (R-DDF-D8; tua Q4 a).
5. ADR-0011 A1 (Shinobi): il PC in pila dell'address error e' "la prima parola dell'istruzione non ancora
   letta": per TST.L $0001.W a X, X+4 (CC-47; tua Q6 a). Il prelievo a indirizzo dispari resta come oggi,
   fuori da R0565 (R-AE-FETCHPC). Il punto E-1 l'hai deciso tu (punto 1 qui sotto).
6. ADR-0087, nuova (Last Ninja 3): l'eccezione di TRACE del 68000, D1-D7, e CC-48 (2). La D8 l'hai decisa tu (punto 5 qui sotto).
7. ADR-0040 A1 / ADR-0025 A1 (Shinobi): il bit 15 di VPOSW scrive LOF; senza LACE il flop resta; al power-on e'
   0; il campo finisce al giro di riga (C-IL7); campi di 313 righe, golden rigenerati, 49,92 Hz (tua Q3 a).
   I punti 3 e 4 li hai decisi tu (qui sotto).
8. Il documento di release, le specifiche (spec, golden, patch del Riferimento), una sola patch e un solo tag
   frozen-reference-r0565 (tua Q1 a), tre righe di seduta (tua Q9 a), Gate 2 cieco e Gate 3 su Opus (tua Q10 a).

DA SAPERE (informazione, non domande)
- D e la regola di A1 (R0465, Gate 2 tentativo 2, C-1): quando ratificasti A1 ($3C/$D0 = 40 parole), lo scambio
  poggiava su quattro gambe. Una era che il manuale stesso "si correggeva" a $18/$D8 (49 parole). Con A3, a $D8 vale la
  formula (50) e quella gamba cade. Restano le altre: il Workbench del Kickstart disegnato senza taglio, le 40 parole
  per riga misurate, l'aritmetica di node02CD, gli emulatori. La regola di A1 non cambia e non c'e' niente da
  decidere: i testi ora nominano le ragioni che restano.
- D (Lionheart): la bozza del Gate 0 diceva "si legge sempre l'unita' dopo lo stop". Avrebbe cambiato anche 480
  finestre che non finiscono a $D8, tra cui lo scorrimento hires dell'AHRM $38/$D4 (da 41 a 42 parole, contro la
  formula). Il testo ratificato fa solo quello che chiedeva la tua Q4: la formula a $D8. Le altre finestre
  restano come oggi.
- E (Shinobi): per il PC in pila non serve un contatore su circa 900 letture, come diceva il Gate 0. Basta
  ricordare l'opcode dell'istruzione in corso e calcolare il PC solo quando l'errore capita.
- G (Shinobi): con la bozza del Gate 0, un programma che azzera LOF durante la riga 312 avrebbe fatto girare il
  contatore verticale senza fine. Il testo lo evita (C-IL7). E' un caso che nessun titolo misurato tocca.
- La scheda, con 313 righe (specs/pacing_313.md): nessuna modifica al codice della scheda.
  - Il ritmo si conta sui colour clock totali.
  - La regola L e' a finestre di 5 s di tempo Amiga.
  - L'audio va a 64 colour clock per coppia.
  - La riga 312 e' fuori dall'area mostrata.
  - Oggi si salta un campo ogni 12,4 s; dopo se ne ripete uno ogni 12,6 s. Non e' un difetto nuovo.
  - Sulla scheda la prova e' "aw: fields=249/250" invece di 250/251.
- NOTA sulla seduta: con G cambiano tutti i titoli. La tua regola "salta i titoli uguali a una versione gia'
  passata sulla scheda", da sola, non salterebbe State of the Art e Capricorn One, e a R0563 le loro righe si
  erano tenute per questo. Resta la tua Q9 a (tre righe), che e' la decisione specifica e piu' recente.
  La tua risposta: "a: tre righe (Recommended)".

DECISO DA TE (2026-11-22, docs/gate0/risposte.md, come ricevuto)
Erano le cinque scelte che le fonti lasciano aperte e che Q1-Q11 non decidevano. Ognuna e' ora nei testi come
decisa, con le tue parole.

1. E-1 (address error, ADR-0011 A1.4): solo le parole di questa istruzione; le correzioni di prefetch di WinUAE
   restano dissenso (R-AE-PREFETCH). Tua risposta: "a: solo questa istruzione (Recommended)".
2. CC-45 (seriale del CIA, ADR-0022 A2): parte solo una scrittura di SDR fatta con SPMODE gia' a 1, e si conta dal
   primo sottoflusso dopo la scrittura. Tua risposta: "a: tutte raccomandate (Recommended)".
3. G4 (VPOSW, ADR-0040 A1): LOF e' 0 solo all'accensione; l'istruzione RESET lo lascia com'e'.
   Tua risposta: "a: solo l'accensione (Recommended)".
4. C-IL7, caso della riga 312 (ADR-0040 A1): se LOF si azzera durante la riga 312, la riga finisce e il campo si
   chiude li' (313 righe). Tua risposta: "a: tutte raccomandate (Recommended)".
5. CC-48 (1) (trace, ADR-0087 D8): un'istruzione tracciata che salta a un indirizzo dispari non fa trace; l'address
   error arriva come oggi. Tua risposta: "a: tutte raccomandate (Recommended)".

DA DECIDERE (fuori dalla ratifica a priori)
Niente. Le correzioni del Gate 2 (tentativo 1) sono tutte di testo o di test e non cambiano nessuna regola A-G.
In particolare il PC in pila dell'address error di PRELIEVO (salto a un indirizzo dispari) resta quello di oggi,
fuori da R0565: la tua Q6 riguardava solo gli accessi ai dati. La differenza dal manuale e' dichiarata e
registrata (R-AE-FETCHPC).
