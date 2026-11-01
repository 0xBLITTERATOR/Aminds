# R0547 — domande per Francesco

Parole sue, registrate: "una precisazione su AMiberry la musica finisce contemporanemente a quando la ballerina su sfondo bianco scompare dalla scena e si vedono i titoli di coda su sfondo bianco."

Che cosa ho trovato, in breve: sulla nostra macchina la musica finisce **3,15 secondi prima** della ballerina che scompare (campo 12.612 contro 12.770). Il tuo 3,64 s torna entro l'errore del cronometro a mano. La musica dura sempre 204,3 s (e' pilotata dal timer della CIA, non dal quadro); e' il quadro che da noi dura 3 s di troppo. Con la regola 1 dell'esperimento di R0507 la musica finisce insieme alla pagina bianca. Dettagli in `findings.md`.

Le domande servono solo a misurare meglio; nessuna blocca niente.

1. **Amiberry, con un cronometro piu' preciso.** Puoi registrare lo schermo (o il telefono davanti al monitor, con l'audio) mentre Amiberry fa girare la demo dall'inizio alla fine? Mi servono due istanti, letti sul filmato con il tempo: (a) quando la ballerina scompare e arriva la pagina bianca con i titoli, (b) quando smette l'ultimo suono. Cosi' il distacco si legge a un decimo di secondo invece che a mezzo secondo.
2. **Da dove parte il tuo cronometro?** Hai detto "primo frame dopo la schermata bianca, quando si intravede una mano muoversi". Dai tuoi secondi, il nostro conteggio parte dentro la dissolvenza dal bianco al blu (circa 5 s dall'avvio), non dal primo movimento forte della scena (circa 13 s). Era quello che intendevi, la dissolvenza, oppure un altro momento? Non cambia il distacco, ma mi serve per confrontare i numeri.
3. **Le impostazioni di Amiberry.** Quale velocita' del floppy (100 % o turbo) e quale modo CPU/chipset (cycle-exact oppure no) hai usato nel cronometraggio? La velocita' del floppy sposta la durata del quadro, non della musica.
4. **A500 vero.** Se hai ancora l'Amiga a portata di mano: il distacco tra la fine dell'ultimo suono e la scomparsa della ballerina, anche a occhio in secondi interi. E' il numero che deciderebbe se il comportamento di Amiberry (distacco zero) e' quello della macchina vera.
5. **Il lampeggio della ballerina.** Sulla nostra macchina, nella scena della ballerina su sfondo bianco, ogni 4 campi 2 mostrano la figura e 2 sono neri. Sul vero A500 o su Amiberry la scena lampeggia cosi', o e' fissa? (E' un'altra possibile differenza; non e' stata studiata qui.)
6. **Decisione tua, solo dopo le misure.** Se le risposte 1 e 4 confermano distacco zero fuori dalla nostra macchina, vuoi che R-BL-IDLE (la regola del blitter sui cicli liberi) venga riaperto come correzione del Reference (procedura base piu' patch, ADR-0023 A1)? Non lo propongo adesso.

## Risposte

- 2026-10-31, domanda 4, parole sue: "non ho un A500 vero". La misura su hardware vero deve venire da un'altra fonte, per esempio una registrazione pubblicata di un A500 di serie senza acceleratore (R0507 aveva usato un video con ACA500+, che non è di serie).
- 2026-10-31, un video trovato da lui: https://www.youtube.com/watch?v=89wq5EoXy-0 ("Spaceballs - State of the Art - Amiga Demo (HD 50fps)", canale RetroDemoScene, 2 nov 2014, durata 4:12; la descrizione dice "now in HD 50 fps! (See Below)"; macchina vera o emulatore non ancora letto). Parole sue: "Comunque su quel video l'audio termina a 4.07" e "la ballerina scompare su fondo bianco esattamente a 4minuti e 07 secondi, come da immagine in allegato." (due schermate a 4:07, prima con la ballerina, poi la pagina bianca; tenute fuori da git, `logs/r0547_photos/`). Quindi nel video la musica e la scomparsa della ballerina cadono nello stesso secondo, come su Amiberry.
- 2026-10-31, parole sue: "voglio che aminda abbia questo comportamento che mi sembra verosimile" (il comportamento del video: la musica finisce con la ballerina).
- 2026-10-31, parole sue: "i titoli su fondo bianco companioni qualche attimo dopo sempre a 4:07 come da screen allegato". La pagina finale del video dice "SKID ROW DEBUGGED IT.. How could this demo win???? Lame programming and useless trackloader": è la versione rifatta da Skid Row (caricatore sostituito). **Il nostro ADF (sha256 della riga di R0547) mostra la stessa pagina** (rendering sull'host, campo 12.850, sessione 2026-10-31): il video e Aminds girano la stessa versione, quindi il confronto è tra lo stesso disco.
- 2026-10-31, parole sue: "2. la musica parte a 0:43 secondi". Nel video la musica dura quindi 4:07 − 0:43 = 204 s (±1 s, letture al secondo): uguale ai 204,3 s della nostra macchina (il ritmo della CIA è giusto). Dalla partenza della musica alla pagina finale il video fa 204 s ±1; il Reference 207,4 s; la regola 1 di R0507 204,3 s.
- 2026-10-31, parole sue: "1. il video parte già con lo schermo tutto bianco e a 00:01 (dopo un secondo) sono già vidibili parti dello sfondo nero". Sulla macchina (host, sessione): lo schermo è tutto bianco dal campo 106 e il bianco si rompe al campo 240, uguale con la regola 1 (scratch, `62c53946` + solo il frammento della regola 1). Preso il campo 240 come lo 0:00-0:01 del video (±1 s):

| dal bianco che si rompe | video | Reference oggi | regola 1 |
|---|---|---|---|
| partenza della musica | 42-43 s | 42,8 s | 41,8 s |
| pagina finale | 246-248 s | **250,6 s** | **246,5 s** |
| durata della musica | 204 s ±1 | 204,3 s | 204,3 s |

  La partenza della musica non distingue (1 s, dentro la lettura al secondo); la pagina finale sì: il video sta con la regola 1 e non con il Reference, di 3-4 s. Il video resta di provenienza non letta (macchina vera o emulatore), quindi è un indizio, non una fonte primaria.

### Correzione della sessione (2026-10-31, dopo il congelamento di R0546)

Nel messaggio precedente la sessione aveva scritto che la regola 1 "è la correzione verso cui puntano le prove". **È detto troppo, e lo correggo qui senza riscriverlo.** Rileggendo R0507 (`releases/R0507_Blitter_Idle_Cycles/R0507_Blitter_Idle_Cycles.md`, sezioni "Francesco's answer" e "Original hardware, by video") ci sono tre prove contrarie già registrate:

1. **Amiberry in cycle-exact 1×** (sue catture del 2026-10-01) mostra il pettine di contorni delle mani nella scena d'apertura, come il Reference. **La regola 1 il pettine lo toglie** (29 passi persi → 0). Un Amiberry che ha il pettine si comporta come il Reference, non come la regola 1, almeno in quella scena.
2. **Un altro video su macchina vera** (<https://www.youtube.com/watch?v=SMDau8msLrY>, A500 con ACA500+): sua lettura di allora, "la musica finisce qualche attimo prima della pagina finale". Questo sta con il Reference (3,15 s), non con la regola 1. Il caveat dell'ACA500+ resta.
3. **vAmiga** applica entrambe le regole e arriva alla pagina finale verso il campo 12.750, vicino al Reference (12.770): qualcos'altro nel suo modello è più lento del nostro.

Quindi abbiamo due video e Amiberry che non dicono la stessa cosa, e un elemento che li distingue senza cronometro: **il pettine nella scena delle mani**. Con la regola 1 non c'è; sul Reference e su Amiberry cycle-exact c'è. Le domande nuove sono a lui (messaggio di chat dello stesso giorno): il pettine nel video 89wq5EoXy-0 nei primi 10-20 s, e le impostazioni di Amiberry (cycle-exact o no) quando ha visto la musica finire con la ballerina. Niente viene proposto finché queste risposte non ci sono.

### Risposte alle due domande della correzione (2026-10-31)

Parole sue: "1: no, 2:si".

- **1, il pettine nel video 89wq5EoXy-0 (0:15-0:20): no.** Nel video i contorni fantasma delle mani non ci sono. Il video è quindi coerente con la regola 1 su entrambe le cose osservate: niente pettine e pagina finale con la fine della musica.
- **2, Amiberry in cycle-exact 1× quando la musica finiva con la ballerina: sì.** Ma con le stesse impostazioni Amiberry il 2026-10-01 mostrava il pettine (R0507). Quindi **Amiberry cycle-exact ha il pettine come il Reference e la fine come la regola 1**: su Amiberry i 3 s di differenza vengono da qualcos'altro, non dai cicli liberi del blitter (la regola 1 il pettine lo toglie).

Lettura della sessione, nessuna decisione:
- Le due osservazioni non stanno insieme sotto una sola regola. Il video (niente pettine) può venire da una macchina vera o da un emulatore non cycle-exact, che R0507 aveva già trovato più veloce. La sua provenienza ora pesa di più.
- Amiberry dice che il ritardo di 3 s si può togliere **senza** togliere il pettine. La causa del ritardo va quindi cercata anche fuori dal blitter. Un candidato da misurare: il caricatore della versione Skid Row (sostituito, dice la pagina finale) e la velocità del floppy (la domanda 3, a Amiberry al 100 % o turbo, è ancora senza risposta).
- Prossimo passo della sessione: misurare sull'host in quali tratti della demo si accumulano i 3 s (caricamenti dal disco o scene disegnate).
- 2026-10-31, domanda 3 (velocità del floppy di Amiberry nel cronometraggio), parole sue: "no era 100%". Amiberry girava quindi con floppy al 100 %, CPU in cycle-exact 1×: la fine anticipata di Amiberry non viene da un floppy turbo.
- 2026-10-31, la misura decisiva di `findings_where_late.md` §3, parole sue: "nel video funny nice code: 00:53; very crazy music 1:23". Intervallo nel video **30 s** (±1,5 s, due letture al secondo); Reference 33,1 s, regola 1 31,0 s. "VERY KRAZY MUSIC" a 83 s contro 85,5 s (Reference) e 82,3 s (regola 1). **Il video recupera il tempo nello stesso tratto in cui lo recupera la regola 1**, come per la pagina finale e per l'assenza del pettine. Lettura della sessione: sono tre osservazioni indipendenti sullo stesso video, tutte con la regola 1. Amiberry cycle-exact (fine come la regola 1, ma con il pettine) è coerente con WinUAE, da cui deriva: WinUAE ha la regola dei cicli liberi (`blitter.cpp:139`, R0507) e perde comunque i passi delle mani per un'altra ragione. Restano contro: il video con ACA500+ letto a occhio in ottobre, e la provenienza del video nuovo (macchina vera o emulatore) non letta. Nessuna fonte primaria: la scelta è sua.
- 2026-10-31/11-01, la provenienza del video 89wq5EoXy-0, testo incollato da lui: la descrizione dice "As Youtube just introduced the new frame rates for playback, i have recaptured this classic Amiga demo in native Pal 50fps" e non nomina la macchina; un commento di uno spettatore (@altlandf, 2014) dice "Stock Amiga running a 68000 processor running at 7.16 mhz with true stereo". Lettura della sessione: **la provenienza resta non letta**. "Recaptured ... in native Pal 50fps" vale sia per una cattura da un A500 sia per un file registrato da WinUAE; il commento parla dell'Amiga in generale, non di come è stato registrato il video. Le schermate di YouTube sono ricompresse e non permettono di distinguere un'uscita analogica da un'uscita di emulatore.
