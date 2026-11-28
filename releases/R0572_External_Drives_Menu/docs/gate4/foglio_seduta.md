# R0572: il foglio della seduta (corretto dal controllo, question_check_run_sheet.txt, sezione C)

```
==============================================================================================================================================================
R0572 - FOGLIO DI ESECUZIONE DELLA SEDUTA (Gate 4, quattro avvii) - controllato dal controllore delle domande
==============================================================================================================================================================
Io non collego, non carico e non avvio niente: tutti i passi sulla scheda e sul Pi sono tuoi. Le immagini sono costruite dal commit 4aae81fe3976 (ogni immagine due volte, identiche byte per byte)
e sono GIA' consegnate in /home/francesco/aminds-target-images/ (kernel8-r0572-f/ e kernel8-r0572-h/).

TABELLA (ordine degli avvii: 1, 2, 4, 3)

  avvio | kernel (cartella)   | nome log (in logs/)       | esito da verificare
  ------+---------------------+---------------------------+---------------------------------------------------------------------------------------------
   1    | kernel8-r0572-f/    | r0572_c1_f_spooky.log     | Tu: "demo come sempre, senza rallentamenti ne' crepitii si/no" e "il menu si e' aperto e chiuso si/no". Lettore: regola L, menu, scheda.
   2    | kernel8-r0572-h/    | r0572_c2_h_wb13.log       | Niente da guardare. Lettore: board_compare (Workbench, DF0): BOOT 2 PASS o FAIL.
   4    | kernel8-r0572-h/    | r0572_c4_h_wb13_df1.log   | Niente da guardare. Lettore: board_compare con NAME (DF1): BOOT 4 PASS o FAIL.
   3    | kernel8-r0572-f/    | r0572_c3_f_wb13_df1.log   | Tu: sei righe si/no (sotto) piu' "nessun rallentamento e nessun crepitio si/no". Lettore: BOOT 3 PASS o FAIL.

PERCHE' QUESTO ORDINE: gli avvii 1 e 2 vogliono la scheda SENZA drives.txt, il 4 e il 3 CON; l'avvio 3 SCRIVE un dischetto (D), quindi e' l'ultimo: NAME, che il 4 confronta, non e' ancora stato toccato.

PRIMA DI TUTTO (sul PC)
  - Per ogni cartella: `cd <cartella>; sha256sum -c SHA256SUMS` deve dire OK due volte (img e config.txt). Impronte:
      F  kernel8-r0572-f.img  6366562ab379e8d233d4ca8259139b478c8351963e902bde1976bb0bf70e8edd  (991.356 byte)    config.txt 2087f0acb9ffe8d8f57cc25bad473f1f97a243f92a02152663a87d8a321ecf7e
      H  kernel8-r0572-h.img  868f052fdf52314e94603873693b16e56827470d88df8c2696c2b35eb5f80b8a  (995.936 byte)    config.txt d6b8f04bffcc1c900ea57128513463b995769f156ee01a55e45f8889a7308110
    (config.txt ha dentro kernel=kernel8-r0572-f.img, oppure -h.img.) Se non e' OK, non usare la cartella.
  - Sulla scheda si copiano dalla cartella il .img e il config.txt (il config.txt sostituisce quello della partizione di boot). Banner atteso nel log: F "r0572-f [... disk-menu=on ext-drives=on disk=Wb13_1.adf]";
    H "r0572-h [... ext-drives=on disk=Wb13_1.adf board-hash=on id=4aae81fe3976...]". Un banner diverso = avvio INVALIDO.
  - In /aminds/disks: il dischetto di DF0 si chiama SEMPRE Wb13_1.adf (le due immagini lo cercano con quel nome): per l'avvio 1 e' la COPIA di Spooky Town; per gli avvii 2, 4 e 3 e' la COPIA del Workbench 1.3.
    Un dischetto dati NAME (ADF gia' presente in /aminds/disks, nome ESATTO, diverso da Wb13_1.adf) e un dischetto D USA E GETTA: una copia di un altro ADF rinominata (per esempio prova_r0572.adf), con almeno 100 KB liberi,
    formato AmigaDOS. D e' l'unico che si scrive.
  - Annota gli sha256:  Spooky ______  Workbench ______  NAME ______  D ______ ; e `$HOST/oracle fnv NAME.adf` = ______ (serve al lettore per l'avvio 4).

AVVIO 1 (immagine F; scheda SENZA drives.txt; Wb13_1.adf = Spooky Town): accendi; verso il trentesimo secondo premi F12; con il menu aperto premi F2, F3, F4, F1, un tasto al secondo circa; poi F12 per chiudere.
  Lascia andare la demo fino in fondo e spegni. Rispondi: "demo come sempre senza rallentamenti ne' crepitii si/no", "il menu si e' aperto e chiuso si/no".
  Questo avvio e' la riga Spooky Town richiesta da ADR-0023 D-A3.8 punto 4: il controllo di struttura (check_cck_structure.sh --verify) legge DIFFERS (SC1 enter_one_cck.part.0: 2800 -> 3128 istruzioni;
  SC2 due funzioni cambiate; docs/gate3/cck_structure_verify.txt) e la regola L decide. Se la regola L non regge, la release torna al Gate 1.
AVVIO 2 (immagine H; stessa scheda, MA Wb13_1.adf = COPIA del Workbench 1.3, sostituisci il file): accendi, lascia girare circa quattro minuti, spegni. Non devi guardare niente.
PAUSA: crea /aminds/drives.txt, solo ASCII, righe terminate da LF, due righe esatte:      external 1      e      df1 NAME      (NAME esatto, maiuscole comprese). Una riga sbagliata fa rifiutare il file: il log lo dice (avvio INVALIDO, WRONG-CARD: correggi e ripeti).
AVVIO 4 (immagine H; scheda con drives.txt; Wb13_1.adf = Workbench): accendi, circa quattro minuti, spegni. Niente da guardare.
AVVIO 3 (immagine F; scheda con drives.txt; Wb13_1.adf = Workbench). Tastiera e mouse come al solito; F12 per il menu.
  a. Accendi, aspetta il Workbench. F12: il menu si apre sulla scheda F1 (DF0). F2: la scheda DF1 mostra NAME. F3 poi F4: leggono "not connected (/aminds/drives.txt, then restart)".     -> RIGA 1 e RIGA 2
  b. Su F2 scegli D con Su/Giu' e premi Invio. Il menu si chiude; sul Workbench compare il volume di D (qualche secondo).                                                                -> RIGA 3
  c. Apri la finestra di D (doppio clic); MENTRE il drive gira (si sente, qualche secondo) premi F12 e poi F2: la spia di F2 e' ACCESA (piena), non lampeggia; si spegne quando il drive si ferma. Poi Esc.   -> RIGA 4
  c2. Avvia con il mouse una copia che duri (per esempio trascina il cassetto "C" del Workbench su D: servono una decina di secondi o piu'). MENTRE LA COPIA GIRA premi F12: il menu si apre su F1 e la spia di F2
      LAMPEGGIA in ARANCIONE (alterna pieno bianco e puntinato arancione, circa sei lampeggi completi al secondo). Poi premi F2: ora la spia sta sulla scheda scelta (sfondo arancione) e lampeggia in BLU (pieno e puntinato).
      Il menu congela mouse e tastiera, la copia va avanti da sola. Poi Esc. (Se la copia finisce prima che tu apra il menu, ripeti la copia: non e' un avvio nuovo.)                                      -> RIGA 5
  d. Guarda l'icona nelle tre forme (spenta, accesa, scrittura): forma, leggibilita', dimensione (due caselle; l'hai gia' vista sull'anteprima).                                                  -> RIGA 6
  e. Aspetta che la copia sia finita e che il drive si fermi, poi spegni. SOLO dopo, sul PC, confronta gli sha256: D deve essere cambiato e il file copiato deve esserci. Se cambia anche Wb13_1.adf o NAME e' SOLO
     informazione (non un FAIL); se e' cambiato Wb13_1.adf, R-XD-PERSIST non si legge da questo avvio (tua D6 a).
  Se un passo non e' come descritto: rispondi "no" alla riga e vai avanti (non ripetere; lo registro io).

LE SEI RIGHE (si/no, con una parola se no)
  1 Il menu si apre sulla scheda F1 e F2 mostra NAME.  2 F3 e F4 leggono "not connected".  3 D e' comparso come volume sul Workbench.  4 La spia di F2 era accesa mentre DF1 girava.
  5 La spia di F2 lampeggiava durante la copia: arancione con F1 scelta, blu con F2 scelta.
  6 L'icona va bene (forma e leggibilita', nelle tre forme; sulla scheda scelta SCRITTURA e' blu come ACCESO e solo la forma li distingue: guarda che il lampeggio li' si veda). Se no: che cosa cambieresti.

LOG: salvali in logs/ con i nomi della tabella (la cattura e' come nelle sedute precedenti, dall'accensione: un log che parte tardi e' INVALIDO).

COME SI LEGGE OGNI LOG (sul PC, da /home/francesco/aminds-build/r0572-gate0-wt; il lettore e' releases/R0572_External_Drives_Menu/tests/target/read_sitting_r0572.py; criteri scritti prima nel piano)
  HOST=/home/francesco/aminds-build/r0572-images/host-build   ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom   WB=<la COPIA del Workbench: il file originale che hai copiato>
  R="python3 -I -B releases/R0572_External_Drives_Menu/tests/target/read_sitting_r0572.py"
  $R logs/r0572_c1_f_spooky.log --boot 1 --name r0572-f --df0 Wb13_1.adf
  REFEXPORT_XD=$HOST/refexport_xd ORACLE=$HOST/oracle bash tools/board_compare_exit.sh logs/r0572_c2_h_wb13.log $ROM $WB > logs/r0572_c2_h_wb13.cmp.out
  $R logs/r0572_c2_h_wb13.log --boot 2 --name r0572-h --df0 Wb13_1.adf --cmp logs/r0572_c2_h_wb13.cmp.out
  REFEXPORT_XD=$HOST/refexport_xd ORACLE=$HOST/oracle bash tools/board_compare_exit.sh logs/r0572_c4_h_wb13_df1.log $ROM $WB NAME.adf > logs/r0572_c4_h_wb13_df1.cmp.out      (DF0 = $WB, DF1 = NAME.adf)
  $R logs/r0572_c4_h_wb13_df1.log --boot 4 --name r0572-h --df0 Wb13_1.adf --name-diskette NAME.adf --name-fnv <oracle fnv NAME> --cmp logs/r0572_c4_h_wb13_df1.cmp.out
  $R logs/r0572_c3_f_wb13_df1.log --boot 3 --name r0572-f --df0 Wb13_1.adf --name-diskette NAME.adf --drive-d D.adf
  Esiti: "BOOT n PASS" / "BOOT n FAIL (causa)" / "BOOT n INVALID (causa)" (exit 0 / 1 / 3). INVALID = non conta, si RIPETE (una volta per ogni causa diversa; se la STESSA causa non legata ai tempi invalida due volte mi fermo e ti chiedo).
  FAIL = valido e fallito: non si ripete per vedere se passa. Le cause e le firme: docs/gate3/rule3_injections.txt (62 casi, 62 classificati come dichiarato).

NON SEPARABILE (scritto prima, regola 3): l'impronta della cartella (non e' nel log: la controlli tu prima); corrente/cavo/scheda staccati (una classe: BOOT-NOT-COMPLETED); log vuoto o partito tardi (una classe: CAPTURE-LATE);
  una copia dell'avvio 3 mai partita, senza richiesta ne' errore di scheda (la decide il tuo "no" alla riga 3); le tue risposte.

RIENTRO: se qualcosa non va, rimetti sulla scheda kernel8-r0569-shipped/ (l'immagine consegnata oggi, sha256 daf1645b552206406cac621abf6eec9b7b48480a770aab1a3cf9dda6dfbb8c0a), o, se serve ancora indietro, kernel8-r0565-shipped/ (84efe43b040ef9fc4627933c229d4105a8854e501bd39f94c3ee4a0d2c97596d).
  Entrambe ignorano drives.txt; restano in /home/francesco/aminds-target-images/ e non si toccano.
DOPO LA SEDUTA: sha256 dei dischetti (Spooky, Workbench, NAME invariati; D cambiato), i log con questi nomi, i verdetti dei lettori. Se tutto regge e l'icona e' approvata, il Gate 5 propone il congelamento.
```
