DOMANDE PER FRANCESCO - USB del Pi 4 al posto del Pico (ricerca, 2026-11-21)
=============================================================================

Base: findings.md (citato F n.m, A n, P n, U n). La tua decisione gia' presa:
"decisione b" (Circle solo da consultare, mai copiato). Ogni domanda ha una
risposta raccomandata e il perche'. Basta rispondere con le lettere.

In breve: si puo' fare senza il Pico, senza interrupt e senza GIC, con lo
stack USB sul core 3 (oggi libero) che produce gli STESSI pacchetti di oggi;
tutto il resto (menu F12, registrazione [BI], Oracolo) resta com'e'. Il rischio
vero e' l'accensione PCIe + VL805, che nessun documento ufficiale descrive, e
un hub USB 2.0 dentro il VL805 che rende obbligatori l'hub e le transazioni
"split" anche per tastiera e mouse. Stima: 6 release (5-8), 7-14 sedute.

---------------------------------------------------------------------------
Q1 - Roadmap. Come entra questo lavoro?
  a) Roadmap v2.3 con una nuova milestone, "Ingresso USB" (nome da
     scegliere), accanto a SIMD Paths, con un suo file di stato, come Disk
     Menu.
  b) Release dentro SIMD Paths.
  c) Dopo SIMD Paths, in sequenza.
  Raccomandata: (a). E' architettura nuova (PCIe, un core dedicato, un
  driver nuovo) con una sua accettazione sulla scheda; non c'entra con
  l'obiettivo di SIMD Paths. Non tocca il codice della macchina, come Disk
  Menu, e il §12 lo dice in una riga ("non aggiunge dispositivi alla
  macchina").

Q2 - ADR-0034 D1 (oggi: "variante B, il RP2040 decodifica l'HID").
  a) Emendamento A2 di ADR-0034: una variante D, "il Pi decodifica l'HID
     sul core 3 ed emette lo stesso flusso di eventi su un collegamento in
     memoria"; il contratto dei pacchetti resta vincolante; la regola di
     collocazione diventa "nel microcontrollore di tastiera virtuale".
  b) Un ADR nuovo che sostituisce ADR-0034.
  Raccomandata: (a). Le invarianti di D2-D4 (eventi, non fili; pacchetto
  post-keymap; modello CIA unico punto d'ingresso) restano tutte vere; cambia
  solo dove gira la decodifica. Il testo si ratifica al Gate 2 della prima
  release; ora basta la direzione.

Q3 - Le fonti (protocollo Gate 0, famiglia B). Ammetti:
  3a) xHCI 1.2c (Intel), USB 2.0, HID 1.11 e HID Usage Tables 1.7 come fonti
      PRIMARIE per le domande USB della piattaforma ospite?
      Raccomandata: si'. Sono i documenti che definiscono l'interfaccia;
      pubblici, gratuiti. Oggi il firmware del Pico cita TinyUSB perche' nel
      repository non c'e' nessuna specifica HID (F1.7).
  3b) Linux v6.12 e rpi-6.12.y, U-Boot v2026.10 e Circle Step51.1.1 come
      fonti di IPOTESI, solo per i registri PCIe del BCM2711, il tag
      0x00030058 e le anomalie del VL805: lette e citate a commit fisso, mai
      copiate, ogni fatto confermato sulla scheda?
      Raccomandata: si'. Sul PCIe non esiste altro: il datasheet BCM2711 non
      ha un capitolo PCIe (F1.1). Attenzione: le tre fonti sul PCIe sono UNA
      sola discendenza (Circle dichiara di essere portato da Linux), quindi
      contano come un testimone (F2.4).
  3c) La documentazione Raspberry Pi e rpi-eeprom come prova SECONDARIA del
      fornitore (estensione di ADR-0060 S4, oggi solo per EMMC2)?
      Raccomandata: si'. Sono le sole fonti che dicono che la tua scheda Rev
      1.5 non ha la EEPROM del VL805 e che l'hub USB 2.0 e' dentro il VL805.
  3d) Le specifiche PCI-SIG (PCIe, CEM, intestazione di configurazione) non
      sono state trovate pubbliche: accetti l'intestazione di
      configurazione come ipotesi (da Linux/Circle) confermata sulla scheda?
      Raccomandata: si'. In alternativa bisogna procurarsi i documenti.

Q4 - Il Manifesto.
  a) Nessun emendamento: le fonti entrano con la via di ADR-0073 S0
     ("fonti aggiuntive valutate"), come per il manuale GIC.
  b) Aggiungere le specifiche USB alla lista del §4.3.1.
  Raccomandata: (a). Il disegno non cambia nessuna clausola: il §13.5 gia'
  prevede l'acquisizione dell'input come pipeline, il §17.3 copre le meta'
  lato host, e il Manifesto v2.2 non nomina mai il RP2040.

Q5 - Il destino del RP2040.
  a) Scelto in compilazione: il RP2040 resta il default fino alla release
     di accettazione; poi USB diventa il default e il RP2040 resta
     compilabile come rollback per una milestone; poi una release lo toglie.
  b) Tolto subito al passaggio di default.
  c) Entrambi attivi insieme.
  Raccomandata: (a). (c) non e' possibile cosi' com'e': due flussi con due
  numeri di sequenza nello stesso decodificatore si confondono (F4 A5).
  Con (a) un problema USB sulla scheda non ti lascia mai senza tastiera.

Q6 - Joystick e gamepad: quali dispositivi?
  a) Gli stessi di oggi: i dispositivi HID letti dal loro descrittore
     (croce/hat + 2 pulsanti, levette con la soglia di C-PAD2) piu' lo
     Speedlink Competition Pro con il suo descrittore salvato.
  b) (a) piu' i pad Xbox 360/One (non sono HID: driver per modello).
  c) (a) piu' PlayStation e Switch Pro con regole specifiche.
  Raccomandata: (a). E' quello che il Pico fa oggi, il codice si sposta
  intatto; (b) e (c) sono driver per modello, si aggiungono dopo se servono.
  Nota: il joystick non e' stato provato con il firmware attuale (R-DM-JOY),
  e il Competition Pro sul Pico cade dal bus: sul VL805 non si sa (U7).

Q7 - Il core 3.
  a) Il core 3 va allo stack USB; R-PRES-CORE3 (la presentazione sul core
     3, oggi IN ATTESA) resta in attesa e, se un giorno scatta, cerca un
     altro posto.
  b) Il core 3 resta riservato; USB altrove.
  Raccomandata: (a). Il core 0 non ha margine (fino al 103,8 % di una linea
  su Spooky Town prima di R0559), il core 1 e' di Denise, il core 2 del flip
  e della mailbox; il trigger di R-PRES-CORE3 non e' scattato (la regola L
  tiene).

Q8 - Il LED del Caps Lock sulla tastiera USB.
  a) Si': quando il blocco cambia, il Pi manda al LED il comando
     SET_REPORT, come faceva la tastiera dell'A500.
  b) No: resta spento come oggi.
  Raccomandata: (a). La specifica HID dice che la tastiera non accende il
  LED da sola (F1.7); col Pico non si poteva (niente canale di ritorno). Il
  guest non vede nulla di diverso.

Q9 - Dove vivono i moduli che si spostano (keymap, Caps Lock, combinazione
  di reset, F12, mouse, pad: 1.245 righe gia' testate sul PC).
  a) Spostati in una cartella comune della HAL (per esempio src/hal/usbhid/),
     usata sia dal kernel del Pi sia, finche' esiste, dal firmware del Pico;
     lo spostamento e' una release piccola a se'.
  b) Compilati dal posto attuale (firmware/rp2040/src/) anche nel kernel.
  Raccomandata: (a). E' una modifica della struttura del repository (tua,
  §6.3); una sola copia dei sorgenti; (b) lascerebbe il kernel dipendere da
  una cartella che vuoi eliminare.

Q10 - Il piano e il modello.
  a) Sei release: P1 fonti, disegno e spostamento (solo PC); P2 sonda sulla
     scheda (PCIe, VL805, un comando xHCI andata e ritorno); P3
     enumerazione con l'hub sul core 3; P4 tastiera; P5 mouse e joystick
     (unibile a P4); P6 passaggio di default e accettazione. Opus ai Gate
     2-3 di P1-P3 (architettura nuova), Sonnet dopo.
  b) Fondere P2 e P3 (cinque release, piu' rischio in una sola).
  Raccomandata: (a). La sonda P2 elimina presto i rischi che altrimenti
  affonderebbero P3: il blocco al primo "Enable Slot" che U-Boot ebbe nel
  2020 era un problema di cache (U1), il firmware del VL805 sulla Rev 1.5 va
  caricato a ogni reset (U2), e la mailbox a runtime e' del core 2 (U3).
  Ogni seduta sulla scheda resta tua: io preparo immagine, tabella e log.
