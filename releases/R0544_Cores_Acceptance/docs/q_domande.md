# R0544 - Domande per Francesco (in parole semplici)

Questa è la release che viene **dopo R0543** (l'accensione dei core di default, la tua seduta di stasera). La domanda di fondo è: **qual è il prossimo passo giusto della milestone *Components on Cores*?** Ho solo letto, calcolato e scritto: nessuna modifica al codice, nessun avvio sulla scheda, nessun commit, nessuna misura nuova, e non ho toccato né il ramo né i file di R0543.

**Importante: tutto dipende dal risultato di R0543.** Ho scritto questo Gate 0 supponendo che la seduta di stasera dia "tier 1" (o "tier 2" che tu accetti) e che tu dica che immagine e suono erano come al solito, così che R0543 vada in `main`. Se non va così, R0544 *non parte come descritto qui*: la prima cosa da fare sarebbe capire il problema (domanda 2).

Il documento completo è `R0544_Cores_Acceptance.md` (le domande), la ricerca è `docs/gate0_research.md` (numeri e fonti). Il controllo delle citazioni (`docs/sources/verify_quotes.sh`) dà "ALL QUOTATIONS PRESENT", 98 controlli.

**In una frase.** I numeri dicono che **un altro componente su un altro core non servirebbe**: dopo Denise, sul core 0 resta soprattutto il "processo bus" (68000, Copper, Blitter, DMA...: circa 75 mila cicli su 80 mila), che per costruzione non si può dividere. Presentazione, uscita audio di Paula e parti HAL insieme valgono al massimo il 5 % della riga, e il regolatore di velocità tiene comunque la macchina a "100": più veloce di così la scheda non lo mostra. Quello che manca per chiudere la milestone è **misurare e verificare**, non spostare altro lavoro.

Le cose da sapere prima di decidere, in breve:
 1. **Cosa chiede la milestone** (Roadmap): "l'Oracolo passa su host e scheda; la velocità è misurata in unità della scheda contro il Reference congelato". Sono due *misure*, non un'altra allocazione.
 2. **La velocità che si potrà scrivere è piccola e onesta.** Con la regola che hai ratificato (R0540, A-Q3 (a)): *Capricorn One*, fase pesante: un **minimo di 1,044** (il Reference faceva 95,75 su 100; la macchina nuova starà a 100 e non si può dire di più); *State of the Art*: circa 1,00 su tre finestre; *Workbench 1.3*: **nessuna cifra** (il Reference è sempre al limite). Non è un difetto: il regolatore tiene tutto a 100.
 3. **Mancano due cose piccole.** (i) L'Oracolo sulla scheda con i core è stato confrontato **solo su *State of the Art*** (3.141-3.168 campi), non su *Capricorn One* e *Workbench 1.3*. (ii) L'eccezione E-PRES-FULL "scade a Components on Cores", letta da te come "entro la chiusura".
 4. **Le altre cose aperte non hanno scatenanti scattati**: la misura del prefetch (serve T oltre ~90 mila, abbiamo 80,6 mila), il GIC (nessun componente ha bisogno di un'interruzione), R0510-B (tuo: aspetta la presentazione su un altro core).

---

## Q1 - La direzione

**Di cosa si tratta.** Tre strade. (a) Mettere subito un altro pezzo su un core (la presentazione, con o senza l'uscita di Paula e le parti HAL). (b) Fare la lettura di accettazione della milestone e il controllo di chiusura, senza spostare niente. (c) Altro: solo R0510-B, solo la misura del prefetch, il GIC.
**Cosa propongo: (b).** I numeri: la presentazione vale circa 4,1 mila cicli su 80,6 mila (il 5 %), Paula e le parti HAL meno di 1 mila (4,4 mila su Workbench, ma lì è una cadenza di scarico, non un costo del modello); il processo bus resta al 94 % della riga. La condizione che l'ADR-0079 aveva messo per la presentazione accanto a Denise ("se le righe da 3.680 byte costano a riportarle") **non c'è**: l'attesa di fusione vale 0,35 millisecondi ogni 5 secondi al peggio, il core 1 lavora al 49 %. Inoltre il regolatore ferma tutto a 100: nessun titolo passerebbe da "al passo" a "più veloce". (a) costerebbe due release (host e scheda) e riaprirebbe testo già ratificato (ADR-0072). (b) non chiude la porta ad (a): ci sono cinque scatenanti scritti che la riaprirebbero.
**Il rovescio, detto chiaro.** La milestone si chiuderebbe con presentazione e parti HAL ancora sul core 0, anche se la Roadmap le elenca come candidate. È ammesso ("l'allocazione è una decisione per release"), ma è tua da accettare.
**Risposta suggerita:** *"Q1: (b)."*

## Q2 - Se R0543 non va in main

**Di cosa si tratta.** R0544 ha senso solo se l'immagine che si spedisce è quella con i core. Se la tua seduta di stasera dà tier 3 o uno stop, o se dici che immagine o suono erano peggiori, `main` resta con i core spenti e **non c'è un'immagine C da confrontare col Reference**.
**Cosa propongo.** Quel caso non è una "R0544 di accettazione": la prima release sarebbe il problema trovato (con `gate-deep-investigation` per il fatto preciso). Un altro componente su un core entra in gioco **solo se** il problema dice che è un pezzo della riga del core 0 a causarlo (per esempio *Workbench* sotto 100: prima si guarda la cadenza di scarico, che non è un core). Se invece è un problema di immagine o suono, non è una questione di velocità: servirebbe un controllo sulla scheda dell'immagine spedita (la riga R-C-OUTPUT), che per R0543 avevi escluso perché nessuno aveva riportato differenze. Con tier 2 che *accetti*, si procede, e il controllo di chiusura registra il motivo del tier 2.
**Risposta suggerita:** *"Q2: sì, R0544 parte solo se R0543 va in main; altrimenti prima il problema."*

## Q3 - Quali catture danno la velocità

**Di cosa si tratta.** Per confrontare l'immagine spedita (C) col Reference servono le catture di entrambi. Il Reference lo hai già misurato il 2026-10-11 (R0540: sei avvii, versionati). Le catture di C le farai stasera in R0543.
**Cosa propongo: (a) riusare** le catture del Reference di R0540 insieme a quelle di C di R0543: nessun avvio in più. Perché: poiché C sta a 100 (al passo), l'informazione sta tutta dal lato del Reference, e le sue finestre "esatte" sono letture della sua capacità qualunque sia il giorno; R0543 stesso dice che si potrebbero riusare. L'alternativa (b): una seduta nuova con tre avvii del Reference accanto a C (circa 20 minuti, stima): toglierebbe la deriva della scheda tra i due giorni, ma non può cambiare un "minimo". Resta offerta se la lettura risulta ambigua.
**Risposta suggerita:** *"Q3: (a), riuso; (b) solo se la lettura è ambigua."*

## Q4 - Cosa conta come "velocità" della milestone

**Di cosa si tratta.** La regola che hai ratificato dice: dove il Reference è "al passo" non si scrive nessuna velocità; dove lo è la macchina nuova si scrive un minimo. Risultato atteso: minimo 1,044 su *Capricorn One*, ~1,00 su tre finestre di *State of the Art*, niente su *Workbench*. In più si può stampare, **etichettata come contesto e non come risultato**, la cifra in cicli per riga: 101,5 mila (Reference) contro 80,5 mila (immagine K): 1,26, ma sono due immagini diverse in due giorni diversi.
**Cosa propongo: confermare così.** La "capacità sopra il tempo reale, senza regolatore" è nel testo della milestone *State of the Art* (Roadmap). L'alternativa (c) di R0540, un banco senza regolatore per tutte e due le immagini, cambia le immagini e misura una macchina che non si spedisce: la lascerei lì.
**Risposta suggerita:** *"Q4: confermo la regola di R0540; la cifra in cicli solo come contesto; il banco senza regolatore resta a State of the Art."*

## Q5 - L'Oracolo sulla scheda

**Di cosa si tratta.** L'Oracolo (confronto riga per riga con l'host) con i core è stato fatto sulla scheda **solo su *State of the Art*** (come previsto dall'ADR-0079). Il set di accettazione ha tre titoli. Sull'host l'Oracolo con i core passa a epsilon = 0 su tutti e tre.
**Cosa propongo: (b) due avvii in più** con l'immagine hash H costruita per *Capricorn One* e per *Workbench 1.3* (circa 3.100 campi ciascuno, un minuto di cattura; si cambia solo il nome del dischetto, nessuna modifica al codice). Il Manifest dice che nessuna release si spedisce contro il set di accettazione senza l'Oracolo, e la Roadmap dice "su host e scheda". Il limite, dichiarato: si confronta il primo minuto di ogni titolo, non la fase pesante. L'alternativa (a): accettare *State of the Art* come lettura della scheda.
**Risposta suggerita:** *"Q5: (b), due avvii in più."*

## Q6 - L'eccezione E-PRES-FULL

**Di cosa si tratta.** Se il registro di presentazione si riempie, oggi lo svuota la macchina stessa "in linea". Era un'eccezione con scadenza ("sui core sarebbe un'attesa, che il §17.3 vieta"). L'ADR-0079 l'ha letta come "entro la chiusura della milestone". Il dato: `pres_inline` vale **0** in tutte le catture; il picco è 199-200 righe su 512.
**Cosa propongo: (a) tenerla,** correggendo la scadenza in: "vale finché la presentazione gira sul core del bus; se la presentazione va su un altro core, la sostituisce prima". Perché: con la presentazione sul core 0 lo svuotamento è una chiamata del core 0 a sé stesso, non un'attesa su un altro core. (b) sostituirla ora con un'attesa o un errore: è codice per un caso che nessuna cattura ha mai raggiunto. È una lettura tua (ADR-0072 Q4), quindi la decisione è tua.
**Risposta suggerita:** *"Q6: (a), la tengo con la scadenza corretta."*

## Q7 - R0510-B (il cambio di immagine al vblank)

**Di cosa si tratta.** La tua decisione del 2026-10-02: R0510-B aspetta la presentazione su un altro core. Un core dedicato potrebbe cambiare immagine leggendo il contatore, senza GIC. È l'unico motivo del registro per mettere la presentazione su un core, e non è un motivo di velocità: è la qualità dell'immagine (la fascia in alto, lo strappo).
**Cosa propongo: (a) lasciarla parcheggiata** e portarla alla prossima milestone che tocca la presentazione. Non serve all'accettazione e merita la sua seduta (l'immagine la giudichi tu). Se invece vuoi risolvere subito il cambio di immagine, dillo: lo scrivo come R0545 sui dati di R0544 (è la strada (a) della Q1, con uno scopo preciso).
**Risposta suggerita:** *"Q7: (a), parcheggiata."*

## Q8 - Il GIC e la misura del prefetch

**Di cosa si tratta.** G-GIC (il controllore delle interruzioni): non serve a nessun componente piazzato finora. R-SMP-PREFETCH (la tua "facoltativa" Q5): si programma solo se T supera circa 90 mila cicli; la tripwire ha letto 80,6 mila. Inoltre il prefetch riguarda il lato scrittura (righe e record nella cache L2), che è risultato a costo zero; e un T più basso non può alzare un `ratio` che il regolatore tiene già a 100.
**Cosa propongo: (a)** G-GIC passa "solo se scatta"; il prefetch non si programma, si riofferirà una volta alla chiusura. (b) programmarlo costa due sedute (una sonda di scrittura, poi un confronto) per un miglioramento che la scheda non può mostrare sul set di accettazione.
**Risposta suggerita:** *"Q8: (a)."*

## Q9 - Ambito, ADR e modello

**Di cosa si tratta.** Una release: ADR-0083 breve (le regole della lettura di chiusura, l'annotazione su E-PRES-FULL, la copertura dell'Oracolo sulla scheda), uno script di lettura col secondo lettore, due ricette di costruzione, un foglio di seduta in italiano, e il controllo di chiusura scritto come proposta (la chiusura è tua: "Chiudo ..."). Nessuna modifica a `src/`.
**Modello (regola 13, deciso una volta).** Nessuna escalation: Gate 0-5 su Sonnet, Fable solo per un fatto preciso del Gate 4 (per esempio una differenza di hash sui due titoli nuovi). Il Gate 2 alla cieca su Sonnet, come R0539 e R0543. Se scegli (a) alla Q1, i Gate 2-3 passano a Opus (meccanismo nuovo tra core, ADR-0072 riaperto), come R0542. Su Opus decidi tu.
**Risposta suggerita:** *"Q9: sì, ADR-0083, Sonnet."*

---

**Tutte le risposte suggerite in una riga:**
*"R0544: Q1 (b); Q2 sì, R0544 parte solo se R0543 va in main; Q3 (a), riuso; Q4 confermo la regola di R0540; Q5 (b), due avvii in più; Q6 (a), la tengo con la scadenza corretta; Q7 (a), parcheggiata; Q8 (a); Q9 sì, ADR-0083, Sonnet."*
