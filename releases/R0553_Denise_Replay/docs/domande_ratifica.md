# R0553 — Cosa ratifichi: l'emendamento A1 all'ADR-0042 (gli sprite vuoti contano come spenti)

**Ratificato il 2026-11-08.** Le tue parole: *«R0553 A1: ratifico»*.

**Il testo completo** è `docs/adr_0042_a1.md` (revisione 2). **La revisione cieca del Gate 2** è `docs/gate2_blind_review_1.md`.

## Cosa approvi

Approvi una regola della macchina, non il codice: il codice si scrive dopo, al Gate 3.

**R1 — La nuova regola degli sprite (D1-A1).** Oggi Denise salta il lavoro degli sprite solo se nessuno sprite è acceso. Con A1 lo salta anche quando uno sprite è acceso ma vuoto, cioè quando valgono zero tutte queste cose insieme:
- i suoi due registri dati;
- i suoi due registri di scorrimento;
- la sua uscita.

La regola si controlla una volta per riga, all'inizio della riga, come oggi. Appena la demo scrive un registro di uno sprite, il salto si spegne e Denise ricalcola tutto, come oggi.

**R2 — Cosa resta diverso dentro, e perché non si vede (D2-A1).** Durante il salto resta fermo un solo numero: il contatore privato di uno sprite vuoto, quello che dice quanti pixel restano da far uscire. Senza salto conterebbe all'indietro. Nessuno può leggerlo:
- con i registri di scorrimento a zero, lo sprite emette zero, cioè trasparente, qualunque valore abbia il contatore;
- al prossimo aggancio orizzontale i due contatori ripartono entrambi da 16;
- un reset li azzera tutti e due;
- non entra in nessun hash, in nessuna riga di immagine e in nessun registro leggibile da un programma.

Il revisore l'ha verificato sul codice, campo per campo.

**R3 — La prova (D3-A1).** Finora una regola di salto si provava così: lo stato della macchina con il salto è identico a quello senza salto. Con A1 è identico **tranne due cose dichiarate per nome**:
- quel contatore;
- le chiavi delle collisioni dentro una «corsa quieta», un'eccezione che esiste già ed è ratificata (ADR-0066 D2).

Al Gate 3 ci sarà un test che confronta la macchina con e senza salto, pixel per pixel e stato per stato. Ogni versione volutamente sbagliata della regola deve essere scoperta da almeno un caso preciso, e i casi sono elencati nell'emendamento. In più c'è l'Oracolo a epsilon = 0 sui quattro titoli, sia con un core sia con i core.

**R4 — Il Frozen Reference non cambia (D4-A1).** Il Reference tiene la regola di oggi. È **la prima volta** che una regola di Denise cambia solo nella macchina: R0551 aveva corretto entrambi. Macchina e Reference resteranno diversi in un contatore privato, mai in quello che si vede o si sente. Il confronto tra i due è esattamente il lavoro dell'Oracolo (§17.8).

**R5 — Le note sui testi già ratificati (A1.7).** Alcune frasi di ADR già ratificati diventerebbero false per la macchina. Per esempio, oggi l'ADR-0042 dice «nessuno sprite è acceso, quindi nessun convertitore si ricarica». Ratificando A1 approvi anche le note datate che, al Gate 3, si aggiungono accanto a quelle frasi: nell'ADR-0042 (D1-D4), nell'ADR-0038 (D3), nell'ADR-0054 (D2) e nell'ADR-0066. I commenti nel codice si correggono di conseguenza.

## Cosa NON ratifichi

- **Le collisioni (A1.3).** È l'altra modifica di R0553: guardare solo i bit accesi invece di provarli tutti e 16. Il risultato è identico; cambia solo il modo di calcolarlo, e nessun ADR ne descrive la forma. Il revisore l'ha controllata.
- **Una correzione chiesta dal revisore** (C4): il prototipo usava un'estensione del compilatore (`__builtin_ctz`), che le regole del progetto vietano. L'ho sostituita con una forma in C standard (una tabella di De Bruijn), provata su tutti i 65.535 casi possibili, e l'ho rimisurata: costa uguale (le cifre sono nella sezione «Cosa guadagna»).

## Cosa ha detto la revisione cieca, e cosa ho cambiato

**Verdetto: FAIL WITH BOUNDED REMEDIATION.** Il meccanismo è giusto; il testo andava corretto. Ho applicato tutto nella revisione 2:
- **B1:** cinque citazioni sbagliate, corrette.
- **B2:** la bozza lasciava scegliere a una misura dopo la ratifica tra la mia regola e una più stretta (J2). Ora la scelta è fatta: la mia. Quella più stretta non scatterebbe mai su sprite fermi in certe posizioni, per esempio la posizione 0, che è quella che lascia una demo quando azzera i registri in ordine.
- **B3:** mancava l'elenco delle note sui testi ratificati. Ora c'è (R5 qui sopra).
- **C1-C5:** l'eccezione delle chiavi di collisione, i casi di test che scoprono ogni regola sbagliata, il percorso del reset, la forma in C standard e il costo nuovo (circa 40 confronti per riga invece di 24).

**Il revisore ha scritto che con queste correzioni puoi ratificare senza un secondo passaggio del Gate 2.** Le tre condizioni che poneva valgono tutte: B1 e B3 applicati, B2 risolto tenendo la mia regola, nessuna estensione del compilatore.

## Cosa guadagna, cosa costa

- **Guadagno, misurato sul computer:**
  - la regola degli sprite: −42,5 % del tempo di Denise nei tratti lenti di *Spooky Town*, quasi niente su *Capricorn One*;
  - le collisioni, nella forma in C standard: −18,5 % su *Spooky Town* e −37,6 % su *Capricorn One*, come la forma con l'estensione (−18,5 % e −38,3 %); le uscite sono identiche byte per byte;
  - le due modifiche insieme, senza SIMD: **−61,6 % su *Spooky Town* e −36,5 % su *Capricorn One***;
- **Sulla scheda** il modello stima che nei tratti peggiori Denise scenda da circa 110.000 a circa 51.000 cicli per riga, contro i 96.450 di una riga. È una stima: lo misura la tua seduta al Gate 4.
- **Costo:**
  - una regola un po' più debole da spiegare, «uguale tranne un contatore», pagata con test più severi;
  - circa 16 confronti in più per riga quando gli sprite sono attivi, una quantità trascurabile.

## Cosa non è verificato

- **Quanto si guadagna sulla scheda.** Lo dirà la seduta K con l'immagine dopo la modifica.
- **Le posizioni degli sprite fermi in *Spooky Town*:** non le ho misurate. Non serve, perché la regola scelta funziona in ogni posizione.

## Se non fai niente

R0553 resta ferma al Gate 2 e *Spooky Town* resta lenta come oggi. Niente si rompe.

## Raccomandazione

Ratificare. Prompt pronto:

> R0553 A1: ratifico.
