R0577 - Gate 0: le risposte di Francesco, testuali (2026-12-01), alle domande come poste (docs/gate0/domande.md)

Domanda 1 (terzo avvio per la misura del core 0):        "a: solo due avvii (Recommended)"
Domanda 2 (l'immagine RP2040 senza avviarla se identica): "a: uso quella, senza avviarla (Recommended)"
Domanda 3 (il mouse staccato con un pulsante premuto):    "b: lascio la riga aperta"
Domanda 4 (R-MMU-LOWPERI):                                "a: la lascio registrata com'è (Recommended)"
Domanda 5 (altri pad, R-USB-PAD-REAL e R-USB-PAD-IDENT):  "a: decido alla chiusura (Recommended)"

Conseguenze: la seduta S3 ha due avvii (l'immagine di serie nuova con USB e drive; l'immagine hash con USB per l'Oracolo); la voce "costo del drenaggio" dell'accettazione resta letta sulle
immagini senza drive (R0573, R0574) per sua scelta; l'immagine RP2040 non si avvia se e' identica byte per byte a kernel8-r0575-shipped.img (altrimenti la domanda gli torna con i numeri);
R-USB-PTR-UNPLUG-BOARD resta aperta oltre la chiusura; R-MMU-LOWPERI resta registrata; R-USB-PAD-REAL e R-USB-PAD-IDENT si decidono al congelamento di P6, con tutti i risultati davanti.
