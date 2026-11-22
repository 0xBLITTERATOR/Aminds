R0566 (P1 di Native USB Input) - GATE 1: COSA RATIFICHI (2026-11-22)
====================================================================

Te lo porto dopo il Gate 2 cieco (Opus). Se il Gate 2 cambia un testo, questo
foglio si aggiorna prima che tu lo veda. Le tue decisioni gia' prese valgono e
non si richiedono: "decisione b", Q1-Q10 "tutte raccomandate", la Roadmap v2.3
("a: approvo (Recommended)", N1-N7 "a: tutte raccomandate (Recommended)"),
"a: D1 a, D2 a (Recommended)".

COSA RATIFICHI, UNA RIGA CIASCUNO
1. ADR-0034 Amendment A2 (docs/adr_0034_a2_draft.md): la variante D (il Pi
   decodifica l'HID sul core 3 e manda lo stesso flusso di eventi per un
   collegamento in memoria) diventa l'obiettivo; il Pico (B) resta quello di
   default fino a P6; i dieci moduli sono la "MCU della tastiera virtuale",
   una sola copia in src/hal/usbhid/ usata da entrambi; il contratto dei
   pacchetti resta vincolante; il resto (il filo, il core 3, il mailbox, la
   mappa di memoria, il LED) e' solo nominato e si decide nella sua release.
2. ADR-0088 (docs/adr_0088_draft.md): le fonti e i loro gradi come hai gia'
   deciso (USB 2.0, xHCI, HID, HUT primarie; Linux, U-Boot e Circle ipotesi,
   un solo testimone sul PCIe, mai copiati; la documentazione Raspberry Pi,
   rpi-eeprom e il datasheet Intel come fonti secondarie del fornitore),
   con le loro versioni fissate e i confini di ogni argomento.
3. Lo spostamento (specs/usbhid_move.md): 24 file spostati con git mv;
   cambiano solo due righe di commento che citano il vecchio percorso (una in
   un header spostato, una in am_disk_menu.h del Pi), nessuna riga di codice;
   nessun cambiamento alla build del Pi; la prova
   che le immagini del Pi e quella del Pico restano identiche byte per byte.
   Nessuna seduta sulla scheda: nessuna immagine cambia e il Pico ha gia' il
   firmware giusto, quindi non c'e' niente da avviare ne' da riprogrammare.

PUNTI APERTI, CON LA RACCOMANDATA (D3 e D4 continuano le D1-D2 del Gate 0)
D3 - Un paragrafo nel protocollo del Gate 0 che rimanda all'ADR-0088.
     a) Aggiungerlo, accanto a quello di WinUAE/vAmiga: chi scrive o rivede i
        prossimi Gate 0 (P2-P6) trova li' le regole delle fonti USB.
     b) Non aggiungerlo: basta l'ADR (come per l'ADR-0073).
     Raccomandata: (a). Le regole valgono per cinque release ancora, e il
     protocollo e' quello con cui il Gate 2 controlla ogni Gate 0.

D4 - Il controllo di compilazione "freestanding" oggi copre 8 moduli su 10
     (mancano am_hostmap.c e am_pad_quirk.c).
     a) Aggiungere i due moduli, due righe in piu' nel controllo esistente.
        Al Gate 1 li ho provati: compilano gia' senza errori.
     b) Lasciarlo com'e': non e' strettamente parte dello spostamento.
     Raccomandata: (a). La cartella dice "moduli portabili", e il controllo
     deve coprirli tutti; il costo e' nullo e non cambia nessuna immagine.

Per rispondere: "R0566: ratifico A2 e ADR-0088; D3 a; D4 a" (o le lettere che
preferisci). Dopo: il Gate 3 su Opus (lo spostamento e la prova), poi il
Gate 4 sul PC. Nessuna seduta sulla scheda per questa release.
