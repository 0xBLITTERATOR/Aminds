R0570 Gate 3 - HIS ANSWERS TO GATE 3'S FINDINGS (2026-11-24)

Source: the coordinating session's relay of the questions exactly as shown to him in the session's
question dialog (AskUserQuestion), and his selections, verbatim as relayed. The findings they answer:
docs/gate3_record.md sections 9 (12.9), 11 (V2) and 10 (the verify's two stops).

----------------------------------------------------------------------------------------------------
QUESTION 1 (12.9; R-XD-HOTLOOP)
  Question (verbatim):
    "R0570, 12.9. Il testo ratificato chiede di costruire anche un'immagine per la scheda con DF1-DF3 accesi, per misurarne il costo. Non compila: main.c controlla la dimensione esatta della macchina, che con i tre drive cresce di circa 38 KB, e il testo vieta di toccare main.c in R0570. Cosa facciamo?"
  Options (verbatim):
    "b: spostarlo a P3 (Recommended)" - "La misura sulla scheda va in P3, che deve comunque toccare main.c per accendere i drive nell'immagine di serie. R0570 resta solo sul PC, come previsto, e non tocca main.c. Costo: il costo dei drive sulla scheda resta sconosciuto fino a P3."
    "a: correzione datata ora" - "In R0570 si ammettono in main.c le due dimensioni con i drive accesi, sotto l'opzione, e si costruisce l'immagine di prova. Costo: si allarga l'ambito ratificato (main.c e due controlli), e l'immagine per ora non serve a nessuna seduta."
  HIS ANSWER: "b: spostarlo a P3 (Recommended)"

----------------------------------------------------------------------------------------------------
QUESTION 2 (V2; R-XD-HASHEXT)
  Question (verbatim):
    "R0570, V2. Il testo dice che un campo (am_bus_t.ext) va nell'hash, ma è un indirizzo di memoria: metterlo nell'hash renderebbe l'hash diverso a ogni esecuzione e romperebbe il determinismo. Si mettono invece nell'hash i drive collegati, per contenuto. Approvi questa correzione?"
  Options (verbatim):
    "a: approvo la correzione (Recommended)" - "Il campo viene escluso per nome, con il motivo scritto, e i drive collegati entrano nell'hash per contenuto, come già dice la lista operativa D7.2. Correzione datata di D7.3 e della specifica 8.4."
    "b: no, ne parliamo" - "Mi dici cosa non ti convince."
  HIS ANSWER: "a: approvo la correzione (Recommended)"

----------------------------------------------------------------------------------------------------
QUESTION 3 (the verify's rule)
  Question (verbatim):
    "R0570, verifica. La tua regola dice di fermarsi se la verifica fallisce due volte per motivi non di temporizzazione. È fallita due volte prima di passare, ma per due cause diverse: un controllo di una release già congelata, e un errore di scrittura in un comando della sessione. Le ha corrette tutte e due ed è passata alla terza (34.923 PASS, 0 FAIL). Va bene così?"
  Options (verbatim):
    "a: sì, va bene (Recommended)" - "Le due cause erano diverse e nessuna si è ripetuta. Lo registro come lettura della regola: \"due volte\" vuol dire due volte per la stessa causa."
    "b: no, la regola è stretta" - "Per il futuro, al secondo fallimento per qualunque causa ci si ferma e si chiede. Per R0570 la verifica passata resta valida."
  HIS ANSWER: "a: sì, va bene (Recommended)"

----------------------------------------------------------------------------------------------------
WHAT FOLLOWS FROM THEM (applied 2026-11-24, documents only; no src/, include/, tools/, tests/ or CMakeLists.txt change)
  1 (b): spec 12.9 and ADR-0091 D3.4's board-build sentence become an OBLIGATION OF P3, dated corrections in the spec, the ADR, the
         Release Document's acceptance list, the state file's P3 row; R-XD-HOTLOOP's owner is P3. R0570 does not touch main.c.
  2 (a): ADR-0091 D7.3 and spec 8.4 corrected: am_bus_t.ext is excluded from the hash by name (a host pointer), the wired units
         hashed by content per D7.2. R-XD-HASHEXT CLOSED by his answer. The code already does this (src/machine/am_machine.c:1434,
         the HASH-EXCLUSIONS table; the units hashed at the end of group 5).
  3 (a): the verify's rule is read as "twice for the same cause": the third attempt's PASS (34,923 [PASS], 0 [FAIL]) stands as the
         verdict. Recorded as his reading of the rule for this release.
