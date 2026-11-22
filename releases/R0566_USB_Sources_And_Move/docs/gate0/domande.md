R0566 (P1 di Native USB Input) - GATE 0: DOMANDE PER FRANCESCO (2026-11-22)
==========================================================================

Base: docs/gate0_research.md e i file di docs/gate0/. Le tue decisioni gia'
prese valgono e non si richiedono: "decisione b", Q1-Q10 "tutte raccomandate",
"a: approvo (Recommended)" per la Roadmap v2.3, "a: tutte raccomandate
(Recommended)" per N1-N7. Qui solo cio' che e' tuo e non e' ancora deciso.

IN BREVE, COSA HA TROVATO IL GATE 0 (nessuna domanda qui)
- Le quattro fonti dovute prima del Gate 2 di P1 sono trovate e fissate
  (URL, data, sha256 in sources_r0566.md): USB 2.0 capitoli 9 e 11 letti;
  la pagina tastiera di HUT 1.7 ricontrollata, nessuna differenza sui 90 tasti
  della keymap; per l'intestazione PCI una fonte pubblica parziale (vedi D2);
  le condizioni di Intel per xHCI lette per intero.
- Le condizioni di Intel (N6 a): sono un accordo facoltativo fra chi lo firma
  (una licenza reciproca e gratuita sui brevetti). Non obbligano a nulla chi
  non firma e non condizionano la lettura della specifica ne' la scrittura di
  un driver. Quindi non vincolano nulla e, come hai deciso con N6 a, non te le
  porto come domanda. Resta un fatto, scritto nel registro della fonte: senza
  firma non si riceve quella licenza sui brevetti; e' la stessa posizione di
  chiunque implementi uno standard pubblicato senza firmare, e non chiede
  nessuna azione.
- Il firmware del Pico si ricostruisce identico byte per byte, se si fissa la
  data di compilazione: con la data del 18 novembre esce esattamente il file
  che hai sul Pico (d9753901...). Lo spostamento quindi si prova con l'hash,
  e il Pico non va riprogrammato. Probabilmente e' anche la causa di
  R-DM-FWHASH (la data incisa nel firmware).
- Per il capitolo 11: le transazioni "split" le fa il controller xHCI da solo;
  a noi tocca il driver dell'hub e qualche campo da compilare. Serve per P3,
  non cambia nulla adesso.

---------------------------------------------------------------------------
D1 - Dove vanno esattamente i moduli (struttura del repository, tua per il
     Manifesto 6.3; Q9 a ha deciso lo spostamento, la Roadmap diceva "per
     esempio src/hal/usbhid/").
  a) I dieci moduli e i loro dieci header in src/hal/usbhid/ (come
     src/hal/rpi4/ tiene i suoi header accanto ai sorgenti); i quattro test
     esistenti in tests/hal/usbhid/ (una cartella nuova). Nel Pico resta solo
     main.c (il codice TinyUSB) con tusb_config.h.
  b) Come (a), ma i test in tests/machine/, accanto al test del bridge
     (test_input_bridge.c), senza cartelle nuove sotto tests/.
  c) Gli header in include/aminds/ invece che in src/hal/usbhid/.
  Raccomandata: (a). Gli header fuori da include/aminds/ restano invisibili al
  codice della macchina, che non deve vederli (ADR-0008); i test devono
  sopravvivere al Pico, che dopo il rollback verra' tolto (N3 a), e tests/
  machine/ ha un nome che non dice "HAL". (c) esporrebbe i moduli alla
  macchina ed e' sconsigliata.

D2 - Una fonte in piu' per l'intestazione di configurazione PCI.
  Oggi la conosciamo solo da Linux, U-Boot e Circle, che sul PCIe contano come
  un testimone solo (Q3 3d: "ipotesi confermata sulla scheda"). Ho trovato:
  la specifica xHCI 1.2c (gia' primaria) da' la disposizione dell'intestazione
  del VL805; e un datasheet pubblico di Intel (615212-003, sul sito di Intel)
  da' quella del ponte PCI (i numeri di bus, la finestra di memoria) e il
  significato dei bit di comando e dei BAR.
  a) Ammettere il datasheet Intel come prova secondaria di un fornitore, solo
     per la posizione dei campi standard dell'intestazione PCI; Q3 3d resta
     com'e' (tutto confermato sulla scheda prima di costruirci sopra).
  b) Non ammetterlo; restano Linux/U-Boot/Circle e la specifica xHCI.
  Raccomandata: (a). E' indipendente da Linux (altro autore, altro
  dispositivo), quindi diventano due testimoni invece di uno; non cambia
  nessuna regola e la scheda decide comunque. Rischio basso: per ogni campo
  si usa solo cio' che e' standard e che anche un'altra fonte nomina.

---------------------------------------------------------------------------
Per rispondere: "R0566: D1 a; D2 a" (o le lettere che preferisci).
Dopo le tue risposte: il Gate 1 (bozze di ADR-0034 A2 e di ADR-0088, la
specifica dello spostamento), poi il Gate 2 cieco su Opus. Nessun codice prima
della tua ratifica. Nessuna seduta sulla scheda per questa release.
