# R0542 - A-Q1: ratifica dell'ADR-0081 (in parole semplici) - revisione 1

*Nota per la sessione: questa è la pagina del Gate 1 (Sonnet), scritta **prima** del Gate 2 (Opus, revisione cieca). Il Gate 2 può cambiare l'ADR; se lo cambia, questa pagina viene rifatta prima di arrivare a Francesco. Il testo di riferimento è `docs/adr_0081.md`; la specifica per il Gate 3 è `specs/denise_core1_board.md`; le citazioni sono controllate da `docs/sources/verify_quotes_gate1.sh`.*

Hai risposto a Q1-Q6 il 12 ottobre: **Q1 a, Q2 S-1, Q3 a, Q4 iv, Q5 a, Q6 Opus**. L'ADR-0081 le applica come le hai date. Non decide niente di quello che ADR-0079 e ADR-0080 hanno già deciso: dà una casa ratificata a quello che ADR-0080 aveva lasciato a R0542 (le righe che l'immagine stampa, la cella del core 1, le funzioni per il contatore di prestazioni, l'immagine con attese forzate) e **corregge cinque frasi ratificate che, lette contro il codice, non si potevano costruire come erano scritte**.

## Che cosa ho fatto in questo Gate, e cosa ho provato

Ho scritto l'ADR-0081 (16 decisioni, D1-D16), la specifica, e ho costruito **un piccolo prototipo fuori dal progetto** (poi cancellato; i risultati sono in `docs/prototype/`):

1. **La funzione nuova `am_cores_worker_step`** (un solo lavoro di Denise alla volta), con `am_cores_worker_run` come suo ciclo: i test del PC di R0541 passano. Due controlli congelati che guardano la *forma* del vecchio testo si rompono, come previsto, e vanno ritoccati dove stanno: il controllo CS3 e l'ancora del mutante 12. Con quei due ritocchi (fatti solo nella copia di prova) passano, e il mutante 12 viene ancora ucciso.
2. **`am_cores.c` compilato senza LTO** si collega in un'immagine per la scheda con `-mno-outline-atomics`: zero simboli `__aarch64_*`, e la coppia di istruzioni del lucchetto compare **solo** in `am_lock_take` e `am_lock_try` (più la sola `ldaxr` del ciclo di attesa).
3. **La scansione delle regole W9** sull'immagine collegata: nessuna violazione; cinque falsificazioni del listato (un `blr`, un `wfi`, una lettura PMU, una `ldaxr` fuori dal lucchetto, una chiamata fuori elenco) vengono tutte scoperte dalla regola che le nomina.
4. Il generatore di ritardi per l'immagine con attese forzate: **periodo 2^32 - 1**, verificato.

Non ho provato (e lo dico): il contatore di prestazioni del core 1 (nessuno l'ha mai acceso, si saprà alla tua seduta (c)); il programma sul core 1 non è mai stato avviato.

## Le cinque correzioni di frasi ratificate (A-Q1 (i)-(v))

- **(i) ADR-0080 D4.4 / D15.1:** si aggiunge `am_cores_worker_step` (un solo lavoro, restituisce 1 o 0). Serve perché "inquadrare ogni lavoro" non si poteva fare: la funzione di prima eseguiva tutta la coda in una chiamata (fino a 229 lavori, 7 ms).
- **(ii) ADR-0080 D12.1:** il confronto del ciclo di attesa è `b.hi`, non `b.ne`. Con `b.ne` il core 1 girerebbe a vuoto per tutta la durata dei campi "S" (provato sul PC: 43,7-45,5 milioni di chiamate in 200 ms contro zero).
- **(iii) ADR-0080 D15.1:** i programmi di contorno sono tre (neutro, tripwire, attese forzate), non due.
- **(iv) ADR-0080 D15.3:** la riga `[BF]` ha anche una parola di controllo (come `[BH]`: un byte rovinato deve risultare "capture danneggiata", non "pixel diversi"); l'immagine hash non dichiara la finestra di presentazione e usa un "sink" che calcola e non disegna.
- **(v) ADR-0079 D5.5:** le due misure senza strumento (la latenza del core 1 occupato e i cicli di consumo righe del core 0) sono sostituite dalle letture di Q3 (a); R-LPROF-BESIDE si chiude su `T` e sui contatori delle attese.

## Le aggiunte (A-Q1 (vi)-(lxii)), in gruppi

- **Il programma e la compilazione (vi-xv):** il salto a `smp_den_worker` per il solo core 1 sotto l'opzione; il "descrittore" con tre indirizzi riempito dal core 0 un attimo prima di rilasciare i core (così `g_machine` resta `static`); il contatore di risvegli, la vernice della pila del core 1; `am_cores.c` senza LTO; la terza opzione `AMINDS_CORES_FORCE_WAIT` e i nomi nel banner; gli **undici rifiuti** al configure (sette già nominati da ADR-0080 e quattro nuovi); l'elenco delle immagini (C, H, W, K) e i loro nomi; la tabella delle dimensioni; l'elenco dei controlli congelati da ritoccare dove stanno.
- **W9 e PMU (xvi-xviii):** le nove regole come elenco fisso (con la regola nuova "la coppia di istruzioni del lucchetto non sta da nessun'altra parte in tutta l'immagine"); le due funzioni PMU del core 1 (marcate `noinline`, sei eventi: 0x03, 0x15-0x19; prova di funzionamento).
- **Cosa stampa la scheda (xix-xxi):** il blocco ` cores:` nella riga di stato (immagini H, W, K); tre righe `[CK]` dopo ogni riga di stato nella sola immagine K, ognuna con la sua parola di controllo; la forma della riga `FATAL`; il controllore della forma.
- **L'immagine tripwire (xxii-xxxi):** una scelta da guardare con attenzione, **(xxii)**: se il contatore del core 1 non risponde, il Gate 0 aveva scritto che la finestra è invalida; io propongo che **annulli solo le letture del core 1 e non la finestra**, perché altrimenti un contatore che non risponde farebbe tornare il lavoro a te per un motivo che non è un difetto della composizione (l'alternativa più severa è in "Alternatives" n. 7: se la preferisci, basta dirlo). Poi: la cella del core 1 (fuori dalla macchina, un solo scrittore), la tabella S/P (indice, confine, "intervallo" come unità di conteggio: nessun campo viene scartato, e *State of the Art* con i suoi 3.916 campi "misti" si conta com'è), il drenaggio P→S addebitato a P, le letture, il controllo "niente WFE sul core 0" con mutante, le letture di Q3 (a), la lettura del caso peggiore e la regola di Delta.
- **L'immagine con attese forzate (xxxii):** ritardo `lfsr % 4.697` tick (media 43,5 µs) prima di ogni chiamata a `am_cores_worker_step`.
- **`[BF]` e `board_compare.sh` (xxxiii-xxxvi):** quali righe `[BF]` si confrontano (quelle che precedono l'ultima `[BH]` valida), i casi "danneggiata" (mai "diversa"), la prova con un colore sbagliato di proposito, il test in comune con l'esportatore.
- **Le dichiarazioni prima di qualunque cattura (xxxvii-xxxix):** minimo **80** intervalli per classe per finestra; tolleranza **1e-3**; i bin degli istogrammi; il limite dei tentativi di lettura; cosa è un "reperto" e non un "stop"; la fine della seduta (b) a **3.100 righe `[BH]`** e non oltre 205 s; gli script di verdetto con secondo lettore e mutanti; il programma vero in assembly provato anche sul PC (solo su macchine aarch64).
- **Il piano (xl-xlii):** ramo `r0542-gate3` spinto; Gate 3 in due parti; **niente si unisce prima che la seduta (b) risulti uguale**; se non è uguale il divieto "hash + sottosistema" torna; **l'accensione di default non la fa mai la sessione**; il codice dell'immagine K si può unire dopo (c) sia che il tripwire passi sia che si fermi; le righe nuove del registro (R-CORES-INSTR, R-PMU-CORE1, R-BF-WINDOW, R-CORES-NOLTO, R-CORES-DESC, R-HOST-ASM) e quelle chiuse (R-CLASS-TABLE, R-MIXED-FIELD); la tabella con 24 righe di "Amends / Annotates".
- **Le voci piccole (xliii-lxii):** i nomi dei file e dei simboli; il percorso di errore dell'immagine hash; i valori del gancio del tempo limite; "niente `am_machine_shutdown` dopo l'avvio"; `ee` e il contatore di risvegli come conferma di `b.hi`; l'immagine C costruita e scansionata ma non provata; la parola di controllo (FNV-1a come `[BH]`); la regola dei test che non toccano i controllori vecchi; ecc.

## Che cosa NON cambia

Le regole di passaggio delle sedute (b) e (c) sono **quelle che hai ratificato** (D14 di ADR-0080, riportate parola per parola); il freno del tripwire e **R-Q3-RETURN** sono intatti; il significato di "se la barra non è raggiunta il lavoro torna a te" è invariato; né il Manifesto né la Roadmap né `reference/` sono toccati.

## Cosa serve da te

**Una sola risposta, quando il Gate 2 avrà finito:** *"R0542: A-Q1 sì a tutti i gruppi."* (o con i gruppi o le voci che vuoi togliere). Le sedute (b) e (c) sono tue e la sessione si ferma a ciascuna.
