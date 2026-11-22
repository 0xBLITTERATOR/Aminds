R0566 (P1 di Native USB Input) - GATE 1: COSA RATIFICHI (2026-11-22)
====================================================================

Te lo porto dopo il Gate 2 cieco (Opus). Se il Gate 2 cambia un testo, questo
foglio si aggiorna prima che tu lo veda. Le tue decisioni gia' prese valgono e
non si richiedono: "decisione b", Q1-Q10 "tutte raccomandate", la Roadmap v2.3
("a: approvo (Recommended)", N1-N7 "a: tutte raccomandate (Recommended)"),
"a: D1 a, D2 a (Recommended)".

Aggiornato dopo il primo Gate 2 cieco (BLOCCATO su tre correzioni di testo,
tutte applicate nella revisione 2; docs/gate2/response_1.md). Nessuna
correzione cambia una tua decisione. Si fa ora una seconda revisione cieca,
ristretta, prima che tu ratifichi.

COSA RATIFICHI, UNA RIGA CIASCUNO
1. ADR-0034 Amendment A2 (docs/adr_0034_a2_draft.md): la variante D (il Pi
   decodifica l'HID sul core 3 e manda lo stesso flusso di eventi per un
   collegamento in memoria) diventa l'obiettivo; il Pico (B) resta quello di
   default fino a P6; i dieci moduli sono la "MCU della tastiera virtuale",
   una sola copia in src/hal/usbhid/ usata da entrambi; il contratto dei
   pacchetti resta vincolante. Anche alcuni compiti che oggi fa il main.c del
   Pico (il DEV_STATUS ripetuto ogni secondo, un campione del mouse almeno
   ogni 8 ms, gli avvisi di collegamento, il driver della Competition Pro)
   sono della MCU virtuale; sotto D li dovra' fare il Pi, e si decide in P4 e
   P5. Il resto (il filo, il core 3, il mailbox, la mappa di memoria, il LED)
   e' solo nominato: la Roadmap ne descrive il piano, ma ognuno si decide
   nella sua release.
2. ADR-0088 (docs/adr_0088_draft.md): le fonti e i loro gradi come hai gia'
   deciso (USB 2.0, xHCI, HID, HUT primarie; Linux, U-Boot e Circle ipotesi,
   un solo testimone sul PCIe, mai copiati; la documentazione Raspberry Pi,
   rpi-eeprom e il datasheet Intel come fonti secondarie del fornitore),
   con le loro versioni fissate. Cose aggiunte dalla sessione, da approvare
   con la ratifica:
   - la wiki del mailbox Raspberry Pi tra le fonti secondarie: viene dalla
     Roadmap v2.3 che hai approvato (§9B), non dalla tua risposta Q3 3c; la
     sua versione si fissa in P2;
   - i confini scritti per ogni argomento (per esempio cosa vuol dire "le
     particolarita' del VL805") e le cautele sul datasheet Intel;
   - per il tag del mailbox e il VL805, come per il PCIe, due sorgenti non
     contano come due testimoni finche' non si mostra che una non ha preso
     il fatto dall'altra;
   - quattro documenti del pacchetto USB 2.0 (sul risparmio energetico, sui
     descrittori di interfaccia, sulla modalita' di test) restano da leggere
     prima del Gate 2 di P3; non servono a P1.
3. Lo spostamento (specs/usbhid_move.md): 24 file spostati con git mv;
   cambiano solo due righe di commento che citano il vecchio percorso (una in
   un header spostato, una in am_disk_menu.h del Pi), nessuna riga di codice;
   nessun cambiamento alla build del Pi; un controllo esistente (l'elenco dei
   memset del lazy audio) riceve due righe per am_keymap.c; un controllo nuovo
   in verify (check_usbhid_move.sh) tiene i moduli fuori dalla macchina, e P4
   dovra' aggiornarlo per nome quando collega i moduli al Pi. La prova: le
   immagini del Pi e quella del Pico restano identiche byte per byte.
   Nessuna seduta sulla scheda: nessuna immagine cambia e il Pico ha gia' il
   firmware giusto, quindi non c'e' niente da avviare ne' da riprogrammare.

UN FATTO PER L'ORDINE DEI MERGE (non e' una domanda)
R0566 e R0561 (fermo per tua decisione) modificano lo stesso elenco del
controllo lazy audio. Chi entra in main per secondo aggiunge le righe
dell'altro; se entra prima R0566, R0561 al rebase deve aggiungere le due righe
di am_keymap.c nei suoi due elenchi. L'ordine resta tuo.

PUNTI APERTI, CON LA RACCOMANDATA (D3 e D4 continuano le D1-D2 del Gate 0)
D3 - Una frase nel protocollo del Gate 0 che rimanda all'ADR-0088: solo un
     rinvio, senza ripetere gradi o regole (le regole stanno solo nell'ADR).
     a) Aggiungerla, accanto al paragrafo di WinUAE/vAmiga: chi scrive o
        rivede i prossimi Gate 0 (P2-P6) sa dove sono le regole delle fonti
        USB.
     b) Non aggiungerla: basta l'ADR (come per l'ADR-0073).
     Raccomandata: (a). Le regole valgono per cinque release ancora, e il
     protocollo e' quello con cui il Gate 2 controlla ogni Gate 0. Il primo
     Gate 2 l'ha giudicata corretta, purche' sia solo un rinvio.

D4 - Il controllo di compilazione "freestanding" oggi copre 8 moduli su 10
     (mancano am_hostmap.c e am_pad_quirk.c).
     a) Aggiungere i due moduli, due righe in piu' nel controllo esistente.
        Al Gate 1 li ho provati, e il Gate 2 li ha riprovati con entrambi i
        compilatori: compilano gia' senza errori.
     b) Lasciarlo com'e': non e' strettamente parte dello spostamento.
     Raccomandata: (a). La cartella dice "moduli portabili", e il controllo
     deve coprirli tutti; il costo e' nullo e non cambia nessuna immagine.

Per rispondere: "R0566: ratifico A2 e ADR-0088; D3 a; D4 a" (o le lettere che
preferisci). Dopo: il Gate 3 su Opus (lo spostamento e la prova), poi il
Gate 4 sul PC. Nessuna seduta sulla scheda per questa release.
