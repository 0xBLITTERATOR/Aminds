# R0546 - Domande per Francesco (in parole semplici)

Questa è la release che **riapre R0510-B** (il "tearing" che vedi sulla scheda), come hai deciso il 2026-10-15: *"R0510-B: riapri come R0546, prima della chiusura."* Viene dopo R0544 (a cui non toglie niente) e prima della chiusura di *Components on Cores*. Ho solo letto, calcolato e scritto: nessuna modifica al codice, **nessun avvio sulla scheda**, nessun commit. Ho riscaricato due documenti pubblici (il manuale BCM2711 e la pagina del firmware, identici a quelli che il progetto già conserva) per controllare una cosa, e ho cancellato i file di lavoro.

Il documento completo è `R0546_Flip_Core.md` (le domande), la ricerca è `docs/gate0_research.md` (numeri e fonti). Il controllo delle citazioni (`docs/sources/verify_quotes.sh`) dà "ALL QUOTATIONS PRESENT" (159 controlli).

**In una frase.** Il tearing nasce perché il cambio di immagine ("flip") lo fa il core 0 **quando ha finito di calcolare il campo**, un momento che non ha nessun rapporto con quello in cui lo schermo ricomincia da capo (il "vertical blank"). Un passo della macchina può durare fino a 13 millisecondi, mentre il vertical blank dura 0,8 millisecondi: dal core 0 non lo si può centrare. Un core libero (il 2) non ha passi da aspettare: può guardare l'orologio e fare il flip al momento giusto, senza interrupt e senza GIC.

Le cose da sapere prima di decidere, in breve:
 1. **I "tearing" sono forse due, e un core libero ne cura uno solo.** (T1) Il flip cade a metà schermo: questo lo cura il core 2. (T2) A volte l'immagine mostrata contiene le prime righe del campo *dopo* sopra le righe del campo *prima*, perché il disegno del campo nuovo comincia prima del flip: l'hai già deciso il 2026-10-06 ("Form H", ADR-0072 Q7) e succede su *State of the Art* in 1.029 immagini su 12.800, nella parte alta, proprio dove vedi il difetto. Su *Capricorn One* e *Workbench 1.3* non succede mai. Nessun dato sulla scheda dice quale dei due vedi: per questo propongo un contatore che li separa.
 2. **Per sapere *quando* è il vertical blank servono solo l'orologio di sistema (documentato) e il comando "vsync" del firmware (misurato sulla scheda: aspetta circa un periodo, 19,99 ms).** I registri dello schermo (HVS, Pixel Valve) **non hanno nessuna fonte autorizzata**: il manuale BCM2711 li nomina solo come nomi di interrupt. Non li uso.
 3. **Non sappiamo ancora *dove* cade il flip rispetto al vero vertical blank.** Il comando del firmware ritorna in ritardo di una quantità che nessuno ha misurato direttamente (≥ 1,5 ms è una deduzione del 2026-10-02). L'unico modo di saperlo è vederlo: **un'immagine di calibrazione** (due schermate molto diverse, bianca e nera, scambiate a 50 Hz con una fase che cambia) e una tua seduta breve in cui **fotografi o descrivi dove cade la riga di separazione**. Niente giudizi: è una misura.
 4. **Una regola di successo dichiarata prima di ogni cattura**, con un contatore sulla scheda (quando è stato chiesto ogni flip, quanto ci mette la scheda, quanti flip persi) e **le tue parole come giudizio finale**, come per R0543. E una regola di arresto: se la calibrazione mostra che nessuna fase può cadere sempre nel vertical blank, la release si ferma e torna da te.
 5. **Tutto in `src/hal/rpi4/`**: niente in `src/machine`, niente nel Reference. L'Oracolo non può cambiare.

---

## Q1 - Il meccanismo

**Di cosa si tratta.** Tre strade. (a) Un **"operaio del flip" sul core 2**: il core 0 continua a disegnare e a pulire la cache, e *pubblica* l'immagine finita; il core 2 fa il flip al momento giusto. (b) Spostare sul core 2 **tutta la presentazione** (disegno, scarico del registro, audio): è più grande, ci vogliono due release e scatta E-PRES-FULL. (c) Lasciare parcheggiato.
**Cosa propongo: (a).** È quello che volevi il 2026-10-02 ("la presentazione su un altro core, che fa il flip leggendo il contatore"). Con (b) si sposta anche l'audio per un guadagno di circa il 5 % del core 0 e nessun vantaggio contro il tearing.
**Il rovescio, detto chiaro.** Il core 2 resterà acceso a girare in attesa: un core in più al lavoro (temperatura; il controllo `throttled` della scheda c'è già).
**Risposta suggerita:** *"Q1: (a)."*

## Q2 - Il taglio al marcatore di campo (il secondo tearing)

**Di cosa si tratta.** Oggi, quando un passo della macchina attraversa la fine del campo, le prime righe del campo nuovo finiscono nello stesso buffer del campo vecchio prima del flip. Su *State of the Art* è l'8 % dei campi, sempre nella metà alta. Tu l'hai accettato il 2026-10-06 per non cambiare l'immagine della scheda in una release che spostava solo dove gira la presentazione. Ora la release esiste *per* il tearing. (a) Cambiare buffer **proprio al marcatore di fine campo**, con un interruttore a parte: ogni immagine mostrata contiene un solo campo. (b) Tenere com'è.
**Cosa propongo: (a).** Costa quasi niente una volta che il flip è separato, e senza di esso un flip perfetto potrebbe lasciarti il tearing. Il contatore `mix` dirà quanti campi misti restano.
**Il rovescio, detto chiaro.** Cambia l'immagine su circa 1.029 campi su 12.800 di una demo (è un artefatto del nostro modo di cambiare buffer, non dell'Amiga: la nota di ADR-0072 lo dice). È una convenzione tua, per questo la chiedo.
**Risposta suggerita:** *"Q2: (a)."*

## Q3 - Le fonti

**Di cosa si tratta.** Per le informazioni sullo schermo abbiamo solo (a) l'orologio di sistema e il comando "vsync" del firmware. Si potrebbe (b) **ammettere una fonte nuova** per i registri dello schermo (per esempio il driver Linux `vc4`, come ipotesi, citato e mai copiato): ADR-0073 lo prevede come decisione tua.
**Cosa propongo: (a).** Le fonti che abbiamo bastano per provare; la seduta di calibrazione dice se bastano davvero; se non bastano, la regola di arresto te lo riporta con la misura in mano e allora si può discutere (b).
**Risposta suggerita:** *"Q3: (a)."*

## Q4 - La sequenza

**Di cosa si tratta.** Una release sola, in due parti. Parte A: il protocollo di scambio dei buffer (provato sul computer con più thread e controlli esaustivi), l'operaio sul core 2, il contatore, l'immagine di calibrazione. **Seduta (a)**: è tua, circa 15 minuti, una misura, nessun verdetto. Parte B: l'integrazione e l'immagine "di prodotto". **Seduta (b)**: tua, giudicata (sei avvii come R0543 più il controllo dell'immagine). In mezzo, i numeri (quanti buffer, la fase) li fissa la misura. Oppure due release separate (calibrazione, poi macchina).
**Cosa propongo: una release.** Le incognite sono numeri, non un'altra architettura; un secondo ciclo di ADR non serve.
**Risposta suggerita:** *"Q4: una release, due sedute, con la regola di arresto."*

## Q5 - Il ritardo dell'immagine

**Di cosa si tratta.** Un flip fatto al vertical blank mostra ogni campo in media mezzo periodo (10 ms) più tardi di oggi, al massimo uno (20 ms), rispetto all'audio. È una convenzione di "Platform Output".
**Cosa propongo: accettare.** È il prezzo di un flip senza tearing e sta molto sotto la soglia a cui ci si accorge di un disallineamento tra immagine e suono; il controllo elastico dell'audio non cambia.
**Risposta suggerita:** *"Q5: sì."*

## Q6 - La seduta di calibrazione e la regola di successo

**Di cosa si tratta.** (i) Nella seduta (a) vedrai due schermate (bianca e nera, con un righello numerato) scambiate a 50 Hz; la riga in cui il bianco incontra il nero è il punto dove il flip è caduto. Ogni pochi secondi la "fase" cambia (la scheda scrive sulla seriale quando). Puoi **fotografare lo schermo** col telefono (una foto con esposizione di almeno un cinquantesimo di secondo mostra la riga ferma) oppure **descrivermela a parole** (in alto, a metà, in basso, o nessuna riga). (ii) La regola della seduta (b): il contatore (flip vivi, puntuali, ancorati, pochi persi) **e le tue parole** sulle scene che conosci: *State of the Art* da t=155 a t=190, il finale con le ballerine, le parole all'inizio; *Capricorn One* e *Workbench 1.3* al desktop e in movimento. "Come prima" è uno STOP con un rapporto; "sparito" passa; "meno" è parziale e dice quale scena resta.
**Cosa propongo: sì alla regola; foto se è comodo, parole se no.** Il contatore dice quando il flip è stato *chiesto*; solo lo schermo dice dove è *caduto*.
**Risposta suggerita:** *"Q6: sì alla regola; foto (oppure: parole)."*

## Q7 - Chi fissa i numeri dopo la seduta (a)

**Di cosa si tratta.** Il numero di buffer (3 o 4), la fase del flip e le soglie della regola sono misure. (a) Li fisso io entro i limiti scritti nell'ADR-0084, li annoto, e li metto nel foglio di istruzioni della seduta (b) **prima che tu avvii**: puoi opporti lì. (b) Ognuno torna da te per una ratifica.
**Cosa propongo: (a).** Non sono architettura; (b) aggiunge un passaggio per ogni numero.
**Risposta suggerita:** *"Q7: (a)."*

## Q8 - L'accensione di default

**Di cosa si tratta.** (a) L'immagine spedita ottiene il "flip core" acceso alla chiusura, ma va in `main` **solo se la seduta (b) passa e tu dici che immagine e suono erano come al solito** (la regola di ADR-0082 D3). (b) Una release a parte dopo, come R0543 dopo R0542.
**Cosa propongo: (a).** La seduta di prodotto avvia già la configurazione spedita; se non passa, resta spenta e il ramo resta come prova.
**Risposta suggerita:** *"Q8: (a)."*

## Q9 - R0544 e il resto del registro

**Di cosa si tratta.** R0544 va avanti (le sue sedute usano immagini "hash" costruite senza questa opzione, quindi restano valide); il suo controllo di chiusura aspetta questa release, e la tua seduta (b) è la lettura di chiusura dell'immagine spedita. **E-PRES-FULL resta, non scatta**: scatta solo se si sposta anche il disegno sul core 2 (Q1 b). **G-GIC resta "solo se scatta"**: qui non serve nessuna interruzione. In più chiedo che il responsabile di R0544 metta una precisazione su due frasi della sua bozza ADR-0083 (D3: "R0546 è la release che dovrebbe farla scattare"; D4: "Q7 superata da R0546"): sono giuste per la release, non per E-PRES-FULL se resta (a).
**Cosa propongo: (a).**
**Risposta suggerita:** *"Q9: sì."*

## Q10 - Portata, ADR e modello

**Di cosa si tratta.** Un ADR-0084 breve (D1-D11); i Gate 0, 1, 4, 5 su Sonnet; **i Gate 2 e 3 su Opus** (regola 13: architettura nuova davvero, come per R0542: un secondo operaio con regole opposte a quelle di Denise, un mailbox che cambia proprietario, un protocollo di buffer senza lock); Fable solo per un fatto preciso. Niente in `src/machine`, niente in `include/`, niente nel Reference; le sedute sono solo tue.
**Cosa propongo: sì.**
**Risposta suggerita:** *"Q10: sì, ADR-0084, Gate 2-3 su Opus."*

---

**Risposta tutta insieme, se concordi con tutto:** *"R0546: Q1 a; Q2 a; Q3 a; Q4 una release; Q5 sì; Q6 sì, foto; Q7 a; Q8 a; Q9 sì; Q10 sì, ADR-0084, Opus."*
