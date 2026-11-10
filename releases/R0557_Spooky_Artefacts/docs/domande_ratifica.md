# R0557: le domande a Francesco per la ratifica

**Modello in uso: Sonnet 5.5** (la regola di base; Gate 0 e Gate 1 non trovano architettura nuova).

Hai già risposto alle tre domande del Gate 0: *"R0557: Q1 a, Q2 a, Q3 a"* (linea 25 sulle prove della demo e dei due emulatori; goldens rifatti solo dopo che il Gate 3 spiega ogni differenza; solo PAL). Ora serve la ratifica del **testo** della regola. Le bozze sono `docs/adr_0028_a1.md` (l'emendamento A1 di ADR-0028) e `specs/test_sprite_control_line.md` (la prova nuova). Il Gate 2 alla cieca, a parte, le leggerà prima.

**La regola, scritta da me.** Il primo controllo del campo dei canali sprite (la coppia POS/CTL) non viene più letto alla **riga 1** ma alla **riga 25** (PAL). Nelle righe 1-24 i canali sprite non fanno nulla: non leggono, non avanzano i puntatori, non prendono slot. Il resto della macchina degli sprite resta com'è. La base è quella che hai accettato (Q1 a): è **ipotesi, non prova primaria**; il manuale tace sulla riga. Cosa la riapre: una dichiarazione primaria, o una prova su un Amiga vero (un programma che carica i puntatori a riga N e dice quale intestazione ha usato il canale).

## S1. Il testo della regola

- **(a) Ratifico la regola così scritta.** È la mia proposta: sono due righe di codice (una costante e un `return` in `spr_tick`) in tutti e due gli alberi; senza di essa i fondali dei crediti e delle colonne di *Spooky Town* restano rotti.
- **(b) Non ratifico:** la Reference e la macchina restano come sono.

## S2. L'angolo DMACON: lo sprite DMA spento nelle righe 1-24 e acceso dopo

Caso raro: un programma tiene spento il DMA degli sprite alla riga 25 e lo accende più tardi nello stesso campo.
- **(a) Il canale resta congelato e legge la coppia al primo slot, a riga ≥ 25, in cui il DMA è acceso.** È la mia proposta: è la regola che la macchina ha già per un DMA spento alla riga 1 (C-17); è il cambio più piccolo. Differisce dai due emulatori, che in quel caso perdono la coppia per quel campo. Nessun titolo del set d'accettazione e nemmeno *Spooky Town* ci passano (lo verifica il Gate 3).
- **(b) Come i due emulatori:** se il DMA è spento alla riga 25, la coppia di quel campo è persa. Cambio più grande, e una regola in più senza fonte primaria.

## S3. NTSC

Hai detto solo PAL. La macchina ha anche una modalità NTSC.
- **(a) NTSC resta com'è oggi (coppia alla riga 1), con una nota nel codice e nella regola.** È la mia proposta: non rompe niente e dice onestamente che NTSC non è riconciliato.
- **(b) NTSC rifiuta**: un errore se lo sprite DMA gira in NTSC con la regola nuova. Più rigido, e può rompere prove esistenti.

## Che cosa ti ricordo (non è una domanda)

Hai scelto Q2 a: i goldens di *Workbench 1.3* e *State of the Art* si rifanno **solo dopo** che il Gate 3 ha spiegato perché *Workbench* cambia dal campo 530 e *State of the Art* dal campo 238 e ha controllato che le immagini nuove sono quelle giuste. Se non lo sono, torna da te. *Capricorn One* deve restare identica bit per bit.

## Che cosa succede dopo le tue risposte

1. Gate 2, alla cieca, sulla bozza (lo lancia il coordinatore; io non lo faccio).
2. Gate 3, dopo che R0555 è congelata e unita a `main`: la prova scritta prima (fallisce sull'albero com'è), la patch della Reference, la stessa regola nella macchina, i mutanti.
3. Gate 4 sull'host: *Capricorn One* identica; le due differenze spiegate; l'Oracle a ε = 0 con tutti e due gli alberi corretti; i fotogrammi di *Spooky Town*. La seduta sulla scheda è solo tua.

**Se non rispondi** non succede niente: la Reference resta com'è.
