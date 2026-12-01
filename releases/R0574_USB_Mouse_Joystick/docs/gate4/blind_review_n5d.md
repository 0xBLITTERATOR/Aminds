R0574 N-5 - revisione cieca stretta, terza ripetizione (Opus 5.5, sola lettura), 2026-11-30, su 496ec296 contro be83a2f1
VERDETTO: PASS WITH CONDITIONS (una condizione, solo di documentazione).
1 (a, pass) Un FAIL vince sull'INVALID di cattura e l'INVALID blocca ancora il PASS: stat_inv ritornato solo dopo `if live: FAIL` (read_s3b.py:705-712, :780-788); nessun percorso da' PASS con stat_inv.
  Casi propri: t=50 mancante + FATAL -> FAIL FATAL (avvio 1 e 2); gap + dm_orphan -> FAIL ORPHAN; ratio=0 a t=150 + kbd_seq_gaps -> FAIL IP4; una riga su due mancante e contatori fermi -> INVALID
  STATUS-GAP (0 coppie), con FATAL o stack 5000 -> FAIL FATAL / FAIL STACK; ratio=0 ovunque + USB dead -> FAIL DEAD; gap + a2 no -> INVALID STATUS-GAP (log sano + a2 no -> FAIL ANSWER-DIREZIONI:
  come il foglio, "con il log sano"); gap + FATAL + a2 no -> FAIL FATAL. Nota bassa preesistente: sull'avvio 1 ratio=0 su una riga non prima prima di "menu opened" da' FAIL RULE-L (rule_l tratta
  ratio != 100 come violazione, :308): mai un PASS. Cosmetico: quando vince un FAIL, niente dice che la cattura aveva anche un buco.
2 (b, pass) I due casi passati da INVALID a FAIL IP8: ogni riga di FAIL viene da una coppia giudicata (ratio=0 a t=50 + campione fermo: 39 righe, nessuna a cavallo, 216 saltate; t=50 mancante: 38, 208).
3 (c, pass) R-S3B-READER-TORN registrato onestamente (specs:947; FORMAT_NOTES.txt:9; usb_boot.c:1204; 0 e 0 "torn" nei log veri). Nota: ne' esso ne' R-USB-PTR-UNPLUG-BOARD sono nel registro della sezione 17, solo nella 21: da portare nel registro di chiusura.
4 (d, pass) Selftest 171/171, 0 sbagliate; rilettura identica (S3B VERDICT PASS).
5 (CONDIZIONE, documentazione) response_n5.md (ultima sezione, punto 3) dice che il punto (4) della tabella stampata riporta "un FAIL nel log e' riportato per primo": non lo diceva (read_s3b.py:828). Cosmetico: la docstring (read_s3b.py:15-17) mette ancora gli INVALID di cattura al punto (1), prima dei FAIL.
