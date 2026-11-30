R0574 Gate 4 - controllo delle domande da una sessione nuova (regola 2026-11-25), 2026-11-30, Sonnet 5.5, sola lettura.
Verdetto: "fix first". Diagnosi confermata: IP8 usa t= (tempo dell'Amiga); ratio= e' (ms d'Amiga / ms veri) x 100 della finestra di 5 s che finisce alla riga (guest.c ~1250-1262);
pt_floor/pt_stat 124,2-124,5 in ogni riga dell'avvio 2. Rifatto fuori linea: regola attuale, avvio 2 1259/2701 coppie in FAIL (1493 righe), avvio 1 0/3777; con D = somma di 500/ratio:
avvio 1 0 FAIL, avvio 2 0/2699; campione fermo FAIL 100%, campione a 90/s FAIL 89-91% delle coppie (verdetto FAIL). ratio= e' un orologio valido (intero: errore <= 0,5% a finestra;
ratio=0 da escludere). pt_stat come orologio sarebbe circolare (e' la grandezza provata); floor/stat in 100..125 e' un buon controllo in piu'.
HP8: pt mnt=1/0 in tutte le 126 righe dell'avvio 1; il lettore stampa CONFIRMED con a7=a8=si (riga 686). Il joystick e' stato staccato 6 volte: NON RAGGIUNTA solo per il mouse.
Numeri: sha dei log, 1493, ratio avvio 1 (125 a 100, una a 86), avvio 2 80-129, 7 named, 9 finestre, pd_unmount 6, R0576 if1 177 / if2 20 notjoy: corretti.
ERRORI corretti prima di chiedere: R0562 ratio 70-111 (non 70-96); 124,5 (non 124,4); HP8 "per il mouse"; la frase oscura di 1a sul controllo di regressione; "il lettore non cambia"
in 2a (cambia per la domanda 1); una riga che dice che un avvio solo col passo f oggi e' INVALID per il lettore (read_s3b.py:666-675, NO-SWAP-WB/NO-SWAP-GAME); "provato dai test,
per la parte del convertitore" (test_ptr_mouse.c ~205; sp_repeat in test_ptr_wire.c senza un'asserzione esplicita); 1b "secondo la tabella".
