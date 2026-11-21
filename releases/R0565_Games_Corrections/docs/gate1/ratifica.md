R0565 - GATE 1: COSA E' RATIFICATO (2026-11-22)

Le tue parole, come ricevute: "ok ratifico a priori tutto quello che avrai da richiedermi al punto 2".
Sono registrate in docs/gate0/risposte.md con i loro limiti. Coprono i testi del Gate 1 cosi' come sono
committati, finche' restano dentro le tue decisioni Q1-Q11. Sotto c'e' cosa coprono, una riga ciascuno, e poi
i cinque punti che non coprono.

RATIFICATO DALLE TUE PAROLE
1. ADR-0031 A3 (Pang): la scrittura di DSKLEN che avvia il DMA chiude il cancello WORDSYNC, anche a trasferimento
   in corso (CC-42; la tua Q7 a).
2. ADR-0022 A2 (Double Dragon, Shinobi): SDR in uscita, 16 sottoflussi del Timer A e poi SP. Timer fermo o
   one-shot: si arma lo stesso (CC-43). SPMODE a 0: la trasmissione si abbandona (CC-44). Tue Q5 a/a.
   Esclusa la CC-45: e' il punto 2 qui sotto.
3. ADR-0016 A1 (Toki): chip RAM ripetuta fino a $1FFFFF, indirizzo AND $7FFFF (CC-46; tua Q2 a). L'overlay
   della ROM resta solo a $000000 (H-M6, gia' ratificata). Gli strumenti leggono la stessa decodifica della CPU.
4. ADR-0026 A3 (Lionheart): la formula di node0072 a DDFSTOP $D8 in hires: 44 e 50 parole. node0085 e' il
   dissenso (R-DDF-D8; tua Q4 a).
5. ADR-0011 A1 (Shinobi): il PC in pila dell'address error e' "la prima parola dell'istruzione non ancora
   letta": per TST.L $0001.W a X, X+4 (CC-47; tua Q6 a). Escluso il punto 1 qui sotto.
6. ADR-0087, nuova (Last Ninja 3): l'eccezione di TRACE del 68000, D1-D7, e CC-48 (2). Esclusa la D8: e' il
   punto 5 qui sotto.
7. ADR-0040 A1 / ADR-0025 A1 (Shinobi): il bit 15 di VPOSW scrive LOF; senza LACE il flop resta; al power-on e'
   0; il campo finisce al giro di riga (C-IL6); campi di 313 righe, golden rigenerati, 49,92 Hz (tua Q3 a).
   Esclusi i punti 3 e 4 qui sotto.
8. Il documento di release, le specifiche (spec, golden, patch del Riferimento), una sola patch e un solo tag
   frozen-reference-r0565 (tua Q1 a), tre righe di seduta (tua Q9 a), Gate 2 cieco e Gate 3 su Opus (tua Q10 a).

DA SAPERE (informazione, non domande)
- D (Lionheart): la bozza del Gate 0 diceva "si legge sempre l'unita' dopo lo stop". Avrebbe cambiato anche 480
  finestre che non finiscono a $D8, tra cui lo scorrimento hires dell'AHRM $38/$D4 (da 41 a 42 parole, contro la
  formula). Il testo ratificato fa solo quello che chiedeva la tua Q4: la formula a $D8. Le altre finestre
  restano come oggi.
- E (Shinobi): per il PC in pila non serve un contatore su circa 900 letture, come diceva il Gate 0. Basta
  ricordare l'opcode dell'istruzione in corso e calcolare il PC solo quando l'errore capita.
- G (Shinobi): con la bozza del Gate 0, un programma che azzera LOF durante la riga 312 avrebbe fatto girare il
  contatore verticale senza fine. Il testo lo evita (C-IL6). E' un caso che nessun titolo misurato tocca.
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
  Se vuoi anche quelle due righe, dimmelo.

DA DECIDERE (fuori dalla ratifica a priori)
Sono scelte che le fonti lasciano aperte e che Q1-Q11 non decidono. Il Gate 3 implementa la raccomandata e la
segna "in attesa". Se rispondi diversamente cambiano solo quelle righe e i loro test. Su nessun titolo misurato
le alternative danno un risultato diverso.

1. E-1 (address error, ADR-0011 A1.4). La tua Q6 a diceva "regola di WinUAE". La domanda del Gate 0 non
   mostrava che WinUAE corregge anche il PC di MOVE in scrittura (-2/0/+2 secondo i modi) e di
   SUBX/SBCD/ADDX/ABCD/CMPM/MOVE da SR. Sono effetti della coda di prefetch del 68000, che il modello non ha.
   a) Solo le parole di questa istruzione, nell'ordine in cui si leggono. Una regola, nessuna tabella. Le
      correzioni di WinUAE restano registrate come dissenso (R-AE-PREFETCH).  [Raccomandata]
   b) Anche le due correzioni di WinUAE, come tabella.
   Perche' a: imitare l'effetto di un prefetch che il modello non ha sarebbe un numero senza meccanismo. E le
   fonti di WinUAE sono solo di grado ipotesi.

2. CC-45 (seriale del CIA, ADR-0022 A2). Un byte scritto in SDR quando la porta e' in ingresso, e poi SPMODE
   portato a 1: parte o no?
   a) No: parte solo una scrittura fatta con SPMODE gia' a 1, e si conta dal primo sottoflusso dopo la
      scrittura (WinUAE e vAmiga d'accordo).  [Raccomandata]
   b) Si': passare a uscita trasmette il byte gia' in SDR.

3. G4 (VPOSW, ADR-0040 A1). La tua Q3 diceva "al reset resta 0". L'istruzione RESET del 68000 (non
   l'accensione) cambia LOF?
   a) No: l'istruzione RESET non azzera l'orologio di Agnus nel modello (come gia' per LACE, ADR-0040 D3), quindi
      LOF resta. All'accensione resta 0.  [Raccomandata]
   b) Si': anche l'istruzione RESET riporta LOF a 0.
   Il Kickstart riscrive comunque LOF dopo il suo avvio.

4. C-IL6, caso della riga 312 (ADR-0040 A1). Un programma azzera LOF mentre il campo e' gia' sulla riga 312.
   a) La riga 312 finisce e il campo si chiude li' (313 righe); il successivo e' di 312.  [Raccomandata]
   b) Altro: il contatore che prosegue oltre (cosi' potrebbe fare un confronto di uguaglianza nel chip vero),
      senza alcuna prova.
   Perche' a: e' l'unica che non fa correre il contatore senza fine.

5. CC-48 (1) (trace, ADR-0087 D8). Un'istruzione tracciata che salta a un indirizzo dispari (JMP o RTS).
   a) Niente trace: l'istruzione e' "interrotta dall'address error" del prelievo successivo (UM 6.3.8, letto
      cosi'), e l'address error arriva come oggi.  [Raccomandata]
   b) Prima il trace, poi l'address error al ritorno.
