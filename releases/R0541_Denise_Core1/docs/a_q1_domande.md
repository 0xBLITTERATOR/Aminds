# R0541 - A-Q1 e A-Q2: ratifica dell'ADR-0080 (in parole semplici) - revisione 2

*Nota per la sessione: questa pagina si mostra a Francesco solo dopo che il Gate 2 è passato (revisione cieca su Opus; il tentativo 1 è finito FAIL, il tentativo 2 è il prossimo). Il testo di riferimento è `docs/adr_0080.md` (revisione 2); la specifica è `specs/denise_core1_host.md`.*

Hai risposto a Q1-Q6 l'11 ottobre: **S1**, **O1**, **Q3 a**, **Q4 a**, **Q5 sì**, **Q6 Opus**. L'ADR-0080 le applica così come le hai date. Le due domande sono qui sotto, **A-Q2 prima** perché cambia una cosa che avevi già risposto.

## Che cosa è successo al Gate 2 (tentativo 1, Opus)

Ha trovato **un difetto che bloccava** (B1) e otto condizioni. Il difetto: nel passo che attraversa la fine di un campo, l'attesa di O1 aspettava solo il record di fine campo; ma lo strumento che produce i file dell'Oracolo mette nel campo tutte le righe consegnate fino alla fine del passo. Così il risultato dipendeva da quanto era veloce il core 1. L'ha dimostrato con una prova vera. Ho corretto tutto nella revisione 2: ho rifatto la prova (ora è identica alla schedula seriale), ho dato ai test sul PC un modo proprio per i tempi limite, ho aggiunto due svuotamenti che mancavano, ho scritto come far girare la suite intera con l'opzione accesa, e ho preparato la ricetta per il passo da 1.155 righe (misurato: 1.170).

**Il freno di ADR-0079 (R-Q3-RETURN, la domanda sulla coda):** il punto (7), i tempi limite, il Gate 2 lo aveva trovato non soddisfatto per il PC. Ora ha una regola propria e lo considero **soddisfatto per il PC**; per la scheda resta una sola conferma da fare in R0542 (il caso peggiore letto sul tripwire). Il Gate 2 tentativo 2 lo riverifica: solo se lo trovasse ancora non soddisfatto la domanda sulla coda tornerebbe a te.

---

## A-Q2 - Confermi O1 con il bersaglio dell'attesa corretto? *(è una conferma, con un consiglio)*

**Cosa avevi risposto.** Q2 O1: una volta per campo il core 0 aspetta che Denise abbia rifatto la riga del record di fine campo, poi consegna le righe come fa la schedula seriale.

**Cosa cambia, e perché.** L'esportatore non chiude il campo nel momento in cui finisce: lo chiude *dopo il passo*, e conta in quel campo tutte le righe consegnate fino alla fine del passo, anche quelle chiuse dopo il cambio di campo nello stesso passo. Se il core 0 aspetta solo il record di fine campo, quante di quelle righe sono arrivate dipende dal core 1: due esecuzioni darebbero risultati diversi, e diversi dal Riferimento. Nella prova sintetica le due righe di campo venivano 624 e 312 invece di 789 e 147; in *State of the Art* sono 3.916 righe di campo su 12.800 di questo tipo. **Correzione:** l'attesa (sempre una sola, a fine passo, solo nel passo che attraversa un campo) aspetta **tutti i record chiusi in quel passo**, non solo quello di fine campo. Provato: 789 e 147, identico alla schedula seriale (anche nel caso del campo fermo).

**Cosa non cambia.** O1 resta O1 (segno nel record, copiato da Denise nella riga, una sola attesa, consegna nello stesso passo). **Il costo è lo stesso**: una attesa per passo che attraversa un campo; in *Capricorn One*, il titolo del tripwire, è identica; il margine di ADR-0079 regge. Nessun consumatore cambia. Niente torna al Gate 0.

**Opzioni.** **(a)** confermare O1 col bersaglio corretto. **(b)** tornare a Q2 e scegliere O2 (le righe restano in ritardo e ogni consumatore le ordina da sé): cambia lo strumento dell'Oracolo e la presentazione della scheda; non consigliata.

**Risposta suggerita:** *"A-Q2: (a)."*

---

## A-Q1 - Ratifichi D1-D15 e le 40 aggiunte?

Le prime 29 le conosci già (revisione 1; cambiano solo le righe segnate con *). Le altre 11 sono nuove: sono **decisioni della revisione 2** che né il Gate 0 né le tue risposte contenevano. Sono elencate una per una in fondo all'ADR.

**Le 29 della revisione 1 (in breve):**
- **Meccanismo e layout (i-x):** cella P con il solo `pub`; pool da 256 e anello da 512 incorporati (`am_machine_t` cresce di circa 3,6 MB con l'opzione accesa); allineamento a 128 byte; il flag `den_cores`; `am_cores.c`; il limite dell'anello dimostrato; il flag di overflow letto a fine passo; il segno di fine campo nel record e **preso dalla riga su tutte le schedule**; * l'attesa di fine campo (la (x) è sostituita dalla (xxx)).
- **Opzioni e build (xi-xv):** `AM_CORES_SWITCH` separato; la libreria host e l'opzione per la suite intera; le opzioni della scheda (di R0542); il flag image-wide `-mno-outline-atomics`; R0541 si può unire a `main` al freeze.
- **Attese, svuotamenti, tempi (xvi-xx):** `AM_ERROR_WORKER_STALLED` e la riga `FATAL`; * la tabella dei punti (ora sette); * gli svuotamenti (ora nove); i predicati P1-P3; Δ = 100 ms e Δ_lock = 1 ms per la scheda.
- **Prove e test (xxi-xxv):** * 25 mutanti (erano 22); il progetto della prova con thread veri; * l'ipotesi A-T (corretta); il protocollo di sveglia nel test; `check_cores_structure.sh` e l'ordine dei commit.
- **Registro (xxvi-xxix):** le righe passate a R0542; le righe Amends 1-16 (la prima emenda *due* frasi dell'ADR-0066 D3); * la regola di `[BF]`; le regole delle sedute ripetute alla lettera.

**Le 11 nuove (xxx-xl):**
- **(xxx)** L'attesa di fine campo aspetta tutti i record chiusi nel passo (è l'A-Q2). L'ADR-0066 D3 ha un'altra frase (`0066:115`) che viene superata.
- **(xxxi)** **Tempi limite sul PC**: Δ e Δ_lock della scheda non vanno bene su un thread Linux, che può essere sospeso. Sul PC il tempo si misura sul **tempo di CPU del lavoratore** (1 s e 100 ms): un lavoratore sospeso non lo fa avanzare, quindi un `FATAL` sul PC è sempre un difetto vero, mai un ritardo del sistema; e un controllo a parte (60 s senza progressi) distingue "il lavoratore ha bruciato CPU senza progredire" (errore) da "il sistema non l'ha mai eseguito" (prova INVALIDA, da ripetere).
- **(xxxii)** Due attese in più: **svuotamento prima di cambiare la finestra di copia** (`am_bus_present_window`) e **fermata ordinata** (`am_machine_cores_stop`); `am_machine_shutdown` rifiuta se i core sono attivi. Le attese sono ora nove.
- **(xxxiii)** Una frase che mancava: la riga prestata ai sink non passa mai da un core all'altro.
- **(xxxiv)** La suite intera con l'opzione accesa gira con **`ulimit -s 65536`** (64 MiB) perché la macchina è ~5,06 MB e alcuni test ne mettono tre sullo stack. Nessun test viene modificato o saltato; prima si verifica che con 8 MiB i due test crashino (controllo negativo).
- **(xxxv)** "Un replay peggiore di Δ/100 (1 ms) è un difetto", letto da R0542 sulla scheda (c'era già, ma non nell'elenco).
- **(xxxvi)** Una settima regola per W9 (le istruzioni esclusive solo nelle funzioni del blocco).
- **(xxxvii)** Il contatore `mw` (attese di merge), e `rcm` solo sul PC.
- **(xxxviii)** **Due librerie sul PC**: la prova ε = 0 e quelle di vivacità girano su quella **senza** `AM_CORES_SWITCH`, cioè con lo stesso codice delle immagini consegnate; la sola prova dello switch usa l'altra. Così la prova sulle immagini consegnate non poggia più su codice che quelle non hanno.
- **(xxxix)** **`[BF]` segue le righe F dell'esportatore** (una per ogni passo in cui `on_frame` scatta, numerata in ordine), non "una per campo": il tuo Q3 (a) cambia di grana, non di scopo.
- **(xl)** L'ipotesi A-T corretta (il passo in cui arriva una riga è invisibile solo se non scatta `on_frame`); l'ordine esatto delle chiamate si confronta fino a 511 righe (prima 400, senza spiegazione); la ricetta del passo da 1.155 righe (quattro canali: misurato 1.170).

**Opzioni di risposta:** *sì a tutti i gruppi*; oppure indica i numeri da togliere. Se togli (ii) l'ADR torna a me per il pool in memoria del chiamante; se togli (xiv) va riscritto il blocco (resta Peterson, nelle Alternative); (xxxi) e (xxxviii) non si possono togliere senza riaprire la prova di vivacità sul PC; le altre si possono togliere senza riscrivere altro.

**Risposta suggerita:** *"A-Q1: sì a tutte le aggiunte, (i)-(xl)."*

**Il Gate 2 può far cambiare questa pagina**: se trova aggiunte che mancano, le aggiungo all'elenco prima di mostrartela.
