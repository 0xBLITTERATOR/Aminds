# R0541 - Domande per Francesco (in parole semplici)

Siamo al secondo passo di *Components on Cores*: Denise (quella che disegna lo schermo) passa a girare sul core 1, mentre il core 0 continua a fare tutto il resto. Questo è il Gate 0 di R0541: ho solo letto, misurato sui dati che abbiamo già e scritto. Non ho toccato né il codice né la scheda, e non ho fatto commit. Qui sotto ci sono 6 decisioni che spettano a te. Per ognuna: di cosa si tratta, cosa propongo, perché, e una riga di risposta che puoi copiare.

Il documento completo, con i numeri e le fonti, è `R0541_Denise_Core1.md` (le domande) e `docs/gate0_research.md` (la ricerca). Il controllo delle citazioni (`docs/sources/verify_quotes.sh`) dà "ALL QUOTATIONS PRESENT", 114 controlli.

**In una frase.** ADR-0079 ha fissato le regole; adesso bisogna scrivere ADR-0080, cioè il meccanismo vero: dove stanno in memoria le parole che i due core si scambiano, come aspetta il core 0, come si prova che nessuno resta bloccato per sempre. Leggendo il codice ho trovato **tre difetti che il testo ratificato non vede** (li spiego nelle domande 2 e 3) e un modo per spezzare il lavoro in due pezzi meno rischiosi (domanda 1).

---

## Q1 - Come tagliare R0541

**Di cosa si tratta.** Il piano ratificato mette in una sola release: il progetto (ADR-0080), la cancellazione dello strumento di misura E-LPROF, il meccanismo nel codice della macchina, le prove sul PC, il programma in C per il core 1 con i suoi controlli, la seduta di prova "hash" sulla scheda e la seduta del tripwire (il filo di sicurezza). È molto per un solo passo.
**Propongo (S1).** Due release:
 - **R0541** = ADR-0080 + cancellazione di E-LPROF + il meccanismo nel codice (spento di default) + tutte le prove sul PC. **Nessuna immagine per la scheda, nessuna seduta tua.**
 - **R0542** = il programma del core 1, i controlli sul binario, le opzioni di compilazione, l'immagine hash con la seduta (b) e l'immagine del tripwire con la seduta (c).
Le alternative: (S0) tutto in una release come ratificato; (S2) tre release, separando le due sedute.
**Perché.** Il punto in cui il lavoro può "tornare a te" (la prova che non ci si blocca mai; un errore fatale su un programma legale) si decide con prove sul PC. Con S1 lo scopriamo prima di toccare la scheda e prima di chiederti tempo. Il PC di prova ha processori ARM veri, quindi la prova è seria. Con l'opzione spenta, nessuna immagine cambia (lo dimostro confrontando i file byte per byte), quindi la prima release si può unire a `main` senza rischi; la seconda resta su un ramo fino alla seduta (b), come per R0539. Le due sedute usano lo stesso programma e la stessa build: non servono due release. S0 non è sbagliata: mette solo in una sola revisione tutti gli obblighi.
**Risposta suggerita:** *"Q1: S1."*

## Q2 - La fine di un campo (il quadro) — il difetto più grosso

**Di cosa si tratta.** Quando finisce l'ultima riga di un quadro, il core 0 la chiude subito; ma Denise la disegna dopo, sul core 1. Il codice segna "questa è l'ultima riga del quadro" guardando dove si trova il pennello **nel momento in cui la riga viene messa in coda**. Con Denise in ritardo, in quel momento il pennello è già altrove: **il segno non viene mai messo, e il quadro non si chiude mai** (e `refexport`, che è l'ingresso dell'Oracle, chiude il quadro proprio a quel segno). Nel testo ratificato (ADR-0066 D3) c'era scritto che le ultime righe "arrivano dopo, con il loro timbro" e che chi le riceve le ordina; ma l'esportatore e la presentazione sulla scheda non lo fanno.
**Due strade.**
 - **(O1)** Il core 0 scrive il segno dentro il record quando chiude la riga, Denise lo copia nella riga, e **una volta per quadro** il core 0 aspetta (con un limite di tempo) che Denise abbia finito proprio quella riga, poi consegna tutto come oggi. Costo: circa 154-181 cicli per riga in media, su un margine di 15.142. Cambia una frase di ADR-0066 D3.
 - **(O2)** Le righe restano in ritardo e **tutti i consumatori** (esportatore, scrittore AMROWS1, presentazione sulla scheda) imparano a ordinare per timbro. Nessuna attesa, ma si cambiano l'ingresso dell'Oracle e la presentazione, e l'ultima riga di un quadro finirebbe disegnata nel quadro dopo.
**Propongo (O1).** **Perché:** la macchina dimostra da sola che il suo risultato è uguale, e nessun consumatore cambia; il costo è una frazione di percento. È tua perché modifica un testo ratificato e aggiunge un'attesa del core 0 che ADR-0079 non elencava.
**Risposta suggerita:** *"Q2: O1."*

## Q3 - I pixel sulla scheda — il secondo difetto

**Di cosa si tratta.** La seduta "hash" sulla scheda confronta uno stato riassunto (CPU, chip, dischi, la maschera delle collisioni…) con quello del PC. **Non contiene le righe disegnate né l'audio.** Se il core 1 sbagliasse i colori ma lo stato fosse giusto, passerebbero tutte e due le sedute (anche il tripwire, che legge solo cicli). ADR-0079 D2.1 chiede che il risultato sia uguale al seriale "su PC e scheda".
**Propongo (a).** Aggiungere, **solo nell'immagine hash**, una riga `[BF]` per quadro con l'impronta delle righe (la stessa regola che l'esportatore già usa nel suo `frame_hash`), e farla confrontare a `board_compare.sh` con le righe `F` del PC; con la sua prova di funzionamento e un caso finto (un colore sbagliato in una riga). Non costa tempo di macchina (l'immagine hash non è a tempo reale) e non tocca l'audio (Paula resta sul core 0).
**Alternativa (b).** Non aggiungerla e scrivere il rischio nel registro: il PC prova le righe, la scheda prova lo stato.
**Perché (a).** È l'unico punto in cui un errore di ordinamento tipico della scheda sul ritorno delle righe resterebbe invisibile. Tocca la grammatica di ADR-0070 e uno strumento.
**Risposta suggerita:** *"Q3: a."*

## Q4 - Il lucchetto delle collisioni

**Di cosa si tratta.** Le collisioni tra sprite e sfondo sono accumulate in cinque parole che tre cose possono toccare: il fold di Denise (core 1), un reset (core 1) e la lettura del core 0. ADR-0066 D4, ratificato, le protegge con un lucchetto; ADR-0079 l'ha tenuto come l'unica eccezione alla regola "una parola, uno scrittore". Sulla scheda un lucchetto richiede un'operazione speciale che il compilatore, per default, traduce in una chiamata di libreria che **la nostra immagine non riesce a collegare** (l'ho provato: errore di link); si risolve con una opzione di compilazione su quella sola unità. Serve anche un limite di tempo dedicato e un errore fatale nominato.
**Due strade.**
 - **(a)** Tenere il lucchetto così com'è ratificato, per la prima versione.
 - **(b)** Sostituirlo con una versione senza lucchetto: Denise scrive in un anello piccolo la maschera di ogni riga (due byte quando non ci sono collisioni) e il core 0 le somma al suo turno. Più semplice da dimostrare, ma **cambia di nuovo ADR-0066 D4** e richiede una prova di equivalenza con i test sulle collisioni che già esistono.
**Propongo (a)**, con (b) scritta nelle alternative di ADR-0080 e da aprire se il tripwire legge `T` vicino a 90.000 cicli o se la prova sul lucchetto risulta difficile. **Perché:** è la modifica più piccola al testo ratificato, e il costo lo misura la seduta che vuoi già fare.
**Risposta suggerita:** *"Q4: a."*

## Q5 - Le regole di passaggio delle due sedute, scritte prima

**Di cosa si tratta.** Per non decidere dopo aver visto i numeri, le regole vanno fissate adesso.
**Seduta (b), correttezza (immagine hash).** *State of the Art*, due avvii a freddo, almeno 3.000 quadri ciascuno. **Passa** se: `board_compare.sh` dice "PASS" su almeno 3.000 quadri per ognuno; i due avvii sono identici tra loro; nessun FATAL o WARNING; (se rispondi (a) alla Q3) l'impronta delle righe è uguale a quella del PC. **In più, una coppia di avvii "a ritardo forzato"**: prima di ogni replay di Denise c'è un ritardo pseudo-casuale fisso (circa 43 µs in media), così il core 1 diventa il più lento e **le attese si eseguono migliaia di volte sul serio**. Deve dare lo stesso risultato **e** mostrare attese > 0; se non ha mai aspettato è INVALIDA (non "passata"), perché non avrebbe provato niente.
**Seduta (c), tripwire (immagine K).** *Capricorn One* fino a 205 s, due avvii a freddo (più *State of the Art* fino a 180 s, un avvio). Le otto finestre t=185-200 devono essere **valide** (`late == fields`, `throttled` = 0 in ogni riga di stato, **almeno 80 campi contati per classe**, **rapporto tra il contatore di cicli e quello di tempo uguale nelle due classi entro 1 su 1.000**) e in ognuna la media del `T` della classe parallela deve essere **≤ 96.450**. Una finestra sopra o non valida riporta la milestone a te, con la cattura.
**Perché.** I due numeri in grassetto vanno dichiarati prima che esista una cattura, come chiede ADR-0079 D5.4; li ho derivati (una finestra ha 109 campi per classe; una riga di stampa extra ne toglie 16; l'80 ne tollera una ma non due; 1 su 1.000 è 540 volte la risoluzione dello strumento e 1/50 dell'effetto che vuole scoprire). Il ritardo forzato risponde alla richiesta di ADR-0079 D11 (b) di mostrare che il risultato non dipende dall'orario.
**Risposta suggerita:** *"Q5: sì."*

## Q6 - Il modello

**Di cosa si tratta.** Gate 2 (revisione cieca di ADR-0080) e Gate 3 (implementazione) su Opus; Gate 0, 1, 4, 5 su Sonnet; Fable solo per un singolo problema difficile, se appare. In alternativa Sonnet ovunque con una sola revisione cieca su Sonnet (come R0538 e R0539).
**Propongo Opus per Gate 2-3.** **Perché:** è la prima volta che due core scrivono nella stessa memoria della macchina con un protocollo di ordinamento, la prima volta che gira C su un core secondario e c'è una prova di "non si blocca mai" da cui dipende un punto di stop. Un errore qui arriva sulla scheda come blocco o come pixel sbagliato. È solo una conferma: la decisione è già registrata, come fece R0540.
**Risposta suggerita:** *"Q6: Opus."*

---

**Tutte e sei in una riga:** *"R0541: Q1 S1, Q2 O1, Q3 a, Q4 a, Q5 sì, Q6 Opus."*

**Cosa non ho potuto verificare** (nel dettaglio in `docs/gate0_research.md`, sezione 11): il difetto della Q2 l'ho letto nel codice ma non l'ho fatto girare (Gate 1 lo mostra con un test prima di appoggiarcisi); i costi (1-3 mila cicli) sono ordini di grandezza, non misure: il tripwire serve a sostituirli; il PC di prova ha processori ARM veri ma non sono Cortex-A72.
