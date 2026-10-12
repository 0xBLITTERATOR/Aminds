# R0542 - A-Q1, A-Q2, A-Q3: ratifica dell'ADR-0081 (in parole semplici) - revisione 2

*Nota per la sessione: questa è la pagina della **revisione 2** del Gate 1 (Sonnet), scritta dopo che il Gate 2 (Opus, revisione cieca, tentativo 1) ha **bocciato** la revisione 1 su un punto (B1) e ha chiesto otto correzioni (C1-C8). **Non va mostrata a Francesco finché il Gate 2 (tentativo 2, Opus) non è passato**: il Gate 2 può cambiare ancora l'ADR, e allora la pagina viene rifatta. Il testo di riferimento è `docs/adr_0081.md` (revisione 2); la specifica è `specs/denise_core1_board.md`; le citazioni sono controllate da `docs/sources/verify_quotes.sh` e `verify_quotes_gate1.sh`.*

Hai risposto a Q1-Q6 il 12 ottobre: **Q1 a, Q2 S-1, Q3 a, Q4 iv, Q5 a, Q6 Opus**. L'ADR-0081 le applica come le hai date e non decide niente di quello che ADR-0079 e ADR-0080 hanno già deciso.

## Che cosa è successo al Gate 2 (tentativo 1)

Il Gate 2 ha **bocciato** la prima versione. Il motivo principale: io avevo scritto che i controlli congelati R16 e R18 (quelli che fanno l'inventario di tutto ciò che il programma della scheda legge dalla macchina) "restavano com'erano". **Non era vero**: i collegamenti che avevo disegnato li avrebbero violati. Nel R0532 (Q2b) mi avevi già detto di no a una modifica simile di quegli stessi controlli, e io non l'avevo nominato.

Che cosa ho fatto in questa revisione, e **provato davvero** su una copia di prova (poi cancellata):

1. **Ho riprogettato i collegamenti** in modo che i testi di R16, R17 e R18 **non vengano toccati**. Provato: lanciando il controllo com'è, non segnala niente. Due cose ora sono a posto senza chiederti niente: l'impronta dello schermo (hash) si calcola dentro lo schermo che c'è già, e la riga ` cores:` la stampa il programma di scena come ultimo campo della riga di stato.
2. **Ho scoperto una cosa importante**: i controlli, così come sono, guardano solo la configurazione normale (quella delle immagini di sempre). Il codice per i core non lo vedono affatto: la mia prima versione passava lo stesso. Quindi "i controlli passano" non voleva dire niente per le immagini con i core.
3. Quello che resta (le immagini con i core devono fare tre chiamate alla macchina e leggere undici valori in più) **non posso deciderlo io**: è la domanda **A-Q2**, più sotto.
4. Ho corretto le altre cose trovate (C1-C8 e 14 note): sotto, in breve.

## A-Q1 - ratifica dell'ADR in blocco (con tutte le aggiunte elencate)

Le 62 voci della revisione 1 restano (alcune ritoccate sul posto). **Se ne aggiungono 18 (da (lxiii) a (lxxx))**, in gruppi:

- **I collegamenti della scheda (lxiii-lxvii):** l'impronta dello schermo si calcola in `fb_on_line` (solo immagini H e W; queste immagini ora **disegnano** lo schermo, come già faceva l'immagine hash di R0522); la riga ` cores:` è l'**ultimo campo** della riga di stato e ha un campo nuovo, `wws` (le attese di fine campo che hanno davvero atteso); la seconda chiamata di svuotamento (quella prima della stampa dello stato) è elencata, e la riga `FATAL` dice dove è successo (`site=step` o `site=status`). Le voci (lxv) e (lxvi) **dipendono da A-Q2**.
- **La cella del core 1 (lxviii):** correzione dell'ordine delle scritture (prima, un lettore avrebbe potuto accettare numeri "strappati" senza accorgersene); nessuna istruzione "esclusiva" (che la regola W9 vieta); il contatore `ee` ha una cella tutta sua; dopo una lettura strappata, la finestra seguente è marcata `snap=span`. Provato sul compilatore della scheda.
- **Il conteggio degli intervalli (lxix-lxxi):** l'intervallo che contiene la stampa **non si conta** (nella versione 1, per errore, si contava, e avrebbe potuto far scattare il freno senza motivo); qualunque stampa del ciclo annulla l'intervallo, non solo quella di stato; il 95° percentile "raggruppato" della tua regola ora si può calcolare (una riga nuova `[CH]` stampata una volta a t = 200); `pend` e `lag` non possono più andare sotto zero.
- **I controlli (lxxii, lxxiv, lxxv):** le funzioni di supporto dei programmi del core 1 sono "sempre in linea" (altrimenti il controllo W9 poteva fallire); la finestra "periferiche" del controllo parte da `0xFE000000` (prima era un numero senza fonte); **un test sul PC che prova l'intero percorso di `[BF]` contro l'esportatore, prima della tua seduta (b)** (se sbagliasse, perderesti una seduta per niente); due rifiuti in più al configure (in tutto **13**); tutti i 28 mutanti rilanciati al Gate 3.
- **Letture dichiarate come "letture" (lxxiii, lxxvi):** *non* sono più "parola per parola": nelle regole di passaggio che hai ratificato, **"campi contati" è letto come "intervalli contati"** (identico su *Capricorn One*, un intervallo per campo; su *State of the Art* cambiano due cose, ma quella prova non è tra le otto finestre del freno) e **"ogni `[BF]`" è letto come "ogni `[BF]` che lo script dell'host determina"** (quelli stampati dopo l'ultima `[BH]` non si confrontano, e il loro numero viene stampato). Inoltre: meno di 3.000 campi a 205 s è un **FAIL**, non "un'osservazione sul ritmo".
- **Classificazione (lxxvii):** ADR-0070 D4 e ADR-0080 D2.4 sono **emendati** (non solo annotati); D12.3 e la seconda chiamata di svuotamento sono elencati; la tabella passa a 31 righe.
- **Le 14 note (lxxviii) e il registro Gate 0 (lxxx):** applicate come frasi; i due vuoti del Gate 0 sono annotati, non riscritti.

**Risposta suggerita:** *"R0542: A-Q1 sì a tutti i gruppi."* (la voce (lxv)/(lxvi) e la (lxxix) valgono solo secondo le tue risposte qui sotto).

## A-Q2 - Come fa la scheda a guardare dentro la macchina, nelle immagini con i core? (i controlli R16 e R18)

**Spiegazione.** Nel progetto ci sono controlli congelati che fanno l'inventario di ciò che il programma della scheda legge dalla macchina: una lista chiusa, scritta apposta perché nessuno aggiunga letture di nascosto. Al R0532 hai detto di no a una funzione che toccava quell'inventario (Q2b). Ora le immagini con i core hanno bisogno di **tre chiamate alla macchina** (avviare i core, cambiare classe S/P, aspettare lo svuotamento prima di leggere il colore) e di **leggere dieci valori in più** (solo per stamparli o sommarli, mai per scriverli); in lista sono undici voci, con l'indirizzo usato per lo svuotamento. Il controllo R18 non le ammette, perché non sono nella sua lista. Provato: per le immagini normali tutti i controlli passano come prima; il testo dei controlli non cambia in nessuna delle opzioni; l'impronta dello schermo e la riga ` cores:` non danno nessun problema.

**Opzioni.**
- **(a) Dichiarare le differenze, e controllarle.** Si estende la riga di controllo (7c) (quella che hai già ratificato per R0541) in modo che legga anche R16 e R18 nella configurazione con i core e **richieda esattamente questa lista**: tre chiamate, undici voci di lettura, ognuna con il suo motivo. Se qualcuno aggiunge una lettura non in lista, il controllo fallisce. Nessun testo di controllo modificato, nessun file della macchina toccato.
- **(b) Come (a), più una seconda funzione in `src/machine`** che copia i contatori e fa lo svuotamento: la lista si accorcia (restano due chiamate), ma si tocca un file congelato per la seconda volta.
- **(c) Funzioni di gancio che arrivano alla macchina "di nascosto"** (tramite un puntatore): nessun controllo protesta, e questo è il problema: le letture escono dall'inventario che i controlli servono a proteggere. Sconsigliata.
- **(d) Dire di no, come al R0532:** le immagini con i core non possono leggere i contatori, quindi le sedute (b) e (c) non si possono fare; il lavoro torna al Gate 0.

**Consiglio: (a).** È la stessa forma che hai già ratificato per le immagini con i core (ADR-0080 D2.1); non modifica nessun controllo né file congelato; la lista è corta, chiusa e provata con mutanti; e per la prima volta il codice dei core diventa visibile ai controlli. Se rispondi no ad (a), il Gate 1 torna con (b) o (c).

**Risposta suggerita:** *"R0542: A-Q2 a."*

## A-Q3 - Che cosa deve verificare la regola "una coppia che non ha mai atteso è NON VALIDA"?

**Spiegazione.** Alla seduta (b) fai due avvii "con attese forzate" per vedere sulla scheda i percorsi di attesa del core 0. La regola che hai ratificato dice: la coppia vale solo se `fqw > 0` **e** `ww > 0`. Ma `ww` conta ogni volta che la macchina *arriva* all'attesa di fine campo, **anche quando ritorna subito senza aspettare**. Quindi `ww` è sempre maggiore di zero: in pratica la regola verifica solo `fqw`, e l'attesa di fine campo non verrebbe mai davvero provata. Il bus conta già le attese di fine campo che hanno **davvero** atteso; le stampo come `wws` nella riga ` cores:`. Il Gate 0 aveva citato il contatore ma non l'aveva confrontato con la regola (annotato).

**Opzioni.**
- **(a)** Leggere la regola come "`fqw > 0`" soltanto, dicendo che "aveva atteso" voleva dire questo: la più debole; l'attesa di fine campo resta non provata.
- **(b)** Valida se `fqw > 0` **oppure** `wws > 0`: la "e" ratificata diventa "o".
- **(c)** Valida solo se **`fqw > 0` e `wws > 0`**: la "e" che hai ratificato, con `ww` letto come "attese di fine campo che hanno atteso".

**Consiglio: (c).** Tiene la congiunzione ratificata e il suo scopo (tutti e due i percorsi di attesa girano sulla scheda con il core 1 più lento). Il rischio: una coppia NON VALIDA perché nessuna attesa di fine campo ha davvero atteso; è improbabile [stima] perché il ritardo medio è 1,36 volte un replay, quindi la coda si riempie prima di ogni fine campo; e una coppia NON VALIDA costa una ripetizione solo se lo decidi tu.

**Risposta suggerita:** *"R0542: A-Q3 c."*

## Che cosa NON cambia

Le regole di passaggio delle sedute (b) e (c) sono quelle che hai ratificato (ADR-0080 D14), con due **letture** dichiarate (campi contati = intervalli contati; ogni `[BF]` = ogni `[BF]` che l'host determina) e una domanda (A-Q3); il freno del tripwire e **R-Q3-RETURN** sono intatti; i testi di R16, R17, R18 e di ADR-0072 D9 non sono modificati; né il Manifesto né la Roadmap né `reference/` sono toccati.

## Cosa serve da te (quando il Gate 2 avrà finito)

Una riga sola: ***"R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c."*** (oppure con le correzioni che vuoi). Le sedute (b) e (c) sono tue e la sessione si ferma a ciascuna.
