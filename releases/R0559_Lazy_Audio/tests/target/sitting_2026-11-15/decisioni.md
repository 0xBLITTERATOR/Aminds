# Le decisioni dopo la visita del 2026-11-15 (R0559 Q3 b: "decidi tu cosa viene dopo")

## Le domande, come scritte dalla sessione

**Q1 - R0559 e R0562 A in `main`?**
- **a)** Prima capisco t=10 sul PC, senza scheda, poi ti chiedo il congelamento. **Consiglio questa.** Se la causa è nel codice di R0559, la correzione va dentro R0559 prima di renderla l'immagine di serie, non dopo.
- **b)** Congelo subito tutte e due. La nuova immagine di serie è molto migliore (1 finestra fuori invece di 17), e t=10 diventa una riga di registro.
- **c)** Congelo solo R0559.

**Q2 - B, cioè la pulizia spostata sul core 2.** La regola che hai ratificato dice «B resta», perché 2.083 è sopra 2.000. Ma il numero viene dal ripiego «solo pulizia», quindi decidi tu.
- **a)** Si va avanti: revisione 2, nuova revisione al Gate 2 e una seduta.
- **b)** B si parcheggia come riga di registro e si riapre solo se dopo t=10 il core 0 ha ancora bisogno di margine. **Consiglio questa.** Il guadagno è appena sopra la soglia, B costa un cambio di architettura con dieci rilievi bloccanti da chiudere, e i ritardi che restano sono picchi di una riga, non la media.
- **c)** B si ritira.

**Q3 - R0561, il CIA pigro.** Il suo Gate 3 sta ancora girando e vale circa 0,5-1,6 mila cicli a riga, sulla media.
- **a)** L'immagine (3) va alla prossima visita.
- **b)** R0561 resta pronta e non unita finché t=10 non è capito. **Consiglio questa.**
- **c)** R0561 si ferma.

## Le sue risposte (2026-11-15, come ricevute)

> Q1 a; Q2 b; Q3 b

- **Q1 a:** nessun congelamento ora. t=10 si capisce sul PC (ricerca `research-t10`, già avviata); poi la sessione gli chiede il congelamento di R0559 e R0562 A, con la correzione dentro R0559 se la causa è lì.
- **Q2 b:** B è parcheggiata come riga di registro (**R-CLEAN-CORE2**: la pulizia misura 2.083 cicli a riga con il ripiego «solo pulizia»; il testo di B, revisione 1, e il suo Gate 2 bloccato restano sul ramo `r0562-gate0`). Si riapre solo se dopo t=10 il core 0 ha ancora bisogno di margine.
- **Q3 b:** R0561 resta pronta (`r0561-gate3`, `b492e026`) e non unita finché t=10 non è capito; nessuna immagine (3).
