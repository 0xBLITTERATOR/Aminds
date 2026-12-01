R0574 N-5 - revisione cieca stretta, ripetizione (Opus 5.5, sola lettura), 2026-11-30, sul commit 9268f891 contro 96014c42
VERDETTO: PASS WITH CONDITIONS. Condizioni 3 e 4 e note 1, 2, 8, 10 soddisfatte; rilettura dei log veri identica a reading_n5.txt (S3B PASS). Una condizione nuova.
1 (CONDIZIONE, media) La guardia della riga mancante puo' nascondere un guasto vero: nessun minimo di coppie giudicate. Una riga mancante va bene (t=50 mancante: PASS; con il campione a 90/s o fermo: FAIL IP8).
  Ma con una riga di stato su due mancante e il campione fermo da 20 s il lettore stampa "0 pair(s) read, 136 NOT judged, 136 of them across such a step" e da' PASS (il lettore di 96014c42 dava FAIL IP8).
  Lo stesso buco c'era gia' per ratio=0 (ratio=0 su ogni riga e campione fermo: PASS col vecchio e col nuovo). Una su tre mancante e' ancora presa (11 coppie, FAIL IP8). Un log con 0 coppie giudicate
  (o, a ragione, con una riga di stato mancante: un difetto di cattura) non deve leggersi PASS: INVALID, oppure IP8 NOT-JUDGED che blocca il PASS. I log veri non sono toccati (3777 e 2701 coppie, 0 saltate).
2 (pass) Condizione 3: warp_ratio 80..129 (inject_s3b.py:353-365); bordi trovati: floor 125,8/s PASS 125,9 FAIL; 99,6 PASS 99,0 FAIL; stat_adj +1/+2; floor_adj +68/+69; stat_pause 1,55/1,6 s; floor_pause 1,696/1,7 s: come n5_mutants.txt.
3 (pass) Condizione 4: STATUS_PERIOD_S = 5 = guest.c:771; passo esatto anche dopo un riavvio (guest.c:1414, :1201); prefissi gap_c/bad_c sulle finestre i1+1..i2; INFORMATION stampata.
4 (pass) Nessun cambio di verdetto non voluto: i 157 casi su vecchio e nuovo lettore; cinque differenze, tutte volute (stat_pause 1,6 e floor_pause 1,7 ora FAIL per ceil; t=50 mancante ora PASS; due etichette HP8m NOT-REACHED -> REFUTED, verdetto FAIL ORPHAN invariato).
5 (pass) Note 1, 2, 8, 10.
6 (pass) Selftest 160, 0 sbagliate; rilettura dei log veri identica.
7 (nota) Mutanti propri: uccisi M2 (guardia tollera una riga mancante), M4 (fmax ceil), M5 (smax ceil); sopravvivono M1 (gd != 5 -> gd > 5: equivalente in pratica), M3 (ogni coppia saltata contata "across a step":
  il caso ratio=0 non asserisce " 0 of them across such a step"), M6 (HP8m REFUTED senza la premessa pt_unmount >= 1; dm_orphan puo' venire dal joystick: cosmetico), M7 (il conteggio dei buchi include la finestra di L1: quasi equivalente).
8 (cosmetico) STATUS_PERIOD_S duplica PERIOD = 5 a read_s3b.py:33.
Lavoro: /tmp/claude-1000/-home-francesco/8d703c65-af07-4c63-9210-3497afbd4964/scratchpad/review_n5b/
