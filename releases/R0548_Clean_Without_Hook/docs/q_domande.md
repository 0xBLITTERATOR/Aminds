# R0548 - Domande per Francesco (in parole semplici)

Questa è la release del "livello 2" che hai deciso il 2026-10-31: *"R0546: correzione D9; poi release per il livello 2"*. Livello 1 (già fatto in R0546) ha tolto l'aiuto all'audio ("hook") dalla pulizia di cache **della pubblicazione**. Livello 2: toglierlo da **ogni** pulizia di cache del framebuffer, in ogni immagine, anche quella spedita, con una seduta per misurare audio e tastiera. Ho solo letto, calcolato e scritto: nessun codice, nessuna scheda toccata.

Il documento completo è `R0548_Clean_Without_Hook.md`; la ricerca è `docs/gate0_research.md`.

**Le cose da sapere prima di decidere, in breve:**
 1. **Nell'immagine spedita il livello 2 cambia quasi niente mentre giochi.** Dopo l'avvio del core 2 il core 0 non fa più pulizie con l'hook. Resta solo la pulizia iniziale del framebuffer, una volta all'avvio, prima che l'Amiga parta.
 2. **Il cambiamento vero cade nelle immagini che non spedisci** (quelle senza core flip, le H, i banchi): lì ogni presentazione perde 20 chiamate all'hook.
 3. **L'audio ha margine** (la catena DMA tiene almeno 23 ms; la pulizia senza hook costa circa 1,2-1,6 ms; il massimo visto in gioco è 14 ms). **La tastiera no, o non si sa:** il FIFO di ricezione è 16 byte (profondità non confermata da una fonte), col mouse in movimento si riempie in circa 8,6 ms, e *State of the Art* già oggi lascia la tastiera senza servizio per 11,7-14 ms. Nessuna cattura ha mai avuto traffico di tastiera su quel titolo.
 4. **Non si trova ancora l'accesso che si blocca davvero.** Il livello 2 toglie il posto da cui l'hook viene chiamato, non lo spiega.
 5. **Il fallback audio "a polling"** (se il DMA non parte) senza hook andrebbe a scatti per costruzione: la pulizia dura più dei 577 µs del suo FIFO. Non è mai successo nelle catture (sempre DMA).

---

## Q0 - (aggiunta dalla sessione) La premessa è cambiata: aprire R0548 o no?

**Di cosa si tratta.** Quando hai deciso il livello 2 (31 ottobre, "poi release per il livello 2"), l'immagine spedita era ancora quella di R0543: puliva il framebuffer **con l'hook a ogni campo**. Lo stesso giorno R0546 è stata congelata e ora l'immagine spedita è quella con il core flip e il taglio, che **ha già il livello 1**: verificato nel codice (`main.c:1393-1400`), in gioco il core 0 pulisce solo senza hook. Il livello 2 quindi, nell'immagine spedita, cambia solo la pulizia iniziale all'avvio. Il cambiamento vero cade nelle immagini di misura (H, S, banchi), dove l'hook dentro la pulizia del flip **non si è mai bloccato** in tutte le sedute registrate.
 (a) **Non aprire R0548 come release.** Il livello 1 copre già l'immagine spedita in gioco. Il resto diventa una riga del registro per la chiusura dell'audit: proprietario la prossima release che tocca quelle pulizie, che scatta se un hook si blocca in qualsiasi immagine. Il numero R0548 resta registrato come non aperto (gli identificativi non si riusano).
 (b) **Aprirla come hai deciso**: ADR-0085, l'hook tolto da tutte le pulizie, tutte le immagini ricostruite, una seduta. Allora valgono Q1-Q7 qui sotto.
**Cosa propongo: (a).** Nell'immagine che usi R0548 non cambia nulla mentre giochi. Costerebbe un ADR, quattro Gate e una seduta per togliere un rischio che nelle immagini di misura non si è mai visto. Inoltre non trova l'accesso che si blocca, e manderebbe a scatti il fallback audio a polling (punto 5 sopra).
**Il rovescio, detto chiaro.** Con (a) l'hook resta nella pulizia del flip delle immagini H, quelle delle sedute dell'Oracle (anche quella di R0550). Se un giorno una di quelle si bloccasse, si perderebbe una seduta e la riga scatterebbe.
**Una cosa vera in ogni caso.** La ricerca ha trovato un rischio **che c'è già adesso**, indipendente dal livello 2. Su *State of the Art* la tastiera resta senza servizio fino a 14 ms, e col mouse in movimento il FIFO di ricezione si riempie in circa 8,6 ms (la profondità di 16 byte non è confermata da una fonte). Nessuna cattura ha mai avuto traffico di tastiera su quel titolo. Propongo comunque, con (a) o con (b), una boot dell'immagine spedita attuale su *State of the Art* con l'RP2040 collegato e il mouse mosso, alla prossima seduta che fai (quella di R0550): è una misura, nessun codice.
**Risposta suggerita:** *"R0548 Q0: a; boot tastiera alla prossima seduta sì."*

---

## Q1 - Dove finisce "pulizia di cache del framebuffer"?

**Di cosa si tratta.** Le tue parole dicono "pulizia di cache". Nel driver ci sono anche due attese della mailbox del firmware (`mbox_call`) che chiamano lo stesso hook: non sono pulizie, ma sono nello stesso file e sono l'origine storica dell'hook (R0447: 1.846 µs di attesa che facevano scricchiolare l'audio). Nell'immagine spedita, dopo l'avvio, non vengono più raggiunte.
 (a) **Solo le pulizie** (init, flip, pubblicazione senza taglio). Le attese della mailbox, SD e UART tengono l'hook.
 (b) **Tutto il driver framebuffer**: niente hook nemmeno nelle attese della mailbox.
**Cosa propongo: (a).** È quello che dicono le tue parole e il registro ("l'hook resta nelle attese lunghe"); (b) cancella la cura di R0447 per le immagini che fanno il flip dal core 0.
**Il rovescio, detto chiaro.** Con (a) l'hook resta in quattro luoghi: se l'accesso che si blocca può succedere anche lì, il livello 2 non lo cura.
**Risposta suggerita:** *"Q1: a."*

## Q2 - Procedere comunque? E cosa fa il fallback audio "a polling"?

**Di cosa si tratta.** Due parti.
 *(i)* Visto che l'immagine spedita cambia quasi niente in gioco, la release serve ancora? (a) **Sì, come hai deciso** (uniformità, nessuna pulizia con hook in nessuna immagine, la seduta misura che non si è rotto niente); (b) sì, ma la seduta si limita al confronto sull'immagine spedita; (c) non aprirla e riportare il tema alla chiusura.
 *(ii)* Il fallback audio "a polling" (quando il DMA non parte; mai visto nelle catture) senza hook va a scatti durante ogni pulizia. (a) **Lo accetto e lo dichiaro** nell'ADR (il fallback è già "degradato" per definizione); (b) l'hook resta solo nel fallback, scelto a runtime (contro le tue parole); (c) in quel caso la pulizia non parte (cambio più grande).
**Cosa propongo: (i) a; (ii) a.** Il tuo ordine è chiaro e il costo è piccolo; il fallback non è mai stato usato in cattura.
**Il rovescio, detto chiaro.** Se mai l'audio cadesse nel fallback, con (ii) a non lo salveremmo più dalle pulizie.
**Risposta suggerita:** *"Q2: i a; ii a."*

## Q3 - Come lo scrivo nelle regole?

**Di cosa si tratta.** Il livello 1 è stato una nota in ADR-0056 D7. Il livello 2 inverte due regole che hai ratificato (ADR-0056 D7 e ADR-0052 A1.1). (a) **Un ADR nuovo, ADR-0085**, breve, con le note nei due ADR; (b) solo una nota in ADR-0056 D7 come al livello 1 (resta contraddittorio ADR-0052 A1.1).
**Cosa propongo: (a).** Il prossimo numero libero è 0085. Lo ratifichi prima del Gate 3.
**Il rovescio, detto chiaro.** Un ADR in più da leggere e ratificare.
**Risposta suggerita:** *"Q3: a."*

## Q4 - Quante boot nella seduta?

**Di cosa si tratta.** (a) **Quattro**: l'immagine nuova su *State of the Art*, *Capricorn One*, *Workbench 1.3*, più l'immagine spedita di adesso (`kernel8-r0549-shipped.img`) su *State of the Art* come riferimento per la tastiera, con lo stesso copione di tastiera e mouse. (b) Tre (solo la nuova), senza riferimento per la tastiera. Il test di scrittura non c'è (come R0549).
**Cosa propongo: (a).** Senza il riferimento non si capisce se un eventuale byte perso viene dal livello 2 o c'era già.
**Il rovescio, detto chiaro.** Una boot in più per te, circa 4-5 minuti.
**Risposta suggerita:** *"Q4: a."*

## Q5 - La tastiera: puoi pilotare l'RP2040 durante la seduta?

**Di cosa si tratta.** Per misurare la perdita di tastiera serve traffico vero: l'RP2040 collegato, qualche tasto premuto e il mouse mosso (come in R0474: circa 30 secondi di mouse) durante *State of the Art*. Nelle catture di R0546/R0549 il contatore dei pacchetti era quasi sempre 0. (a) **Sì**: copione identico sulla boot di riferimento e sulla nuova; (b) no: la perdita di tastiera non si misura, la regola resta solo sull'audio e il resto è registrato come non misurato.
**Cosa propongo: (a), se puoi.** È l'unica misura che nessuna cattura ha mai fatto su quel titolo.
**Il rovescio, detto chiaro.** Muovere il mouse a comando per tutta la demo non è comodo; basta la parte con la musica.
**Risposta suggerita:** *"Q5: a."*

## Q6 - La regola di superamento (bozza, prima di ogni cattura)

**Di cosa si tratta.** Dichiarata ora, solo con numeri già visti: **P1** nessun blocco fino a fine titolo (260/285/200 s), niente `FATAL`/`WARNING`, `ratio=100`, `throttled=0`; **P2** audio: `fifo_empty_drains=0`, `dma_hold_episodes=0`, `dma_late_links=0`, `late=0`, `fallback=none`, `min_fresh_segments` ≥ 5; **P3** (solo riportati, non soglie) i massimi di buco e il riempimento minimo, confrontati col riferimento; **P4** tastiera: i contatori di perdita non superano quelli della boot di riferimento, e i pacchetti dimostrano che il traffico c'era; **P5** immagine come prima (`mix=0`, `fstall=0`, le tue parole sul tearing). Il tuo orecchio ("immagine e suono come sempre") giudica, come per R0546 e R0549. Lo leggono due lettori (Python e Perl).
 (a) **Va bene com'è**; (b) la cambi tu.
**Cosa propongo: (a).**
**Il rovescio, detto chiaro.** P3 non è una soglia perché non so ancora quanto varia un massimo di buco da una boot all'altra (11.730 contro 14.034 µs sullo stesso titolo con immagini diverse).
**Risposta suggerita:** *"Q6: a."*

## Q7 - Uno strumento nuovo nell'immagine spedita?

**Di cosa si tratta.** Per legare una perdita di tastiera a un buco servirebbe un contatore "il più lungo intervallo tra due letture della tastiera" (e uno per la durata della pulizia). Cambierebbe la riga di stato, che quattro script di grammatica controllano. (a) **Nessuno nell'immagine spedita**: bastano i contatori che ci sono; (b) sì, un campo in più; (c) solo in un'immagine di banco, non in quella spedita.
**Cosa propongo: (a).** Il livello 2 non cambia l'immagine spedita in gioco; la riga di stato resta quella che hai approvato.
**Il rovescio, detto chiaro.** Se la seduta mostra una perdita, non avrò una causa misurata: servirebbe (c) in una seduta successiva.
**Risposta suggerita:** *"Q7: a."*

---

**Solo se Q0 è (b) - risposta tutta in una riga, se sei d'accordo con le proposte dell'agente:** *"R0548: Q1 a; Q2 i a, ii a; Q3 a; Q4 a; Q5 a; Q6 a; Q7 a."*
