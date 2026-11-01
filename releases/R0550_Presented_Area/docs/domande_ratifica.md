# R0550: le domande a Francesco per la ratifica

*Scritto il 2 novembre 2026 (Gate 1, Sonnet 5.5).* L'emendamento A3 dell'ADR-0058 (`docs/adr_0058_a3.md`) applica le tue risposte del 2 novembre: **"R0550: Q0 a; Q2 a; Q4 a; Q5 a; Q6 a; Q7 c"**. Il codice parte solo con la tua ratifica. Qui ci sono solo le scelte ancora aperte, in ordine di importanza.

**Che cosa dice A3, in breve.** Si mostra la finestra standard più 8 punti di bordo per lato, come nel manuale (AHRM, node006F): punti 121-457, cioè 672 colonne (oggi 640), righe come oggi (44-299, 512 righe). Il bordo è centrato sulla finestra standard. La macchina però disegna una riga solo fino al punto 454 (colonna 907); a destra, **le ultime 6 colonne (3 punti) non hanno dati**. La domanda D1 è su quelle.

**Due cose da sapere.**
1. **Il margine della "p" è di 2 punti.** La scritta arancione comincia al punto 123 e l'area comincia al 121. Se il bordo del manuale non fosse esattamente questo, la "p" tornerebbe tagliata: la seduta lo vedrebbe subito.
2. **Il rischio vero è il firmware.** Cinque buffer larghi 672 sono 6.881.280 byte, 327.680 più dei 6.553.600 che oggi il firmware concede. Se il suo limite è sulle righe (2.560) resta cinque; se è sui byte scende a quattro e l'immagine **torna da sola** a 640 x 512 (la tua Q4 a). Lo si vede nel primo minuto della prima boot, su una riga `[R0550] presented area: ...`.

---

## D1. Le ultime 6 colonne a destra (punti 454-456): che cosa si vede?

**Di cosa si tratta.** Il bordo di 8 punti per lato arriva fino al punto 457, ma la riga della macchina finisce al 454 (la riga PAL ha 227 cicli di colore = 908 colonne). Le 6 colonne in fondo (0,9 % dell'immagine, circa **8 pixel su 1280** sul pannello a 720p) non hanno niente da mostrare. Le opzioni:
 (a) **Nere**, con la regola che l'immagine già ha per le colonne che una riga non produce (C-PC1, ADR-0052): nessun codice nuovo, nessun pixel inventato.
 (b) **Ripetere il colore dell'ultimo punto della macchina** (cioè il colore del bordo): niente striscia nera, ma la piattaforma inventa 6 colonne, e ADR-0058 D3 dice che non aggiunge niente.
 (c) **Fermare l'area al punto 454** (666 colonne): non si inventa niente e non c'è striscia; ma la finestra standard resta 1,5 punti più a sinistra del centro (circa 4 pixel sul pannello).

**Chi è toccato (misurato sulle immagini del Gate 0, ogni 50 campi, righe 44-299).** *Workbench 1.3*: tutte le righe finiscono con il blu del bordo, quindi con (a) si vede una striscia nera sul blu. *State of the Art*: il 79 % delle righe ha un colore diverso dal nero all'ultimo punto (il 40 % ha disegno vero lì), quindi con (a) il disegno finisce contro la striscia. *Capricorn One*: il 12 % delle righe (le scene non nere); sul nero non si vede. Sul pannello la striscia è larga come 8 pixel su 1280.

**Cosa propongo: (a).** Fra le tre è l'unica che non aggiunge né regole né pixel (C-PC1 è già ratificata), e su un vero schermo, dopo la fine della riga, il fascio è comunque in cancellazione. (Quest'ultima frase è un ragionamento, non una fonte: la posizione della cancellazione orizzontale non è in nessun manuale.)
**Il rovescio, detto chiaro.** Con (a) su *Workbench 1.3* e su *State of the Art* c'è una striscia nera sottile che una macchina vera, forse, non mostrava; è visibile se la cerchi. La seduta te la fa giudicare ("nessuna / sottile / evidente") e se la trovi evidente la scelta passa a (b) o (c): è il costo di una modifica piccola (il ciclo di riempimento).
**Nota della sessione.** Sul pannello l'immagine 672 x 512 viene ingrandita a circa 945 x 720 e messa al centro dei 1280, con fasce nere ai due lati (da verificare alla prima boot). Le 6 colonne nere stanno quindi **sul bordo destro dell'immagine, attaccate alla fascia nera**. Non si vede una "striscia nera sul blu": il bordo blu di *Workbench 1.3* finisce solo 3 punti prima a destra che a sinistra.
**Risposta suggerita:** *"D1: a."*

## D2. Finisce la promessa "`-DAMINDS_FLIP_CORE=OFF` riproduce l'immagine di R0543, byte per byte"?

**Di cosa si tratta.** R0546 aveva promesso che con quell'opzione si riottiene l'immagine di prima. L'area larga non è un'opzione ma il nuovo comportamento di tutte le immagini: ogni immagine che usa il driver dello schermo cambia, e quella promessa non si può più mantenere. Gli script di identità che confrontano le immagini con vecchie somme (`flip_identity`, `cores_offbuild_identity`, `cores_default_identity`, `r0546_off_identity`) sono già spenti nel `verify` e non si rieseguono. Resta una prova nuova, per funzioni: tutto ciò che non è nel driver dello schermo, e tutta la macchina, restano identici.
 (a) **La promessa finisce**; l'immagine di prima resta come file (`kernel8-r0549-shipped.img`) e il Reference ha il suo tag.
 (b) **Un'opzione di build per la geometria vecchia.** Contro ADR-0058 (H): "un interruttore non è una decisione"; e serve comunque il percorso a tempo di esecuzione per il caso del firmware.
**Cosa propongo: (a).**
**Il rovescio, detto chiaro.** Non si potrà più ricostruire dal sorgente l'immagine di R0549 con un'opzione; chi vuole il vecchio comportamento deve tornare a quel commit.
**Risposta suggerita:** *"D2: a."*

## D3. Se il firmware rifiuta la seconda richiesta (molto improbabile)

**Di cosa si tratta.** Per tornare a 640 x 512 dopo un'assegnazione troppo piccola, l'immagine fa una **seconda** richiesta al firmware dopo che la prima era andata a buon fine. Nessun registro dice che il firmware accetta una seconda assegnazione di dimensione diversa (le immagini di collaudo ne fanno più di una per avvio, ma con la stessa dimensione). Se la rifiuta:
 (a) **L'inizializzazione fallisce come oggi quando non c'è schermo**: nessuna immagine, e la riga di avvio lo dice. Semplice; la seduta si ferma e te lo scrivo.
 (b) **Si tiene la prima assegnazione larga (meno di 5 buffer, flip spento, tearing)**: richiede di salvare e ripristinare lo stato e presuppone che il firmware sia rimasto com'era dopo una richiesta fallita, cosa che nessuno sa.
**Cosa propongo: (a).** È l'unica che non si basa su un'ipotesi sul firmware, e l'evento si vede nel primo minuto della prima boot senza rischiare niente di più.
**Il rovescio, detto chiaro.** Con (a), nel caso peggiore, la boot non mostra niente e la release torna da te con la misura, prima di qualsiasi altra idea.
**Risposta suggerita:** *"D3: a."*

---

## La ratifica

Se approvi il testo di A3 così com'è (il rettangolo 672 x 512 dalle colonne 242 a 913, il regolamento del firmware della Q4, le note sugli ADR 0044, 0052, 0072 e 0084, la chiusura di D6.2 in orizzontale e la riscrittura di D6.5, il lavoro in `src/hal/rpi4/` soltanto):

**"R0550 A3: sì"**

Risposta tutta in una riga, se sei d'accordo con le proposte: ***"R0550 A3: sì; D1 a; D2 a; D3 a."***

**Cosa non ti chiedo.** La seduta (cinque boot, la regola di lettura dichiarata prima, la bozza del foglio) è nella specifica (`specs/presented_area.md`, §8-§9) e la ratifichi insieme ad A3. Se fare la seduta insieme a R0551 o separata resta deciso dopo (la tua Q7 c); i blocchi del foglio sono scritti perché si possano unire (tua R0551 Q7 a: una visita, due serie di immagini).
