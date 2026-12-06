# R0581 — la domanda di ratifica (versione finale, 2026-12-06)

Il testo di `domanda_ratifica_r3.txt`, scritto dopo il controllo `question_check_ratifica.txt` (3 affermazioni FALSE e 6 imprecise, tutte corrette) e il secondo giro del Gate 2 (MA-R2-2, m-R2-3, m-R2-4). La versione breve è quella che gli viene posta.

```
R0581 (tutte le righe) - la domanda di ratifica, REVISIONE 3 della specifica (2026-12-06)
=========================================================================================

BOZZA FINALE (r3). Sostituisce docs/gate2/domanda_ratifica.txt (revisione 2, non modificato: resta come storia). Non ancora posta a Francesco: la ricontrolla un agente nuovo (la sua regola del 2026-11-25) prima che gli arrivi.
Corregge tutte le voci FALSE e le LOOSE importanti e le omissioni di docs/gate2/question_check_ratifica.txt (F1-F5, O1-O8) e MA-R2-2 / m-R2-3 / m-R2-4 del Gate 2 secondo giro.
Modello: Sonnet 5.5. Le fonti di ogni cifra sono in fondo, in "Note per il controllo". I percorsi sono sotto releases/R0581_Full_Height/.
Parole usate: "riga" = una riga dell'Amiga (64 microsecondi); "righe dell'immagine" = il doppio, perche' ogni riga Amiga ne occupa due sullo schermo; "campo" = una schermata, 1/50 di secondo (20 millisecondi).

======================================================================
VERSIONE BREVE (AskUserQuestion)
======================================================================

Domanda:
"R0581 (tutte le righe): ratifichi l'emendamento A6 (punti 1-10) e rispondi a Q-1? La TV mostra le righe 29-312 (284 invece di 256) in un quadro di 572 righe con due righe Amiga nere in fondo: l'immagine sulla TV diventa circa il 10% piu' piccola (anche il menu F12, che passa da 120 a 150 nel quadro), e per circa due secondi dopo ogni reset la riga 312 e la fine destra della 311 sono nere. Si chiedono 6 x 572 righe; se la scheda non da' cinque immagini a quell'altezza, il quadro torna da solo a 256 righe. Il rischio vero e' la regola L su Spooky Town, che giudica ogni finestra di 5 secondi fino a t = 365 s: a 10 secondi il calcolo dal PC non decide, fallire e' circa tanto probabile quanto passare. Q-1: se fallisce, che cosa facciamo? Testo: docs/gate2/domanda_ratifica_r3.txt."

Opzioni (le lettere sono le stesse della versione estesa):
- "a: ratifico i punti 1-10; Q-1 (b): alleggerisci a pixel identici; Q-2: continua a compilare (Recommended)": "Ratifico i punti 1-10. Q-1 (b): se la regola L fallisce autorizzo SUBITO, in anticipo, un giro di alleggerimento dentro R0581 sul disegno del core 0, senza cambiare nessun punto dell'immagine; la resa non e' misurata; non copre l'acceleratore grafico (serve il mio consenso scritto), ne' la pulizia sul core 2 ne' una seconda copia (decido io, a parte). Una seconda seduta lo legge. Q-2: la ricetta per il Pico si continua a compilare."
- "b: ratifico i punti 1-10; Q-1 (a): a un fallimento torni da me; Q-2 come in a": "Se la regola L fallisce la release torna a te col numero, la finestra, i campi in ritardo, la base di R0580 e il verdetto di check_cck_structure.sh (un giro di domande, poi probabilmente una seconda seduta). Q-2: come in a."
- "c: ratifico, ma cambia qualcosa": "Dimmi cosa: un punto, il numero 150, la richiesta 6 x 572, Q-1 (c) (prima R0561) o Q-1 (d) (256 righe), o Q-2 (toglierla). Il testo torna sul PC per una revisione e un nuovo controllo."
- "d: non ora": "R0581 resta ferma al Gate 2 con la specifica com'e' (revisione 3): niente codice."

======================================================================
VERSIONE ESTESA
======================================================================

DOVE SIAMO
La specifica e' stata letta da due giri di revisori nuovi (Gate 2). Primo giro: "passa con correzioni" (cinque maggiori, dieci minori), tutte fatte nella revisione 2. Secondo giro: "passa con correzioni" (due maggiori, quattro minori),
tutte fatte nella revisione 3 (docs/gate2/gate2_reply_round1.txt e gate2_reply_round2.txt dicono, riga per riga, come). Un controllo di questo testo, riga per riga, ha trovato tre cose false e alcune imprecise: sono corrette qui.
Le tue risposte restano quelle di Gate 0: 0 a (284 righe), 1 a (quadro centrato, due righe nere), 2 a (la prova di concessione), 3 a (con 4 immagini il quadro resta a 256 righe), la riga di config.txt a, e "c: non mi serve piu' il Pico".

COSA VEDRAI (le cose che NON sono difetti)
- L'immagine sulla TV e' circa il 10% piu' piccola di oggi (circa 1.480 x 1.080 invece di 1.654 x 1.080): sono le righe in piu'. Qualche riga dell'immagine sara' spessa un punto del televisore in meno delle altre: cresce un po' la probabilita' (R-PA-INT2).
- Il menu F12 diventa piccolo nella stessa proporzione (circa 1.208 x 514 invece di 1.350 x 574 punti del televisore), resta al centro e sulle stesse righe Amiga.
- In fondo a ogni campo c'e' sempre una banda nera: due righe Amiga (quattro righe dell'immagine) sotto il quadro, che servono a tenere la finestra standard al centro. L'Amiga non le manda.
- La fine a destra dell'ULTIMA riga di ogni campo (circa il 4% della larghezza) e' nera: dopo l'ultima riga non c'e' una riga successiva da cui prendere gli ultimi punti.
- Per circa due secondi dopo OGNI reset (il primo campo dopo il reset e i campi fino al secondo circa): la riga 312 intera e la fine destra della riga 311 sono nere. Dopo ogni reset di Ctrl-Amiga-Amiga la vedrai, in fondo, per un attimo.

COSA FA R0581
- Oggi la TV mostra le righe 44-299 (256). Con R0581 mostra 29-312 (284): le barre in alto (15 righe) e in basso (13 righe) di State of the Art, e le righe nuove di ogni titolo.
- Il quadro sulla scheda e' 784 x 572: le 284 righe Amiga fanno 568 righe dell'immagine, piu' quattro righe nere in fondo.
- Il config.txt della scheda ottiene la riga max_framebuffer_height=1500 (senza, il firmware da' solo 4 immagini a 572 righe). Le cartelle di rientro non cambiano; un'immagine vecchia con il config.txt nuovo funziona.
- Nessuna immagine per il Pico (tua risposta c); la macchina non cambia (stessi oggetti, Oracolo a epsilon 0).

COSA RATIFICHI (A6.8; i punti 1-10)
1. Il quadro: righe 29..312, 784 x 572, due righe nere in fondo, la finestra standard al centro. Per te: e' quello che hai deciso con 0 a e 1 a.
2. La regola delle ultime due righe: la fine a destra dell'ultima riga e', in ogni campo, nera; in ogni campo alla riga 311 la fine di quella riga e la riga 312 si scrivono nere, e se la riga 312 arriva le ricopre (un campo corto resta nero). La riga 312 c'e' perche' il NOSTRO Amiga manda 313 righe (ADR-0040, tua Q3 a), non perche' il manuale la nomini: il manuale arriva a 311. Per te: dopo un reset vedi la striscia nera per circa due secondi; costa 3 microsecondi a campo.
3. La scala delle richieste: 784 x 572 (si chiedono 6 x 572 = 3.432 righe virtuali), poi 784 x 512, 672, 640, 640 con 1.024 righe; al massimo cinque richieste. Con 4 immagini a 572 righe, o con cinque immagini ma un quadro piu' basso di 572, il quadro torna da solo a 256 righe con cinque immagini (tua 3 a), e la riga di avvio lo dice con i numeri. Per te: se vedi 256 righe il lettore te lo riporta e la domanda torna a te.
4. IL NUMERO DEL MENU: AM_FB_PANEL_TOP 120 -> 150 sul quadro alto (il menu centrato nel quadro, (572 - 272) / 2); 120 resta sul quadro di 256. Il 120 e' un numero che hai ratificato a R0575 (ADR-0086 A5, "a: ratifico, due avvii (Recommended)"): tocca a te ratificare il nuovo. Per te: il menu resta sulle stesse righe Amiga ed e' al centro dello schermo.
5. Il registro: R-PA-VERT si chiude per le righe 29..312 se la seduta passa (e si riapre se una release cambia la lunghezza del campo non interlacciato, ADR-0040 G2); R-PA-FW-CAP nuovo (il firmware limita l'altezza virtuale a 2 x max_framebuffer_height: una regola di un forum del 2017, osservata su questo firmware, non confermata altrove); C-PA2, C-PA3, C-PA4 nuovi; R-PA-TUBE resta aperto.
6. La riga max_framebuffer_height=1500 in ogni cartella consegnata; le cartelle di rientro invariate.
7. IL COSTO e Q-1 (qui sotto).
8. La seduta: UN avvio dell'immagine F, circa quattordici minuti: sei minuti e mezzo di Spooky Town senza toccare niente, il menu, State of the Art con le barre in alto e in basso, le tue risposte (t1, b1, n1, t2, u1, f1), due minuti di attesa finale; foto facoltative; niente Workbench e niente Capricorn One (se lo vuoi lo aggiungo). Nessun Pico; H solo se il PC trova che l'hash della scheda possa cambiare.
9. Nessuna immagine P: kernel8-r0580-p-shipped resta l'ultima per il Pico.
10. NUOVO: la pulizia della memoria a ogni campo salta le quattro righe nere sul quadro alto (stessi pixel, 3,9 microsecondi in meno); emenda una riga di ADR-0052 e ADR-0084 D4.7 ("altezza x passo"). Si ratifica con A6.

IL COSTO E LA REGOLA L (cifre corrette)
- Il core 0 lavora in piu' 149-163 microsecondi per campo (0,74-0,81% di un campo), contando che la pulizia salta le righe nere (meno 3,9 microsecondi) e che ogni campo scrive 1.504 punti neri alla riga 311 (piu' 3 microsecondi circa). Il Gate 3 puo' scegliere di saltare anche due linee di cache per riga del bordo di riempimento (fino a 23 microsecondi in meno, a una velocita' misurata solo in parte): 126-140 microsecondi in tutto. Il Gate 3 misura.
- Gate 0 ti aveva scritto: "il lavoro in piu' e' piccolo: meno dell'1% di un quadro". Era troppo ottimista: il costo e' meno dell'1%, ma una finestra ha solo 3,8 ms di margine a t = 10 s (5,0 - 1,226).
- La regola L giudica OGNI finestra di 5 secondi dall'avvio fino a t = 365 s (la prima fuori limite decide), non solo quella a 10 secondi. A 10 secondi R0580 sta a -1,226 ms (43 campi in ritardo); ma altre finestre di R0580 stanno a circa -2,4/-2,5 ms (t = 35, 110, 350): lasciano circa 2,5 ms di margine. Il limite e' -5,0 ms.
- L'unico precedente (R0579, 165-187 microsecondi a campo) ha spostato la finestra a 10 secondi da +0,43 ms a -3,23 ms: 3,66 ms. Scalato su questa release: 2,9-3,6 ms, cioe' da -4,1 a -4,8 ms. Ma fra due IMMAGINI diverse di R0580 (la stessa scrittura del core 0 per la presentazione, ma Denise piu' leggera e il ciclo del core 0 riassettato dal link LTO) la finestra si e' mossa di 2 ms; la STESSA immagine fra due avvii si muove di 0,06-0,15 ms. La banda onesta e' da -2,1 a -6,8 ms contro -5,0.
- QUINDI: FALLIRE A 10 SECONDI E' PIU' O MENO PROBABILE QUANTO PASSARE. E' un giudizio con un solo precedente, non una probabilita' calcolata. Il PC non lo restringe; lo dice solo la seduta. A 120 secondi non c'e' un punto di taratura: nessuna previsione.
- Se fallisce, non aggiusto io il codice: faccio quello che rispondi a Q-1. Un fallimento significa sempre una seconda seduta (altri quattordici minuti tuoi), tranne in (d).

Q-1. SE LA REGOLA L FALLISCE SU SPOOKY TOWN ALLA SEDUTA, CHE COSA FACCIAMO? Lo decidi ora, non dopo il fallimento. Nessuna opzione e' approvata oggi.
  (a) la release torna a te col numero, la finestra, i campi in ritardo, la base di R0580 e il verdetto di check_cck_structure.sh (un giro di domande, poi probabilmente una seconda seduta);
  (b) [RACCOMANDATA] autorizzi ORA, IN ANTICIPO, un giro di alleggerimento dentro R0581 sul disegno del core 0 che tiene ogni pixel identico; una seconda seduta lo legge.
      - E' diversa da R0580: li' scrivesti, dopo un risultato del Gate 4 e per il lavoro di Denise sul core 1 (secondo giro): "ok a alleggerisci, se necesasrio utilizza anche le istruzioni evolute di arm64 e/o  l'acceleratore grafico. " Qui sarebbe un'autorizzazione data prima, per il disegno del core 0, e LA SUA RESA NON E' MISURATA (nessuna stima: solo le due linee di cache del bordo, fino a 23 microsecondi, che il Gate 3 puo' prendere comunque).
      - L'acceleratore grafico (VideoCore) NON e' coperto da (b): per quello serve il tuo consenso scritto prima (confine HAL, Manifest 6.3, ADR-0008, come a R0580). Le istruzioni evolute di arm64 si': sono in (b).
      - Altre leve, che (b) NON copre e per cui torno da te: la pulizia sul core 2 (R-CLEAN-CORE2: circa 560 microsecondi a campo, un cambiamento piu' grande, una release a parte, fermata da tua decisione; il suo innesco scatta se la regola L fallisce); una seconda copia (6-15 microsecondi, cambia il contratto ADR-0072 A1 nella macchina, quindi "la macchina non cambia" non varrebbe piu').
  (c) R0561 (il CIA pigro, ADR-0022 A1: un risparmio sul core 0, costruito e verificato, fermo per tua decisione) viene rebasato e unito PRIMA della seduta di R0581. Cosa deve R0561:
      - il rebase, in ordine: due righe di am_keymap.c di R0566 in due script di controllo; check_cck_structure.sh riletto contro la base spostata; la gestione dei PB4-PB6 di R0570 misurata in due punti nuovi (quindi un rebase con misure, non una fusione pulita);
      - la TUA risposta Q1 a: nessuna fusione in main e nessuna immagine sulla scheda finche' non vedi i numeri di (1) e (2) e decidi;
      - le sue sedute (la tua Q3 b: F sulle tre immagini, S1 sulla (1) e la (3)): un lavoro da una release intera prima della seduta di R0581;
      - cambia il codice del processo bus del core 0: e' un cambiamento della macchina, e il suo guadagno su questa immagine non e' misurato.
  (d) il quadro di 256 righe: R0581 non cambia niente di visibile (butta via quello che hai chiesto con 0 a e 1 a).
  Raccomando (b): tiene le tue risposte 0 a e 1 a e non cambia un solo pixel. Ma la sua resa e' sconosciuta: potrebbe non bastare, e allora (a) arriva dopo una seconda seduta.

Q-2 (facoltativa). La ricetta per il Pico (-DAMINDS_USB_HOST=OFF) in R0581: continuare a compilarla in ogni release (RACCOMANDATO: nessuna immagine si costruisce e non si consegna niente; evita che una configurazione supportata si rompa in silenzio; costo: una compilazione in piu' a ogni Gate 4, sul codice condiviso am_fb_rpi4.c e main.c), oppure toglierla dal codice in una pulizia a parte dopo R0581. Se non scrivi altro, Q-2 resta come nell'opzione a.

COSA NON CAMBIA
La macchina, la Frozen Reference (nove correzioni, tag frozen-reference-r0580), i riferimenti dorati, l'Oracolo; la larghezza di R0579/R0580 (784 colonne); la tastiera, il mouse, i drive; i titoli sul PC (non cambia nessun campo: cambia solo quali righe si vedono).

DOPO LA RATIFICA
Il Gate 3 (Opus) costruisce il codice e i test (compresi i mutanti e i casi iniettati), il Gate 4 li esegue, il Gate 5 scrive la seduta. TUTTI i passi sulla scheda sono tuoi. Un risultato diverso da quello previsto o un fallimento della seduta tornano a te (o seguono la tua risposta a Q-1).

DOMANDA
a: ratifico i punti 1-10; Q-1 (b): alleggerisci a pixel identici; Q-2: continua a compilare (Recommended)
b: ratifico i punti 1-10; Q-1 (a): a un fallimento della regola L torni da me; Q-2 come in a
c: ratifico, ma cambia qualcosa (dimmi cosa: un punto, il 150, la richiesta, Q-1 (c) o (d), Q-2 togliere)
d: non ora

======================================================================
```
