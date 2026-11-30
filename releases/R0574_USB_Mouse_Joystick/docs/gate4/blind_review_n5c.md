R0574 N-5 - revisione cieca stretta, seconda ripetizione (Opus 5.5, sola lettura), 2026-11-30, su be83a2f1 contro 9268f891
VERDETTO: PASS WITH CONDITIONS. La condizione di n5b e' soddisfatta; una condizione nuova (ordine) e un buco preesistente (righe "torn").
1 (pass) 20 schemi di righe mancanti / ratio 0 o mancante: nessuno da' PASS nascondendo un guasto (una su due mancante con contatori fermi: INVALID STATUS-GAP; righe doppie, t all'indietro,
  prefisso strappato, REWOUND perso: STATUS-GAP; ratio 0, assente, "1O0", -5: STATUS-RATIO). Nota bassa: ratio=10000 su ogni riga con contatori fermi da' PASS (1000 e 300 FAIL IP8):
  nessun limite di plausibilita' del ratio, ma nessuna perdita di cattura produce questo schema.
2 (pass, nota cosmetica) La prima riga di un segmento e' esente correttamente (ratio=0 sulla prima riga + contatori fermi: FAIL IP8, 595 coppie). ratio=0 sulla prima riga dopo ogni riavvio:
  PASS sia sull'avvio 2 sia sull'avvio 1 - contraddice la ragione data per non aggiungere quel caso (RULE-L lo boccerebbe): l'esenzione dopo un riavvio funziona ma non ha prova nel selftest.
  Cosmetico: anche la seconda riga di un segmento non e' mai un estremo di coppia: ratio=0 li' da' INVALID senza coppie saltate (troppo severo ma sicuro).
3 (CONDIZIONE, media) L'INVALID nuovo prende il posto di FAIL veri e non li stampa: read_s3b.py:513-517 ritorna prima di riportare la lista dei FAIL. Con t=50 mancante (o ratio=0 a t=50):
  FATAL, USB dead, stack 5000, kbd_seq_gaps, dm_orphan passano da FAIL (9268f891) a INVALID (be83a2f1), senza causa stampata. Il foglio mette FATAL sopra l'INVALID di qualita' del log
  ("finisce prima di due minuti senza FATAL"); il lettore stesso fa cedere BOOT-NOT-COMPLETED a ogni FAIL (:446-450). Una riga mancante non rende falsi un FATAL, un contatore cumulato o lo stack;
  le regole di coppia sono gia' protette. Correzione: l'INVALID di gap/ratio solo se la lista dei FAIL e' vuota (come :449), o riportarli insieme.
4 (CONDIZIONE o rischio registrato, media, PREESISTENTE) "0 coppie giudicate -> PASS" ancora possibile con istantanee "torn" (accettate per disegno, FORMAT_NOTES.txt:9, mai contate come saltate):
  torn su ogni riga tranne t=5 e t=180, contatori fermi: PASS con 0 coppie (anche il lettore vecchio). Guasto realistico: seqlock delle statistiche USB bloccato dispari da t=60 (usb_boot.c:1204):
  ogni riga dopo stampa "usb: torn" e " kb: - pt: - pd: -"; l'avvio 2 da' PASS su 45 coppie fino a t<=55. Da decidere: nello scopo di N-5 o rischio registrato. I log veri: 0 torn.
5 (pass) Selftest 163/163, 0 sbagliate; rilettura dei log veri identica a reading_n5.txt (3777 e 2701 coppie, 0 saltate). reading_n5.txt non porta in testa il comando.
6 (nota, bassa) La tabella stampata dal lettore dice "decisa prima della seduta" ma porta il punto (4), aggiunto dopo (datato); run_sheet_s3b.txt non aggiornato in proporzione.
Lavoro: /tmp/claude-1000/-home-francesco/8d703c65-af07-4c63-9210-3497afbd4964/scratchpad/review_n5c/
