# R0555 — La domanda sul perimetro (2026-11-08)

**La misura che decide (F1):** nessun titolo legge CLXDAT, il registro delle collisioni. Zero letture su *Spooky Town* (18.500 campi), *State of the Art*, *Capricorn One* e *Workbench 1.3*. È l'unica cosa che la macchina riprende da Denise.

**Quindi, con la tua idea "per frame" (F2):** core 0 non aspetterebbe mai Denise a ogni riga, ma solo a fine campo. Il modello costruito sulla seduta di oggi dice che il caso peggiore di *Spooky Town* scenderebbe dal 105,9 % al 95,4 % della riga: tutte le 70 finestre sotto il 100 %, contro le 19 sopra di oggi. Denise resterebbe indietro al massimo di circa 50 righe, e la coda ne tiene 256.

**Cosa cambia (F3):**
- Cambia **quando** i bit delle collisioni entrano nello stato della macchina. Immagini, suono e Oracolo restano identici.
- Va emendato il Manifesto v2.1 (§17.3 con l'Erratum E1: "Denise una riga indietro", i bit alla barriera successiva), insieme alle ADR 0066, 0068 e 0080.
- Va riformulata la prova "barriere uguali tra un core e i core".

**Q1 — La strada:**
- **(a)** Denise "per campo" come strada principale di R0555: emendamento al Manifesto e alle ADR, poi il prototipo, la revisione cieca, la tua ratifica e la seduta. **Consigliata.**
- **(b)** Non toccare il Manifesto: solo velocizzare Denise (opzioni del compilatore, SIMD, altri salti).
- **(c)** Prima (a), poi una seconda release per il margine (compilatore, SIMD).

**Q2 — Il margine:** l'obiettivo è il 95 % della riga nella finestra peggiore, per avere margine. Con la sola (a) siamo al 95,4 % stimato.
- **(a)** Teniamo l'obiettivo del 95 %: dopo (a) serve un secondo guadagno.
- **(b)** Basta stare sotto il 100 % in ogni finestra.
