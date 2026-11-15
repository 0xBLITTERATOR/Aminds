# R0559 - Domande per Francesco (Gate 0)

**Gate 2 PASS (terzo tentativo), in attesa della tua ratifica e delle tue risposte; 2026-11-16. Nessuna decisione presa.** Le risposte suggerite sono mie; le decisioni sono tue. Il testo tecnico è in `docs/research/r0559_lazy_audio/gate0_findings.md` e nella bozza di emendamento `adr_0041_a1_draft.md` (ADR-0041 Amendment A1).

**In una frase.** Il conto alla rovescia del periodo dei quattro canali audio viene valutato solo quando qualcuno lo guarda (un arco, uno slot DMA, una scrittura, l'hash di riga) e non a ogni colour clock; il risultato visibile resta identico bit per bit. Sul PC il core 0 scende dell'**8,8 % su Spooky Town** (8,3 % nella foresta, 6,4 % nei crediti), del 9,1 % su Capricorn One, del 6,4 % su State of the Art, e di niente su Workbench (non suona); immagini, suono, hash di riga e traccia del bus identici bit per bit su tutti e quattro i titoli. **Sulla board è una stima, non una misura:** circa 6,5-12,5 mila cicli a riga su Spooky (**6,5 mila non è un minimo garantito**: gli effetti di layout, 6,9 % per un solo flag secondo R0460, superano il deficit del 3,8 %, e la build della board usa `-flto`) contro un deficit di 3,6 mila (t = 40, 3,8 %) e circa 1 mila nei crediti. Non copre il picco di t = 120.

**Una cosa onesta prima delle domande: il margine per "audio prima" si è ridotto.** Quando hai risposto *"R0558: Q1 b, Q2 audio"* il confronto era audio -11,2 % contro CIA -8,4 % sul core 0 (host, R0558). Per la forma che andrebbe in produzione l'audio fa **-8,8 %** su Spooky Town (host, questa `main`); il CIA non era stato rimisurato su questa `main`. Ho rimisurato il CIA di R0545 su questa `main` (host, albero a perdere): **CIA -7,7 %, audio -8,8 %** (foresta: audio -8,3 % contro CIA -5,4 %; **crediti: audio -6,4 % contro CIA -8,2 %**, cioè nei crediti, una delle due zone sopra B sulla board, il CIA è davanti). Il margine è passato da 2,8 punti a 1,1, **ma 1,1 punti è dentro la dispersione dello strumento**: quelle cifre sono una corsa ciascuna contro basi che differiscono dell'1,0 % in totale e del 2,3 % nella foresta. Lo strumento migliore è l'A/B intercalato (cinque ripetizioni, Spooky Town, intera corsa seriale; un altro lavoro, il test delle invarianti, ha condiviso l'host per una parte della corsa): **audio -5,3 %** (da -3,8 a -6,8), **CIA -4,2 %** (da -1,8 a -6,0); la differenza di 1,1 punti è minore dell'intervallo di ciascuno, e in una ripetizione su cinque il CIA è davanti; nell'A/B precedente il CIA era davanti anche su State of the Art (-4,9 % contro -3,9 %) e su Workbench (-9,3 % contro -1,1 %). Audio prima resta difendibile (è la scelta che hai fatto, ha l'invariante più semplice da provare), ma il numero che l'ha motivata è cambiato; se vuoi invertire l'ordine, dimmelo ora.

**Una correzione alla prima bozza.** La prima bozza diceva che due mutanti (M3 e M9) erano "equivalenti in effetto, nessun test li vede". Gate 2 (revisione cieca, Opus) ha trovato che M3 **non** lo è: una scrittura del Copper a DMACON sull'ultimo colour clock di un passo che chiude la riga arriva all'hash di riga prima di qualunque tick audio, e l'hash differisce. Ritirata. Ora il test differenziale osserva dopo ogni scrittura e dopo ogni reset, e M3 è scoperto (anche il controllo strutturale lo vede dalla forma). Solo M9 resta equivalente.

## Q1 - Il test differenziale contro il Reference è obbligatorio?

**Di cosa si tratta.** Hai già reso obbligatori l'Oracolo a epsilon = 0 sui titoli, l'hash della macchina intera a ogni riga e la traccia del bus. Per l'audio R0545 ha scritto che questo è *necessario ma non sufficiente*. Propongo in più un **test differenziale**: programmi casuali di scritture ai registri audio e a DMACON/ADKCON/INTREQ, eseguiti sulla macchina nuova e sul Reference, confrontati colour clock per colour clock **e subito dopo ogni scrittura**, con 15 mutanti (difetti inseriti apposta). In prova su Gate 0: il test differenziale scopre 13 dei 15 mutanti; **4 (M3, M4, M10, M13) non li vede nessun titolo nei 1.200 campi provati, nemmeno con l'hash di riga**; M8 lo vede solo l'hash di riga; solo M9 è equivalente in effetto. Su 80 milioni di colour clock il prototipo è uguale al Reference e le tre invarianti del progetto reggono, controllate come enunciate (la prima include il reset) e con un'osservazione dopo ogni reset.

- **a)** Sì, obbligatorio per chiudere Gate 4. Costa qualche minuto di calcolo, nessuna seduta tua.
- **b)** No, bastano i tre confronti sui titoli. **Costo:** il controllo strutturale (per forma) vede M3, M4 e M13, cioè l'ordine dei pagamenti, ma **tra i mutanti provati solo M10 poggia sul solo test** (i difetti dell'aritmetica dell'orizzonte M2 e M11 li vedono tutti i titoli), **e così ogni difetto dell'orizzonte in un caso che i titoli non guidano** (contatore 0, periodo 1, attach, AUDxDAT in modo diretto); e la prova *comportamentale* dell'ordine delle scritture resterebbe a un controllo di nomi.

**Consiglio: a).** Motivo: sono i difetti che i titoli non guidano, e il Reference è già nel repository.

## Q2 - La seduta sulla board

**Di cosa si tratta.** Per la tua regola *"quando sul PC le immagini sono identiche saltiamo il test sulla board"* (poi *"a"*), le righe dei tre titoli di accettazione non servono: il cambiamento è esatto e mi aspetto immagini e suono identici sul PC. Resta *Spooky Town* sull'immagine F distribuita, letta con la regola L (`lead_min_us >= -5000` in ogni finestra da 5 s, `ratio=100`, `throttled=0`, e il tuo orecchio). Una seconda immagine (S1, quella di R0558) misura direttamente il lavoro del core 0 per riga, che è il numero che la stima deve raggiungere (100.088 cicli a t = 40, soglia 96.450).

- **a)** Due avvii: F (il verdetto, regola L) e S1 (quanto è sceso il core 0, in cicli).
- **b)** Un solo avvio: F. Se la regola L passa non serve altro; se non passa, la misura in cicli viene prima di R0560.
- **c)** Nessuna seduta: tutto sul PC, la board la guardi quando vuoi.

**Domanda collegata (indipendente dalle opzioni sopra): una riga di Oracolo sulla board?**

La tua regola, parola per parola: *"quando sul PC le immagini sono identiche saltiamo il test sulla board"*, poi *"a"*: immagini e suono, non i kernel. Su quella base R0558 ha saltato *Capricorn One* con un kernel cambiato. Per la tua regola, quindi, nessuna riga di Oracolo sulla board girerebbe: le immagini sul PC sono identiche.

L'unica ragione specifica di R0559, e non la ripeto con altre: **è il primo meccanismo "differito" nei motori che girano a ogni colour clock del processo bus**, e la struttura della chipset cresce, il che sposta le dimensioni fissate in codice che esiste solo sulla board (`src/hal/rpi4/main.c`, `mmu.h`). Se vuoi, una riga: H *Spooky Town* o H *Capricorn One*, circa 4 minuti, niente da guardare.
- **sì)** una riga di Oracolo H sulla board, in aggiunta.
- **no)** nessuna: vale la tua regola.

**Nessun consiglio sulla riga di Oracolo.** La ragione è vera ma debole: le dimensioni sbagliate fermano la compilazione (non sono un errore silenzioso) e la regola che hai dato vale per ogni cambiamento esatto. **La tua regola resta in piedi, a meno che tu scelga diversamente.** **Consiglio sulle opzioni a/b/c: a).** Motivo: la stima sulla board (findings sezione 8) ha un intervallo largo e nessun limite inferiore difendibile; con F da sola, se la regola L non passa, non so se mancano 1 % o 8 %; S1 lo dice in un avvio, ed è l'istrumento che hai già ratificato.

## Q3 - Se dopo R0559 la regola L non passa ancora

**Di cosa si tratta.** Hai scelto *audio prima, CIA dopo* (R-BUS-LAZY). Il CIA pigro è un'altra release, con un suo emendamento ad ADR-0022 e un suo Gate 2 su Opus. Sul PC l'audio da solo toglie meno dell'audio e del CIA insieme (cifre di R0558 sulla `main` di allora: -11,2 % l'audio, -19,3 % tutti e due; su questa `main` l'audio da solo è -8,8 % e le cifre combinate non sono state rimisurate), e a t = 120 c'è un picco isolato di circa +13 % sulla singola riga (S1 di R0558: `tmax` 109.363 contro B = 96.450, +13,4 %) che nessuno dei due risolve.

- **a)** Se la seduta mostra ancora finestre fuori regola, apro **R0560 (CIA pigro)** senza chiederti di nuovo, e ti porto il risultato alla chiusura.
- **b)** Ti porto i numeri della seduta e decidi tu cosa viene dopo (CIA, governatore, altro).
- **c)** Includo il CIA pigro in R0559 (una release, due emendamenti).

**Consiglio: b).** Motivo: dopo la seduta so quanto manca davvero, e i candidati non sono solo il CIA (il picco di t = 120, la finestra dei crediti); e una release per emendamento tiene il Gate 2 leggibile.

---

## Le sue risposte (2026-11-16), parola per parola

*"R0559 A1: ratifico; ordine audio; Q1 a; Q2 a; Oracolo no; Q3 b"*

- **ADR-0041 Amendment A1: RATIFIED** ("R0559 A1: ratifico").
- **Ordine:** audio prima, CIA dopo, confermato dopo il confronto rimisurato ("ordine audio").
- **Q1 a:** il test differenziale contro il Reference è obbligatorio per chiudere Gate 4.
- **Q2 a:** seduta di due avvii: F *Spooky Town* (regola L) e S1 *Spooky Town* (core 0 in cicli).
- **Oracolo no:** nessuna riga di Oracolo sulla board; vale la sua regola ("quando sul PC le immagini sono identiche saltiamo il test sulla board", poi "a").
- **Q3 b:** se la regola L non passa, gli porto i numeri e decide lui.
