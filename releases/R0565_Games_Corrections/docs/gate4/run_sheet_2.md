R0565 - SECONDA SEDUTA: UN AVVIO (Spooky Town, regola L), PIU' UNA RIGA DI RISERVA
================================================================================

Perche': all'avvio 1 (kernel8-r0565-c1-f-spooky.img) la regola L e' caduta su Spooky Town a t = 10 (lead_min_us -9.905 us, 29 campi in
ritardo); tutte le altre finestre tenevano. L'indagine (docs/gate4/t10_investigation.md) ha trovato che il testo della condizione D fa
disporre al compilatore in modo diverso la funzione per colour clock: il blocco dell'audio finisce dietro cop_tick e spr_tick. Tu hai
ratificato l'aggiunta in stile D-A3.8 ("a: ratifico (Recommended)"): la condizione D e' scritta in un modo equivalente, solo nella
macchina (identica su tutti i 2.097.152 casi). E' l'aggiunta D-A3.1 (A3.2) all'ADR-0026 A3.
Che sia proprio la disposizione del codice a costare i 7,4 ms e' DEDOTTO, non dimostrato: solo la scheda puo' dirlo, ed e' lo scopo di
questo avvio.

L'avvio 2 della prima seduta (kernel8-r0565-c2-h-wb13.img, Workbench 1.3) l'hai gia' fatto, e il suo Oracolo sulla scheda e' PASSATO:
"PASS over 10720 fields" (board_compare sulla tua copia del Wb13_1.adf della scheda, "ok copiato"). Per questo la seduta e' di UN solo
avvio, non di due come diceva la domanda che hai ratificato. La proposta e' che quel PASS valga anche per la macchina nuova: su PC la sua
uscita e' identica a quella della Gate 3 (stesso flusso delle barriere su cinque titoli, Oracolo a epsilon = 0), e la modifica cambia solo
come il compilatore dispone il codice. E' un ARGOMENTO, come la voce 9 di D-A3.8, non una misura sulla scheda del codice nuovo: sta a te
confermarlo. L'immagine H nuova (c4) e' pronta ma si usa SOLO se non accetti l'argomento e vuoi l'Oracolo letto sul codice nuovo.

Due differenze da D-A3.8 voce 9 (dove avevi risposto "a: valgono"), da pesare prima di decidere:
  (1) in D-A3.8 il testo rimesso era quello di main, che aveva gia' passato l'Oracolo sulla scheda in ogni release fino a R0564; il
      codice di t7c invece NON e' mai passato sotto un Oracolo sulla scheda;
  (2) il Manifesto, sezione 17.8, dice "Correctness under v2.x is measured, not argued", e sulla scheda il confronto e' con l'esecuzione
      su PC "the same build, the same published state": c2 e' la build della Gate 3, non quella di c3.
Il costo per misurare invece di argomentare: UN avvio di c4 (Workbench 1.3 fino ad almeno t = 200, menu chiuso, poi board_compare).
La tua risposta viene registrata prima del congelamento.

Le immagini (costruite, non consegnate; nulla e' stato messo in /home/francesco/aminds-target-images/):
  /home/francesco/aminds-build/r0565-images-t7c/
    kernel8-r0565-c3-f-spooky/   kernel8-r0565-c3-f-spooky.img  8d83b2106298d5de9b0303cd377ee6da5415b5709d450de62fef33c20e38314a
                                 (identica byte per byte all'immagine di ricerca dell'indagine)
    kernel8-r0565-c4-h-wb13/     kernel8-r0565-c4-h-wb13.img    499216d0f94608e0e137588741e9c95a27415e232dd653568e0f3471d96d0184  (riserva)
  Ogni cartella ha il suo config.txt (quello del repository, cambiato solo kernel=, con una prima riga di commento) e il suo SHA256SUMS.


  kernel                              | nome log               | esito da verificare
  ------------------------------------+------------------------+----------------------------------------------------------------------
  kernel8-r0565-c3-f-spooky.img       | r0565_c3_f_spooky.log  | AVVIO UNICO. Spooky Town in DF0. Lascia andare la demo fino alla fine
  (immagine F, la configurazione      |                        | SENZA aprire il menu F12.
  consegnata, condizione D riscritta) |                        | - regola L in OGNI finestra: lead_min_us >= -5.000 us (letta da me con
                                      |                        |   rule_l_reader.py sul log), t = 10 e t = 120 compresi;
                                      |                        | - throttled 0 in ogni riga di stato;
                                      |                        | - "aw: fields=" 249 o 250 dopo t = 5 (i campi da 313 righe);
                                      |                        | - da te: rallentamenti o crepitii, e a che t.
  ------------------------------------+------------------------+----------------------------------------------------------------------
  kernel8-r0565-c4-h-wb13.img         | r0565_c4_h_wb13.log    | RISERVA, SOLO se non accetti che il PASS di c2 valga anche per il
  (immagine H, hash della scheda,     |                        | codice nuovo. Workbench 1.3 in DF0, fino ad almeno t = 200, menu
  Oracolo)                            |                        | chiuso. (La riga di commento del suo config.txt, scritta prima del
                                      |                        | PASS di c2, dice "solo se l'Oracolo di c2 fallisce".)
                                      |                        | board_compare contro l'esecuzione su PC dello stesso id (db70243a):
                                      |                        | PASS su ogni campo; immagine stabile, suono continuo.


DETTO PRIMA DELL'AVVIO: gli esiti possibili, e che cosa ne segue
- AVVIO NON VALIDO, NON E' UN VERDETTO, si ripete l'avvio: il banner non e' r0565-f, oppure il kernel sulla scheda non e' 8d83b210...
  (lo SHA256SUMS della sua cartella); una riga FATAL; il menu F12 aperto; il log troncato prima della fine di Spooky Town; oppure
  "aw: fields=" diverso da 249 o 250 dopo t = 5.
- CONFERMA: la regola L tiene in TUTTE le finestre (lead_min_us >= -5.000 us), t = 10 e t = 120 compresi, throttled 0 in ogni riga di
  stato, E la tua parola: nessun rallentamento e nessun crepitio. Per confronto: l'avvio 1 dava -9.905 us a t = 10; l'immagine x1 di
  R0563, che ha lo stesso ordine dei blocchi audio, Copper e sprite, dava -2.545 us. Allora l'aggiunta D-A3.1 vale su questa lettura, e
  al congelamento la base del controllo strutturale puo' spostarsi (D-A3.8 voce 4 (g) (ii)).
- LA REGOLA L TIENE, MA throttled non e' 0 da qualche parte, oppure tu senti un rallentamento o un crepitio: NON e' una conferma. Ti
  riporto quello che si legge (le finestre, le righe throttled, le tue parole) e la correzione non si adotta su questa lettura finche'
  non decidi tu.
- t = 10 TIENE MA UN'ALTRA FINESTRA CADE: e' a favore della causa dedotta a t = 10, non la smentisce, ma segnala un guasto nuovo. La
  regola L non tiene su questa immagine, R0565 non si congela su questa lettura, e quella finestra si indaga a parte.
- t = 10 CADE DI NUOVO (sotto -5.000 us): la causa dedotta e' smentita per questo testo, e R0565 non si congela su questa lettura. I
  prossimi sospettati: la forma che t7c stesso da' al tick (553 istruzioni di differenza da x1, quasi tutte sue); le modifiche al
  percorso della CPU (le funzioni del bus di G, gli accessi di C, il ciclo dei passi di E ed F); oppure un blocco isolato. I controlli che
  li separano: ripetere c1 o c3 (caso isolato o costo sistematico), e un avvio di ricerca di R0565 senza D (imgg-nod, il tick piu' vicino a
  x1: 24 istruzioni; solo ricerca, mai un'immagine da consegnare, perche' manca la regola D). Se tenere comunque il testo nuovo (su PC
  non costa nulla e non cambia il comportamento) e' una domanda separata, tua.
- Perche' questa riga e' obbligatoria: check_cck_structure.sh legge ancora DIFFERS sull'immagine F (SC1: 553 istruzioni diverse nel
  tick, quasi tutte la forma che gli da' t7c stesso, solo 24 di B; SC2: C e G cambiano am_memory_read16/write16 e le funzioni del bus),
  quindi per D-A3.8 voce 4 (f) la seduta porta la riga di Spooky Town.

[2026-11-22, dopo il Gate 2 cieco di D-A3.1, tentativo 1: questa sezione aveva due soli esiti (C-2) e attribuiva a B le differenze del
 tick rimaste (B-1 (b)); la differenza da D-A3.8 sull'Oracolo non era detta (C-3). Corretto, non aggirato. La riga di commento del
 config.txt di c4 e' dichiarata sopra e nel verbale (N-4).]

Nessuna Validazione Bare-Metal e' stata fatta da me: l'avvio e' solo tuo.
