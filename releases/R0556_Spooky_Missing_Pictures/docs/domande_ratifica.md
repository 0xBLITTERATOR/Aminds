# R0556: le domande a Francesco per la ratifica

**Modello in uso per questo documento: Opus 5.5** (deviazione registrata dalla regola 14; la regola di base è Sonnet).

Le due correzioni del Frozen Reference partono solo con le tue risposte. Il Gate 2 indipendente (Opus, alla cieca) ha dato **"passa con condizioni"**, e le condizioni sono applicate nella revisione 2 delle bozze.
- Il problema B1 (avevo descritto la prova su C-BL21 come più solida del vero) te l'ho detto, e tu hai riconfermato: *"C-BL21:Confermo; BPU = 7: Confermo"*.
- Il problema B2 è la "lettura del §2.3.1": come la correzione rispetta la regola del Manifesto sulle modifiche alla Reference. È la domanda R1 e la domanda R2 qui sotto.

Le bozze sono `docs/adr_0036_a4.md` e `docs/adr_0037_a2_0026_a2.md`.

## R1. Le linee del blitter (C-BL21): il testo della regola e la sua base

**La regola, scritta da me** (le tue parole hanno accettato la base, non un testo):
- in modalità linea, dopo **ogni** punto il puntatore D prende il valore del puntatore C, anche quando il punto non viene scritto;
- quindi il primo punto va all'indirizzo D caricato, e i successivi dove C li porta;
- alla fine del blit, D contiene l'ultimo valore di C.

**La base, detta esattamente.** Il Manifesto (§2.3.1) permette di cambiare la Reference solo per correggere un comportamento che le fonti ufficiali mostrano sbagliato. Qui le fonti ufficiali tacciono: il manuale dice di mettere C e D uguali, e non dice cosa succede se sono diversi. Quindi correggiamo una regola che il manuale lascia aperta, sulla base dell'intenzione del programma più un'ipotesi da emulatori, senza nessuna osservazione su hardware vero. È una base più debole di R0549 e di R0551.

**Tempi del blitter:** invariati per costruzione. Nessuna decisione sugli slot legge il puntatore D.

- **(a) Ratifico la regola così scritta, su questa base.** È la mia proposta: senza la regola mancano quattro scene di *Spooky Town*, e i tre titoli non cambiano. Resta aperto un punto: se il primo punto viene davvero scritto lo deciderebbe solo una prova su hardware vero.
- **(b) Non ratifico:** la Reference resta com'è per le linee.

## R2. BPU = 7 (CC-14 e C-DN3): il testo della regola e la sua base

**La regola, scritta da me.** Con BPU = 7 in bassa risoluzione:
- Agnus legge 4 piani: i piani 5 e 6 non usano slot, e i loro puntatori restano fermi;
- Denise ne mostra 6, prendendo i piani 5 e 6 dai registri BPL5DAT e BPL6DAT (l'ultimo valore scritto, da chiunque);
- HAM, EHB e doppio playfield seguono le regole già ratificate per 6 piani;
- in alta risoluzione resta tutto come oggi (niente).

**Restano ipotesi dichiarate**, ognuna con il suo criterio per riaprire la decisione: OCS uguale a ECS, il caso HAM, il doppio playfield, le collisioni, i cambi a metà riga.

**La base:** una foto di un A500 vero (con Agnus ECS, caso EHB), più gli emulatori e l'intenzione della demo. Per il caso EHB è simile a R0551; per il caso HAM, quello di *Spooky Town*, è più debole.

- **(a) Ratifico la regola così scritta, su questa base.** È la mia proposta.
- **(b) Non ratifico.**

## R3. Le istruzioni che diventano inutili nel codice del blitter

Con la nuova regola, tre righe che spostano D diventano inutili: D viene comunque sovrascritto alla fine del punto.
- **(a) Le lascio, con un commento che lo spiega.** È la mia proposta: è il cambio più piccolo nella Reference e nella macchina, e il comportamento è identico.
- **(b) Le tolgo** in tutti e due gli alberi: il codice è più pulito, ma il cambio è più grande.

## R4. Una sola patch della Reference per tutta R0556

- **(a) Una sola patch** con le due correzioni (la procedura della Reference dice "una nuova patch"), e un solo tag, `frozen-reference-r0556`. È la mia proposta.
- **(b) Due patch e due tag**, una per famiglia.

## R5. I modelli per i Gate successivi

- **(a)** Gate 3 su Opus, con la regola di correzione della Reference e le prove scritte prima; Gate 4 e 5 sulla sessione in uso, oggi Opus 5.5. È la mia proposta, come R0551.
- **(b)** Gate 3, 4 e 5 su Sonnet, come dice la regola di base.

## R6. La seduta sulla scheda (al Gate 4): una visita

| kernel | nome log | esito da verificare |
|---|---|---|
| `kernel8-r0556-f-spooky.img` | `r0556_f_spooky.log` | i tuoi occhi: le tre scene HAM (t≈100-110, 155-165, 200-210) e le quattro scene a linee (t≈121-127, 136-150, 252-264, 283-296), confrontate con le tue immagini; **le tue orecchie dentro le scene HAM** (lì il suono cambia per forza, perché cambiano i tempi della memoria) |
| `kernel8-r0556-f-sota.img`, `-f-capricorn.img`, `-f-wb13.img` | `r0556_f_<titolo>.log` | immagine e suono come al solito |
| `kernel8-r0556-h-capricorn.img`, `-h-wb13.img` | `r0556_h_<titolo>.log` | l'Oracle della scheda contro l'host: `PASS` |

Le immagini sono 6 kernel, un avvio a freddo per riga.
- **(a) Sì, così.**
- **(b)** Cambiala: dimmi come.

## Che cosa succede dopo le tue risposte

1. Gate 3: la patch della Reference, la stessa regola nella macchina, le prove (scritte prima) e i casi che fanno fallire le versioni sbagliate.
2. Gate 4 sull'host: i tre titoli rigenerati con la Reference corretta devono restare uguali agli originali bit per bit, più l'Oracle su *Spooky Town*.
3. La seduta.

**Un legame con R0555:** R0556 cambia il lavoro di Denise su *Spooky Town*. Le misure di velocità di R0555 su quel titolo si rifanno quindi sul codice unito.

**Se non rispondi** non succede niente: la Reference resta com'è.
