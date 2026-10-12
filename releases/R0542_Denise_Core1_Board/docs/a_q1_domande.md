# R0542 - A-Q1, A-Q2, A-Q3: ratifica dell'ADR-0081 (in parole semplici) - revisione 2.1

*Nota per la sessione: questa è la pagina della **revisione 2.1** del Gate 1 (Sonnet). Il Gate 2 (Opus, tentativo 2) è **passato con condizioni** (nessun problema bloccante); **tutte le condizioni (CA-CE) e le undici note sono state applicate** in questa revisione e nessun'altra è aperta. Il tentativo 1 aveva bocciato la revisione 1 (punto B1); il tentativo 2 ha promosso la revisione 2 con quattro condizioni di testo (CA-CD) e una di specifica (CE). **La pagina è pronta per Francesco.** Il testo di riferimento è `docs/adr_0081.md` (revisione 2.1); la specifica è `specs/denise_core1_board.md`; le citazioni sono controllate da `docs/sources/verify_quotes.sh` e `verify_quotes_gate1.sh`. Dove questa pagina e l'ADR dicono cose diverse, vale l'ADR.*

Hai risposto a Q1-Q6 il 12 ottobre: **Q1 a, Q2 S-1, Q3 a, Q4 iv, Q5 a, Q6 Opus**. L'ADR-0081 le applica come le hai date e non decide niente di quello che ADR-0079 e ADR-0080 hanno già deciso.

## Che cosa è successo al Gate 2

- **Tentativo 1: bocciato.** Avevo scritto che i controlli congelati R16 e R18 (quelli che fanno l'inventario di ciò che il programma della scheda legge dalla macchina) "restavano com'erano". Non era vero. Nel R0532 (Q2b) mi avevi già detto di no a una modifica simile e io non l'avevo nominato.
- **Revisione 2:** ho riprogettato i collegamenti e li ho provati su una copia di prova. Quello che restava l'ho messo a te come domanda (A-Q2), e ho messo a te anche la regola dell'attesa forzata (A-Q3).
- **Tentativo 2: passato con condizioni.** Il revisore ha trovato che la mia lista di differenze per A-Q2 era **incompleta** (mancavano due segnalazioni su "la chiamata della finestra"), che una lettura del programma toccava un dato che l'ADR-0080 riserva alla macchina, che **la domanda A-Q2 era scritta in modo non del tutto onesto** (diceva "nessun controllo modificato" mentre uno viene modificato, e chiamava "la forma che hai già ratificato" una cosa che avevi approvato solo per un caso diverso), e che un errore del core 1 durante un cambio di classe sarebbe stato stampato come "arresto dello strumento" invece che come l'arresto ratificato (che riporta la questione Q3 a te).
- **Revisione 2.1 (questa):** ho corretto tutto questo, **rilanciato tutti e cinque i controlli della riga (17) nella configurazione con i core** (ecco la lista esatta, vedi A-Q2), e **compilato davvero i collegamenti** per le quattro immagini C, H, W, K con il compilatore della scheda: la prima volta non compilavano per C e K (un `#include` finito dentro un blocco che esiste solo nell'immagine hash). Ora compilano. Nessuna copia di prova resta (cancellata), nessun byte di ROM o di ADF è stato scritto da nessuna parte.

## A-Q1 - ratifica dell'ADR in blocco (con tutte le aggiunte elencate)

Le 62 voci della revisione 1 restano. Se ne sono aggiunte 18 nella revisione 2 (da (lxiii) a (lxxx)) e **6 in questa (da (lxxxi) a (lxxxvi))**: in tutto **86**. Le voci della 2.1:

- **(lxxxi)-(lxxxii), valgono solo se rispondi "A-Q2 a":** la lista completa delle differenze (due segnalazioni in più sulla finestra, una copia in più dell'errore del core 1); il fatto che la configurazione "con i core" è una somma di tre immagini diverse e perché va bene; la **forma esatta** delle copie dei valori "atomici"; e l'emendamento di una frase dell'ADR-0080 (D4.2: "solo il codice della macchina legge la struttura dei core"), per **una sola lettura** del programma della scheda (`pub`, usato per misurare il ritardo del core 1).
- **(lxxxiii):** un errore del core 1 durante il passaggio da core 1 a core 0 (S) è **l'errore ratificato** `FATAL cores-stall ... site=switch` (riporta Q3 a te); la riga `FATAL cores-class refused` esiste solo per i rifiuti che non sono un errore del core 1; la riga `[R0542 KS] [FAIL] am_machine_cores_start` entra nella grammatica.
- **(lxxxiv):** la riga ` cores:` non la stampa mai l'immagine C; per distinguere `kind=w` serve **una nuova definizione di compilazione**, `AM_CORES_FORCE_WAIT`.
- **(lxxxv):** il 95° percentile "raggruppato" cade in un intervallo di 1.024 cicli; se quell'intervallo contiene 96.450 il risultato è dichiarato **"indeterminato"** (un'osservazione, non un arresto), non "tutto bene" come prima.
- **(lxxxvi):** le undici note, applicate come frasi (tra queste: il rifiuto 13 ora vale per tutte le immagini con i core; una riga `snap=torn` non stampa numeri che non ha letto; le stampe dei richiami `ks_swap_boundary` e `ks_disk_swap` sono nominate nella lettura; il test di `[BF]` ha un mutante in più, "finestra dichiarata").

**Risposta suggerita:** *"R0542: A-Q1 sì a tutti i gruppi."* (le voci (lxv), (lxvi), (lxxix), (lxxxi) e (lxxxii) valgono solo secondo le tue risposte qui sotto.)

## A-Q2 - Come fa la scheda a guardare dentro la macchina, nelle immagini con i core? (i controlli R16, R17, R18)

**Di che cosa si tratta.** Nel progetto c'è un inventario chiuso di ciò che il programma della scheda può leggere dalla macchina (ADR-0072 D9), e controlli congelati lo fanno rispettare (R18, e R17 (e) per la chiamata della finestra). Le immagini con i core (C, H, W, K) devono, dal programma di scena: **avviare i core**, **cambiare classe** (solo K), **aspettare lo svuotamento** prima di leggere il colore; e **copiare undici tipi di valori** della macchina solo per stamparli o sommarli (mai per scriverli). Le immagini H e W devono inoltre **saltare la chiamata che dichiara la finestra di presentazione** (altrimenti l'impronta dello schermo non coincide con quella dell'esportatore). Tutto questo oggi è **fuori inventario**. I controlli, così come sono, guardano solo la configurazione normale e **non vedono affatto questo codice** (la mia prima versione passava lo stesso).

**La lista esatta, provata (non stimata).** Ho lanciato tutti e cinque i controlli della riga (17) nella configurazione con i core, su una copia di prova con i collegamenti nuovi. Risultato: R16: nessuna segnalazione; R19: nessuna; R17: una, già dichiarata al R0541; R18 (a): **una segnalazione che elenca 11 valori in 22 punti**; R18 (b): **2**; R17 (e) (2): **2**. In dettaglio:
- R18 (a), 11 valori: l'errore del core 1 (copiato in 3 punti: passo, cambio di classe, svuotamento prima dello stato), `fqw`, `ww`, `mw`, le attese vere di fine campo, i tre tempi di attesa, `pub` e `replayed_serial` (ciascuno in 2 punti) e l'indirizzo del bus per lo svuotamento;
- R18 (b): `m` passato nudo a `am_machine_cores_start` e a `am_machine_cores_set_class`; e un `&m->` in più (quello dello svuotamento);
- R17 (e) (2): le due segnalazioni sulla chiamata della finestra, che nelle immagini H e W manca di proposito.

**Un fatto da sapere.** La configurazione "con i core" che i controlli leggono è la **somma** delle macro di H, W e K insieme; nessuna immagine vera le ha tutte. Va bene perché quella riga serve a scoprire **aggiunte** non dichiarate (una somma le mostra tutte, di qualunque immagine siano) e le prove per singola immagine restano nei controlli di struttura e nella scansione W9 su ogni immagine; ma non prova che ogni immagine passi la riga (17) "come scritta".

**Opzioni.**
- **(a) Emendare l'inventario dell'ADR-0072 D9 per le immagini con i core, con una dichiarazione invece che con una modifica del testo.** Si modifica la riga di controllo (7c) (è un testo di controllo congelato, quindi **si modifica un testo congelato**) in modo che lanci tutti e cinque i controlli della riga (17) nella configurazione con i core e **richieda esattamente la lista qui sopra**, ognuna voce con il suo motivo. Un'aggiunta non in lista, o una voce di lista sparita, fa fallire il controllo. Inoltre **emenda una frase dell'ADR-0080 D4.2** ("solo il codice di `src/machine` legge la struttura dei core") per **una sola lettura** di `pub` da parte del programma della scheda. Nessun altro file della macchina viene toccato oltre alla funzione già prevista.
- **(b) Come (a), più una seconda funzione in `src/machine`** che copia i contatori (e il record dell'errore) e fa lo svuotamento. **Toglie:** gli 11 valori di R18 (a), il `&m->` in più, la lettura di `pub` (e quindi l'emendamento dell'ADR-0080 D4.2) e il fatto che il programma della scheda chiami una funzione del bus (§14.2). **Resta:** le due chiamate "nude" (avvio, cambio di classe), le due segnalazioni sulla finestra e la modifica della riga (7c) (con la lista più corta). **Costa:** una seconda funzione in un file congelato (l'ADR-0081 D1.3 ne dice una), un nuovo lettore delle celle di Denise per i controlli R13/R14, e una decisione in più per te. Il programma della scheda chiama già funzioni dei componenti con `&m->` (`am_cia_port_a_pin`, `am_memory_load_rom`), quindi (a) rientra nella prassi esistente; (b) si adatta meglio alla Correttezza Architetturale (§14.2, sopra la Manutenibilità nel §7.3), (a) alla modifica più piccola (§6.5).
- **(c) Funzioni di gancio che arrivano alla macchina "di nascosto"** (tramite un puntatore): nessun controllo protesta, e questo è il problema: le letture escono dall'inventario che i controlli servono a proteggere (§16.3). Sconsigliata.
- **(d) Dire di no, come al R0532.** La conseguenza è più grande di "le sedute (b) e (c) non si possono fare": **non può esistere nessuna immagine con i core, nemmeno la C**, perché la chiamata `am_machine_cores_start(m, ...)` dal programma di scena è già una segnalazione di R18 (b). Quindi (d) **ritira la parte-scheda dell'ADR-0080 D15, che hai ratificato**, e riporta a te l'**intera tappa** *Components on Cores*, non solo questo rilascio; il lavoro torna al Gate 0. Dire (d) significa "né (a), né (b), né (c)".

**Che cosa rifiutò davvero il R0532 Q2b, in parole semplici.** `ks_copy_bench` era una funzione **facoltativa** di misura nel programma della scheda. **Leggeva e scriveva dentro la memoria della macchina stessa** (le parole di colore del registro di presentazione, l'anello di Paula) e chiamava `memcpy` dal programma della scheda, il che cambiava perfino il codice macchina che il modello eseguiva. Quattro controlli la respingevano (R15 (b), R17, R18 (b), R19 (3)); chi la propose consigliò "no", e tu rispondesti no.
- **In che cosa (a) gli somiglia.** È anch'essa una modifica dell'inventario dell'ADR-0072 D9, passa per gli stessi controlli (il punto che hanno in comune è R18 (b)) e permette al programma della scheda di nominare più cose della macchina. Dire "nessun controllo viene modificato" sarebbe la stessa frase rassicurante che ha causato il B1: (7c) **si modifica**, e l'inventario **si emenda**.
- **In che cosa differisce.** Q2b era facoltativa e sconsigliata; qui le voci **mettono in pratica decisioni che hai già ratificato** (sotto). Q2b scriveva nella memoria del modello; (a) **legge soltanto** (l'unica "scrittura" è quella dello strumento di svuotamento, che aggiorna contatori esclusi dall'impronta). Q2b cambiava il codice del modello; (a) non aggiunge nessuna chiamata nel percorso del modello. Q2b sarebbe arrivata all'immagine di serie; (a) esiste solo nelle immagini compilate con `AMINDS_SMP_CORES`, finché non sei tu a cambiare il valore predefinito.

**L'argomento più forte a favore di (a), che prima mancava.** Quasi tutto ciò che si dichiara **mette in pratica un testo che hai già ratificato**; l'inventario dell'ADR-0072 D9 non era stato aggiornato:
- `am_machine_cores_start` dopo la finestra, nel programma di scena: ADR-0080 D15.6 (e D15.4);
- lo svuotamento prima di leggere il colore allo stato: ADR-0080 D3.5 (2) e D15.6;
- il cambio di classe al confine di campo e la riga ` cores:`: ADR-0080 D15.4 e ADR-0079 D5.3;
- `fqw` e `ww` sulla riga di stato: ADR-0080 D14 (la regola di passaggio li legge) e D15.4;
- la stampa del `FATAL` con il record dell'errore: ADR-0080 D10.4 e D15.6;
- il ritardo e i tempi di attesa: la tua Q3 (a).

**Due eccezioni oneste.** Il **salto della finestra** (le due segnalazioni di R17 (e) (2)) è una decisione di questo ADR (D8.3, A-Q1 (iv)), non ancora ratificata. La **lettura di `pub`** mette in pratica la misura del ritardo (Q3 (a)) ma contraddice una frase dell'ADR-0080 D4.2: per questo c'è l'emendamento.

**Che cosa (a) NON è.** Non è "la forma che hai già ratificato". La forma "lista dichiarata nella configurazione con i core" è stata realizzata nel **Gate 3 del R0541**, e l'hai approvata approvando il congelamento del R0541; ma riguardava **le regole della macchina stessa** (R12-R15, R17), non le letture del programma della scheda. L'ADR-0080 D2.1 ratificò le "configurazioni di lettura", non questa forma per il programma della scheda.

**Per dopo.** Quando cambierai `AMINDS_SMP_CORES` a "acceso" per default, le voci dell'immagine C diventeranno l'inventario dell'**immagine di serie** e la configurazione "normale" dei controlli R16/R18 non descriverà più l'immagine di serie. Questo è il motivo (innesco) della voce di registro R-CORES-ONVIEW.

**Consiglio: (a).** **Devi vedere chiaramente che ti viene chiesto di accettare una modifica del tipo che hai rifiutato al Q2b**: un emendamento dell'inventario chiuso dell'ADR-0072 D9, che fa nominare al programma di scena più cose della macchina, più un emendamento di una frase dell'ADR-0080 D4.2. Lo consiglio perché (1) tutte le voci, tranne il salto della finestra, mettono in pratica testi che hai ratificato; (2) legge soltanto, non scrive in nessun dato del modello, non aggiunge niente al percorso del codice del modello ed è limitata alle immagini non di serie; (3) è la modifica più piccola (§6.5); (4) la lista è corta, esatta, controllata e provata con mutanti, e per la prima volta il codice dei core diventa visibile ai controlli. **Motivi per dire no:** se ritieni che l'inventario non debba crescere affatto (allora (d)), oppure se per te conta di più tenere il programma della scheda fuori dalla struttura dei core e dalle funzioni del bus, al prezzo di una seconda funzione nella macchina (allora **(b)**).

**Risposta suggerita:** *"R0542: A-Q2 a."*  Con (a) si applicano le righe 26 e 32 della tabella e le voci (lxv), (lxvi), (lxxxi), (lxxxii). Se rispondi no ad (a), il Gate 1 torna con (b) o (c); se rispondi (d) torna a te l'intera tappa.

## A-Q3 - Che cosa deve verificare la regola "una coppia che non ha mai atteso è NON VALIDA"?

**Dipende da A-Q2.** `fqw` e `wws` sono stampati nella riga ` cores:`, che legge i contatori della macchina: si possono leggere, e quindi applicare una qualunque delle opzioni sotto, **solo se rispondi (a) o (b) ad A-Q2**. (Con (d) non esistono le immagini con i core e quindi nemmeno la coppia con attese forzate.)

**Spiegazione.** Alla seduta (b) fai due avvii "con attese forzate" per vedere sulla scheda i percorsi di attesa del core 0. La regola che hai ratificato dice: la coppia vale solo se `fqw > 0` **e** `ww > 0`. Ma `ww` conta ogni volta che la macchina *arriva* all'attesa di fine campo, **anche quando ritorna subito senza aspettare**. Quindi `ww` è sempre maggiore di zero: in pratica la regola verifica solo `fqw`, e l'attesa di fine campo non verrebbe mai davvero provata. Il bus conta già le attese di fine campo che hanno **davvero** atteso; le stampo come `wws` nella riga ` cores:`. Il Gate 0 aveva citato il contatore ma non l'aveva confrontato con la regola (annotato).

**Opzioni.**
- **(a)** Leggere la regola come "`fqw > 0`" soltanto, dicendo che "aveva atteso" voleva dire questo: la più debole; l'attesa di fine campo resta non provata.
- **(b)** Valida se `fqw > 0` **oppure** `wws > 0`: la "e" ratificata diventa "o".
- **(c)** Valida solo se **`fqw > 0` e `wws > 0`**: la "e" che hai ratificato, con `ww` letto come "attese di fine campo che hanno atteso".

**Consiglio: (c).** Tiene la congiunzione ratificata e il suo scopo (tutti e due i percorsi di attesa girano sulla scheda con il core 1 più lento). Il rischio: una coppia NON VALIDA perché nessuna attesa di fine campo ha davvero atteso; è improbabile [stima] perché il ritardo medio è 1,36 volte un replay, quindi la coda si riempie prima di ogni fine campo; e una coppia NON VALIDA costa una ripetizione solo se lo decidi tu.

**Risposta suggerita:** *"R0542: A-Q3 c."*

## Che cosa NON cambia

Le regole di passaggio delle sedute (b) e (c) sono quelle che hai ratificato (ADR-0080 D14), con due **letture** dichiarate (campi contati = intervalli contati; ogni `[BF]` = ogni `[BF]` che l'host determina) e una domanda (A-Q3); il freno del tripwire e **R-Q3-RETURN** sono intatti (anzi: un errore del core 1 al cambio di classe ora arriva a R-Q3-RETURN, come deve); il testo di R16, R17, R18 e di ADR-0072 D9 non è modificato **nelle regole**: cambia solo la riga (7c), e solo se rispondi (a) o (b); né il Manifesto né la Roadmap né `reference/` sono toccati.

## Cosa serve da te

Una riga sola: ***"R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c."*** (oppure con le correzioni che vuoi). Le sedute (b) e (c) sono tue e la sessione si ferma a ciascuna.
