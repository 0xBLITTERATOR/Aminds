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


DETTO PRIMA DELL'AVVIO: che cosa conferma la correzione, e che cosa succede se t = 10 cade di nuovo
- CONFERMA: la regola L tiene in tutte le finestre (lead_min_us >= -5.000 us), t = 10 compreso, con throttled 0. Per confronto: l'avvio 1
  dava -9.905 us a t = 10; l'immagine x1 di R0563, che ha la stessa disposizione del blocco audio, dava -2.545 us. Allora l'aggiunta D-A3.1
  vale su questa lettura, e al congelamento la base del controllo strutturale puo' spostarsi (D-A3.8 voce 4 (g) (ii)).
- NON CONFERMA: t = 10 (o un'altra finestra) sotto -5.000 us. Allora la causa dedotta e' smentita per questo testo, R0565 non si congela
  su questa lettura, e i prossimi sospettati sono le modifiche al percorso della CPU (le funzioni del bus di G, gli accessi di C, il ciclo
  dei passi di E ed F) oppure un blocco isolato; per distinguere un caso isolato da un costo sistematico serve ripetere c1 o c3. Se
  tenere comunque il testo nuovo (su PC non costa nulla e non cambia il comportamento) e' una domanda separata, tua.
- Perche' questa riga e' obbligatoria: check_cck_structure.sh legge ancora DIFFERS sull'immagine F (restano le modifiche di B al tick, e
  C e G cambiano am_memory_read16/write16 e le funzioni del bus), quindi per D-A3.8 voce 4 (f) la seduta porta la riga di Spooky Town.

Nessuna Validazione Bare-Metal e' stata fatta da me: l'avvio e' solo tuo.
