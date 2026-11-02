# R0550: le domande a Francesco per la ratifica

*Scritto il 2 novembre 2026 (Gate 1, Sonnet 5.5); rivisto lo stesso giorno dopo la revisione indipendente del Gate 2 (modello Sonnet).* L'emendamento A3 dell'ADR-0058 (`docs/adr_0058_a3.md`) applica le tue risposte del 2 novembre: **"R0550: Q0 a; Q2 a; Q4 a; Q5 a; Q6 a; Q7 c"**. Il codice parte solo con la tua ratifica. Qui ci sono solo le scelte ancora aperte, in ordine di importanza.

**La revisione indipendente.** Una revisione fatta da una sessione separata, che ha riletto le fonti e il codice senza fidarsi dei miei documenti, li ha trovati solidi e ha chiesto correzioni (nove, quattro delle quali bloccanti). Sono tutte fatte nei documenti: il testo sulle fonti, la riga di avvio che dice quale area è mostrata (ora dice sempre la verità, anche dopo un ripiego), il modo in cui l'inizializzazione viene provata sull'host, la regola di lettura per la seduta comune con R0551, e una domanda in più per te, la D4. Nessuna correzione cambia le tue risposte né la geometria.

**Che cosa dice A3, in breve.** Si mostra la finestra standard più 8 punti di bordo per lato, come dice il manuale (AHRM, node006F) per una finestra normale: punti 121-457, cioè 672 colonne (oggi 640), righe come oggi (44-299, 512 righe). Il bordo è centrato sulla finestra standard. La macchina però disegna una riga solo fino al punto 454 (colonna 907); a destra, **le ultime 6 colonne (3 punti) non hanno dati**. La domanda D1 è su quelle.

**Tre cose da sapere.**
0. **Che cosa è una fonte e che cosa è una tua decisione (la precisazione della revisione).** Il manuale dà tre cose: il bordo di una finestra normale è di 8 punti per lato, la finestra normale è centrata, e le posizioni di partenza orizzontali sono le stesse in PAL e in NTSC; quindi il 672 centrato con 8 punti è la lettura del manuale anche per il PAL. **Il manuale non dice che cosa mostrasse davvero un monitor PAL**: dice anzi che "una parte dello schermo può non essere visibile", e la sua figura è disegnata per NTSC. Perciò "questa è la striscia che vedeva un Amiga 500 PAL" è una tua decisione (la Q0 a), non una fonte, e l'emendamento ora lo scrive così. Due confronti di basso grado, annotati ma né a favore né contro: il video YouTube della scena arancione (che tu non credi un Amiga vero) mostra circa i punti 107,6-448,3, Amiberry 97-448.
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
 (b) **Un'opzione di build per la geometria vecchia.** Contro il ragionamento di ADR-0058 (H), per analogia (H respingeva una modalità scelta dall'utente, non un'opzione di build): "un interruttore non è una decisione"; e serve comunque il percorso a tempo di esecuzione per il caso del firmware.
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

## D4. Quante righe virtuali chiede l'immagine al firmware: 3.072 (come R0546) o 2.560?

**Di cosa si tratta.** Per i buffer del flip core l'immagine chiede al firmware uno schermo più alto di quello che si vede. R0546 chiede 3.072 righe (sei buffer da 512); il firmware ne ha date 2.560 (cinque buffer), e le misure di R0546 dicono che il sesto buffer non si usa mai (oltre 2.048 righe lo scostamento non viene rispettato: il massimo è cinque). A 672 colonne, 3.072 righe sono 8.257.536 byte, 2.560 righe sono 6.881.280 byte (cinque buffer esatti).
 (a) **Tenere 3.072 righe**, la richiesta di R0546.
 (b) **Chiedere 2.560 righe**, cinque buffer e basta.
**Cosa cambia secondo il limite del firmware.** Se il limite è sulle righe (2.560): in tutti e due i casi cinque buffer, stessa immagine. Se il limite è sui byte (6.553.600): in tutti e due i casi il firmware dà meno di cinque buffer a 672 colonne (2.438 righe, quattro buffer) o rifiuta, e l'immagine torna da sola a 640 x 512, con lo stesso risultato. Nessun limite che conosciamo fa differenza sul risultato. Fa differenza su **che cosa si capisce al primo avvio**: con (a) l'unica cosa nuova rispetto alla misura di R0546 è la larghezza, quindi se la concessione è corta so che è la larghezza; con (b) cambiano due cose (larghezza e righe) e non saprei dire quale.
**Cosa propongo: (a).**
**Il rovescio, detto chiaro.** Con (a) si chiedono 1,4 MB più del necessario (il sesto buffer non serve a niente): è un rischio solo se il firmware rifiutasse per la dimensione totale, e nessuna misura lo indica. Se al primo avvio accadesse, passare a (b) è la modifica di una costante.
**Risposta suggerita:** *"D4: a."*

---

## La ratifica

Se approvi il testo di A3 così com'è (il rettangolo 672 x 512 dalle colonne 242 a 913, il regolamento del firmware della Q4, le note sugli ADR 0044, 0052, 0072, 0082 e 0084 (compresa la fine della promessa di riproduzione di R0543 nell'ADR-0084 e nell'ADR-0082), **l'inserimento di due righe nella tabella dei rifiuti dell'ADR-0084 D3.8 (è una modifica di una tabella già ratificata, non una nota: la tua frase di ratifica copre anche questa)**, la chiusura di D6.2 in orizzontale e la riscrittura di D6.5, il lavoro in `src/hal/rpi4/` soltanto):

**"R0550 A3: sì"**

Risposta tutta in una riga, se sei d'accordo con le proposte: ***"R0550 A3: sì; D1 a; D2 a; D3 a; D4 a."***

**Cosa non ti chiedo.** La seduta (cinque boot, la regola di lettura dichiarata prima, la bozza del foglio) è nella specifica (`specs/presented_area.md`, §8-§9) e la ratifichi insieme ad A3. Se fare la seduta insieme a R0551 o separata resta deciso dopo (la tua Q7 c); i blocchi del foglio sono scritti perché si possano unire (tua R0551 Q7 a: una visita, due serie di immagini).

---

**Risposta di Francesco, 2 novembre 2026, testuale: "R0550 A3: sì; D1 a; D2 a; D3 a; D4 a»"** (il segno di chiusura è suo, come ricevuto). A3 ratificato; D1 a, D2 a, D3 a, D4 a.
