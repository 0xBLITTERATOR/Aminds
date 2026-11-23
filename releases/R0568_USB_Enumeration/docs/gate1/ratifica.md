R0568 (P3 di Native USB Input, l'enumerazione USB sul core 3) - GATE 1: COSA RATIFICHI (2026-11-23)
=================================================================================================

Te lo porto dopo il Gate 2 cieco (Opus). Se il Gate 2 cambia un testo, questo foglio si aggiorna prima che tu lo veda.

Aggiornato dopo il primo Gate 2 cieco (BLOCCATO su quattro citazioni, B-1 a-d, piu' quindici condizioni e tredici note,
tutte applicate nella revisione 2; docs/gate2/response_1.md). L'architettura e' giudicata sana. Cambiano le righe 4, 6,
8, 9, 10, 13, 15; e' nuova la riga 17. Due righe toccano cose gia' tue: la 9 (un pezzo di P4 portato in P3) e la 17 (una
tua regola dell'ADR-0075); la 6 la toccava gia'.

Aggiornato dopo il secondo Gate 2 cieco (BLOCCATO su due correzioni, B2-1 e B2-2, piu' sette condizioni e otto note,
tutte applicate nella revisione 3; docs/gate2/response_2.md). Il disegno non cambia. Cambiano le righe 8, 10, 13, 14,
15 e il "DA DECIDERE"; e' nuova la riga 18. La riga 13 ora elenca TUTTE le righe della tabella dell'ADR-0090 che
modificano una tua regola gia' ratificata (non sono solo "note datate"). Si fa ora una terza verifica cieca, ristretta,
prima che tu ratifichi.

Aggiornato dopo il terzo Gate 2 cieco (BLOCCATO su una correzione, B3-1, piu' sei condizioni e sei note, tutte applicate
esattamente come le chiede la revisione; docs/gate2/response_3.txt). Cambiano le righe 13, 15, 18 e il "DA DECIDERE":
la riga 13 conta ora NOVE righe della tabella che cambiano tue regole (si aggiunge la 4b). Basta un controllo meccanico
di quelle righe prima che tu ratifichi.
Le tue decisioni gia' prese valgono e non si richiedono: "decisione b", Q1-Q10 "tutte raccomandate", la Roadmap v2.3 e
N1-N7, D1 a e D2 a di R0566, l'ADR-0088, l'ADR-0034 A2, l'ADR-0089 con D1 a, e per questa release D1 "A" e D2 "a: sì, una
visita sola (Recommended)"; "ok avvia automaticamente e non chiedermi conferma", "Ok parallelizza tutto il possibile",
"dobbiamo ridurre al minimo e all'essenziale i run sulla board".

COSA RATIFICHI, UNA RIGA CIASCUNO (le righe "SCELTA DELLA SESSIONE" le puoi cambiare: il testo dice cosa cambierebbe)
1. ADR-0090 (docs/adr_0090_draft.md): il core 3 legge l'USB del Pi in un'immagine di ricerca spenta di serie: trova
   l'hub dentro il VL805, poi tastiera, mouse e joystick dietro di lui, li vede attaccare e staccare, e conta i loro
   messaggi senza passarli ancora all'Amiga (il filo virtuale e' P4).
2. ADR-0088 Addendum A1 (docs/adr_0088_a1_draft.md): la riga che la tua D1 "A" chiede, la specifica USB 3.2 (rev. 1.1,
   fissata per sha256) fonte primaria SOLO per la sezione 8.9, il formato del Route String.
3. L'opzione AMINDS_USB_HOST, spenta di serie: le immagini di serie (e quella della sonda di R0567) restano identiche byte
   per byte. SCELTA DELLA SESSIONE: il nome, e i sei rifiuti (niente sonda, niente immagine hash, nessun altro strumento
   di ricerca nella stessa immagine).
4. SCELTA DELLA SESSIONE: la divisione del lavoro. Il core 0, all'avvio, accende il PCIe, sveglia il VL805 con la stessa
   regola della S1 e poi passa al core 3 l'indirizzo del controller con una sola scrittura; dal primo accesso in poi il
   controller e' solo del core 3. Il core 0 non tocca mai i registri del controller; solo la configurazione PCIe, per
   spegnerlo (riga 10).
5. Le regole del core 3, U1-U12, controllate sul file dell'immagine con i loro mutanti, come quelle di Denise e del core
   2: un solo ingresso in assembly, solo codice suo, niente stampa, niente mailbox, niente indirizzi delle periferiche,
   lo stack sotto 4 KiB. SCELTA DELLA SESSIONE: l'elenco esatto.
6. SCELTA DELLA SESSIONE, e cambia una regola del 2026-10-09 (ADR-0074, "niente event stream" sui core secondari): il
   core 3 dorme tra un giro e l'altro e si sveglia ogni 76 microsecondi con il timer del processore (un "event stream"
   solo suo, solo nelle immagini USB; non e' un interrupt; la sessione azzera anche il bit che, su alcuni processori,
   renderebbe la sveglia 256 volte piu' lenta, cosi' il ritmo e' quello giusto in ogni caso). L'alternativa, scritta nel testo, e' il core 3 che gira a
   vuoto guardando l'orologio, come gia' fa il core 2: consuma e scalda di piu'. Se preferisci l'alternativa, dimmelo:
   cambia solo il ritmo, niente altro.
7. SCELTA DELLA SESSIONE: la memoria del controller resta come la tua D1 a di R0567 (memoria con la cache, pulita a mano
   a ogni passaggio), estesa ai contesti e ai buffer dei dispositivi; 8 dispositivi al massimo (hub compresi), 724 KiB nell'immagine USB.
8. SCELTA DELLA SESSIONE: l'ordine dei passi per un hub (prima lo si configura, poi si legge il suo descrittore, poi lo
   si dichiara al controller), l'unico ordine che rispetta insieme le due specifiche; se l'ultimo passo fallisce, all'hub
   non si manda piu' niente e lo si lascia; un solo TT per hub; e dietro un hub con piu' di 14 porte non si enumera
   niente (nessun hub di oggi ne ha piu' di 4: cosi' P3 e' d'accordo con la specifica xHCI comunque la si legga).
9. SCELTA DELLA SESSIONE, e SPOSTA UN PEZZO DI P4 IN P3: la Roadmap v2.3 (che hai approvato) mette "interrupt IN" nella
   riga di P4. Qui P3 ne prende la meta' di trasporto: per ogni tastiera, mouse e joystick un trasferimento sempre in
   attesa, contato e non decodificato, che non arriva all'Amiga; la decodifica e il filo virtuale restano a P4. Il motivo:
   la S2 e' l'unica lettura sulla scheda prima di P4, ed e' l'unico modo di vedere se il TT dell'hub porta questi
   messaggi prima di costruirci sopra la tastiera. Se non lo vuoi, dimmelo: in P3 restano solo gli hub, e la S2 non dice
   niente del TT. Piu' una sola richiesta del descrittore HID, per vedere sulla scheda se il Competition Pro sparisce
   come sul Pico (se sparisce, non glielo si chiede piu').
10. SCELTA DELLA SESSIONE: gli errori e i distacchi: un nuovo tentativo per passo, poi il dispositivo si lascia e si
   scrive nel log; se il controller va in errore grave si ferma e il core 0 gli toglie l'accesso alla RAM; e il core 0 lo
   fa anche se il core 3 va in errore o smette di girare (non conta piu' i suoi giri per due finestre), perche' allora il
   core 3 non puo' dirlo lui (solo se il core 3 e' davvero partito: se il controller non e' mai stato acceso non c'e'
   niente da spegnere); se il collegamento PCIe e' giu', lo fa appena torna su (scritto: fra il ritorno del collegamento
   e la riga di stato successiva, al massimo 5 secondi, il controller puo' ancora accedere alla RAM). Se un dispositivo
   va lasciato mentre e' ancora all'indirizzo 0, prima si spegne la sua porta, poi si passa al successivo, cosi' non
   restano mai due dispositivi all'indirizzo 0. Nessun riavvio del controller (R-USB-REINIT).
11. SCELTA DELLA SESSIONE: il log. Il core 3 non stampa mai: scrive i suoi eventi in una coda, e il core 0 li stampa a
   ogni riga di stato, al massimo 512 byte ogni 5 secondi, senza mai riempire la UART.
12. La regola L sul core 0 non si muove: il lavoro del core 0 per riga non cambia, e lo provo sul PC prima della seduta
   (l'immagine di serie identica, e la forma della funzione del core 0 confrontata con quella di base 8d83b210). Se la
   forma cambiasse nell'immagine USB, la regola L su Spooky Town in quello stesso avvio diventa un criterio, come hai
   deciso per D-A3.8: nessun avvio in piu'.
13. La tabella in fondo all'ADR-0090. NOVE SUE RIGHE CAMBIANO TUE REGOLE GIA' RATIFICATE (sono modifiche, non note):
   riga 1, ADR-0079 D1.3 ("i core 2 e 3 restano fermi": il core 3 lavora, nelle immagini USB);
   riga 2, ADR-0084 D1.1 ("il core 3 resta fermo": lo stesso);
   riga 4, ADR-0074 D8.1-D8.2 ("niente C su un core secondario": C sul core 3, nelle immagini USB);
   riga 4a, ADR-0074 D3 passo 9 ("niente event stream": la riga 6 qui sopra) e D8.3 (l'elenco di cio' che sveglia un
   core secondario: si aggiunge l'event stream del core 3);
   riga 4b, ADR-0081 D2.2 ("l'unico wfe fuori dalle routine di attesa e' quello del worker di Denise": nelle immagini
   USB ce ne sono anche due del core 3);
   riga 5, ADR-0084 D3.5 (l'elenco chiuso di chi usa il mailbox: un chiamante in piu' all'avvio, solo il notify);
   riga 7, ADR-0089 D3 (le due voci della MMU "solo nell'immagine della sonda": anche nell'immagine USB);
   riga 9, ADR-0089 D6.3 (la funzione del mailbox della sonda "solo con l'opzione della sonda": anche con quella USB);
   riga 11, ADR-0075 D5 (le celle di due righe: la riga 17 qui sotto).
   Le altre righe sono note datate e non cambiano regole: ADR-0079 D3 W1, ADR-0081 D10.7, ADR-0089 D1.2, D4 e D8.4,
   ADR-0034 A2.4, ADR-0088 (i quattro file USB 2.0 dovuti: letti, una sola regola nuova), ADR-0074 D4.5, R-PRES-CORE3.
14. La specifica (specs/usb_host.md): le sequenze passo per passo, le prove sul PC con un controller e un hub simulati
   (32 scenari), i mutanti, la prova byte per byte, i controlli esistenti modificati dove vivono, il formato del log e il
   programma che lo legge.
15. La seduta S2 (docs/gate1/sitting_plan.md): UN SOLO AVVIO con Spooky Town; tastiera nella presa nera in alto, mouse
   nella blu in alto, joystick nella nera in basso, poi staccato e riattaccato nella blu in basso; tu dici solo "demo
   come sempre si/no". Se la S1 fallisce, la tua D2 (a): un secondo avvio nella visita della correttiva, solo dopo
   "[USBP] RESULT PASS"; e perche' quel caso funzioni davvero, una regola scritta prima: l'immagine si costruisce su
   quello che la S1 ha confermato e su quello che la correttiva cambia. Il segno "[USBP] RESULT PASS" del primo avvio NON
   basta da solo: le ipotesi non entrano nel RESULT della sonda (si puo' avere RESULT PASS con un'ipotesi smentita).
   Per questo il programma legge anche il primo avvio, e se il secondo fallisce proprio sul pezzo di un'ipotesi che il
   primo ha smentito, il risultato e' VOID (non e' una lettura di P3, non si ripete in quella visita, P3 si ricostruisce;
   la riga VOID scrive anche il guasto di P3, cosi' non si nasconde niente). Se fallisce su pezzi confermati, e' un FAIL
   vero. E vale anche per le conseguenze: se l'ipotesi smentita spegne il controller (per esempio troppo pochi posti per i
   dispositivi), anche le regole che hanno bisogno del controller acceso o dell'hub (il core 3 che gira, l'hub, i tre
   dispositivi, lo stacco e il riattacco) diventano VOID, non FAIL.
16. L'ordine: il Gate 3 parte solo dopo che R0567 e' unito a main e la S1 e' letta; ogni scelta che poggia su
   un'ipotesi della S1 e' segnata [P2:Hn] e viene riletta li', prima di costruire l'immagine della S2.

17. SCELTA DELLA SESSIONE, e CAMBIA UNA TUA REGOLA GIA' RATIFICATA (ADR-0075 D5, 2026-10-10: "una cella sono due righe
   da 64 byte, che appartengono a una sola coppia scrittore/lettore"; l'ADR-0084 l'aveva gia' cambiata per una sola
   cella, quella del core 2). Qui la cambia per quattro celle dell'USB: ctl (128 byte), stat (384), logw (8.320, la coda
   del log) e logr (128). Ognuna resta di una sola coppia scrittore/lettore, allineata a 128 byte, senza nient'altro
   dentro; sono solo piu' lunghe di due righe. Solo nelle immagini USB.
18. SCELTA DELLA SESSIONE: i tempi d'attesa dei comandi USB sono quelli della specifica USB 2.0, contati per ogni
   pacchetto di dati (50 ms per pacchetto verso un hub, 500 ms verso gli altri dispositivi, poi 50 ms per la conferma),
   invece di un tempo unico per tutto il trasferimento, che con pacchetti piccoli sarebbe stato troppo corto; e con un
   tetto di 10 secondi per trasferimento (il doppio dei 5 secondi che la specifica da' come limite generale), perche' nel
   caso peggiore il conto per pacchetto arriverebbe a oltre due minuti e bloccherebbe la coda dei dispositivi.

DA DECIDERE: niente (oltre alla ratifica qui sopra; le righe 3-11, 17 e 18 sono scelte della sessione che puoi
cambiare). Cambiano cose gia' tue: la riga 9 (la riga di P4 della Roadmap) e le nove righe della tabella elencate alla
riga 13 (righe 1, 2, 4, 4a, 4b, 5, 7, 9 e 11 della tabella); due di esse sono spiegate qui a parte: la riga 4a e' la riga 6
di questo foglio (ADR-0074, "niente event stream", 2026-10-09), la riga 11 e' la riga 17 (ADR-0075 D5, 2026-10-10).

Per rispondere: "R0568: ratifico ADR-0090 e A1" (oppure nomina le righe che cambi, per esempio "6: spin"). Dopo: il
Gate 3 su Opus, quando R0567 e' unito a main e la S1 e' letta; poi le prove sul PC; poi ti preparo l'immagine e la
tabella, e mi fermo.
