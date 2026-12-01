R0574 - Gate 4 (seduta S3b, 2026-11-30): le domande per Francesco dopo la lettura dei log
==========================================================================================

Log: logs/r0574_s3b_f.log (sha256 0192039e01fa07bd08a61e5fa9aa8d26a554337830914ad15d00f999981ff6d6) e logs/r0574_s3b_p.log (sha256 3cee8443583bab00d8c578a7c93aa35dfe860311e2ca08ca7d0fe97162a0674f).
Le sue risposte (testuali): 1-7 SI, 8 "N/A", 9-12 SI; velocita' "giusta"; dischetti "Wb13_1.adf e Bubble Bobble.adf".
Lettore: read_s3b.py lanciato con --a8 si SOLO PER PROVA (la sua risposta e' N/A, il lettore accetta solo si o no): avvio 1 PASS, avvio 2 FAIL per la regola IP8 (1493 righe), S3B VERDICT FAIL.

Che cosa dice il log, in breve
- Avvio 1: tutto il resto passa. Nessun frame perso, regola L sana (9 finestre fino al menu, nessuna sotto -5.000 us), i due scambi di dischetto con il riavvio, il joystick riconosciuto
  per nome a ogni collegamento (7 volte), nessun dispositivo 0738 (HP2 confermata), il mouse in modo boot (HP1). Il mouse NON e' mai stato staccato: pt_unmount = 0 in tutto l'avvio.
- Avvio 2: il lettore da' FAIL alla regola IP8, che controlla che il mouse mandi il suo campione circa 125 volte al secondo. Il mouse lo manda giusto: 124,5 volte per secondo vero, in tutto
  l'avvio (pt_floor 49065, pt_stat 394, il contatore che scatta una volta al secondo vero: 394 secondi veri contro 375 secondi d'Amiga). L'errore e' del lettore (e della specifica, MJ-9 IP8, da cui viene): misura il tempo fra due righe con il
  "t=" della riga, che e' il tempo dell'Amiga, e lo tratta come tempo vero. Sull'immagine con la sonda l'Amiga non va sempre a velocita' esatta (il campo ratio= delle righe va da 80 a 129;
  a ratio 80 cinque secondi d'Amiga sono 6-7 secondi veri, a 128 sono 4): e' il costo della sonda, gia' noto (il log della sonda di R0562 aveva ratio 70-111; e' il motivo per cui la regola L
  non si legge mai sull'avvio 2, R-DM-PROBE-L). Sull'avvio 1 ratio e' 100 in tutte le righe tranne una, e la regola passa.
- Un secondo errore del lettore, trovato qui: con --a8 si stampa "HP8 CONFIRMED" anche se il mouse non e' mai stato staccato (pt_unmount 0). Per il mouse dovrebbe dire NON RAGGIUNTA (il joystick invece e' stato staccato 6 volte: per lui HP8 regge).
- R0576 (letto dallo stesso log): le due interfacce del ricevitore 3151:4011 risultano "notjoy" (if1 177 byte: telecomando e tastiera; if2 20 byte: pagina del costruttore): R0576 non le
  guiderebbe come joystick. Nessuna domanda per R0576.

Domanda 1. La regola IP8 sull'avvio 2: errore del lettore, che cosa faccio?
- "a: correggo il lettore e rileggo gli stessi log, nessun avvio in piu' (Recommended)": una nota datata (N-5) corregge la specifica e il lettore: il tempo vero fra due righe si calcola dalla
  velocita' che ogni riga stampa (ratio=), non dal "t=" dell'Amiga. Insieme, HP8 per il mouse chiede anche che il mouse sia stato staccato davvero. Il lettore corretto deve ancora dare
  FAIL sui guasti provati sul PC (campione fermo, campione a 90 al secondo); poi rileggo i tuoi due log. Costo: la regola cambia DOPO aver visto il log; lo dichiaro nella nota, e la correzione passa da una revisione cieca stretta prima della rilettura.
- "b: l'avvio 2 e' FAIL come dice il lettore: release correttiva": la tabella decisa prima viene applicata alla lettera. Costo: nel codice non c'e' niente da correggere (il mouse va a 124,5 al
  secondo vero); la release correttiva correggerebbe lo stesso solo il lettore, e secondo la tabella la seduta andrebbe rifatta.

Domanda 2. La risposta 8 (staccare il mouse con un tasto premuto) e' "N/A": il log conferma che il mouse non e' mai stato staccato. Il passo f non e' stato fatto (forse anche per come l'ho scritto
nella mia tabella: "(Facoltativo: torna al Workbench ...)" poteva sembrare riferito a tutto il passo). La tabella decisa prima vuole la risposta 8 per il PASS.
- "a: rifaccio l'avvio 1 intero, questa volta con il passo f (Recommended)": stessa immagine kernel8-r0574-s3b-f, stesse prese, il joystick prima della corrente, un nuovo log
  (r0574_s3b_f2.log), circa 10 minuti; il lettore e' lo stesso (salvo la correzione della domanda 1). Prova sulla scheda che un tasto del mouse non resta premuto quando lo stacchi (sul PC
  e' provato dai test, per la parte del convertitore). Un avvio piu' corto, solo con il passo f, il lettore oggi lo darebbe INVALID (vuole i due cambi di dischetto): servirebbe
  un'altra modifica del lettore, per questo non lo propongo.
- "b: accetto senza: il mouse staccato resta provato solo sul PC": HP8 per il mouse resta NON RAGGIUNTA, annotata come rischio con un nome (R-USB-PTR-UNPLUG-BOARD); nessun avvio in piu'.
  Costo: un tasto che restasse premuto dopo aver staccato il mouse lo scopriresti usando la macchina.
