# t=10 su Spooky Town, secondo giro: sintesi

- **Il ritardo è del core 0.** A t=10 il core 0 non finisce i fotogrammi in tempo. Non è l'audio che arriva a raffiche: il buffer basso è una conseguenza del ritardo, non la causa.
- **Il costo sta nei circa 79 fotogrammi in cui la musica tiene i quattro canali a periodo 1.** Già con R0557 lì si è al limite (−1,35 ms). R0559 aggiunge circa il 2 %, abbastanza per arrivare a −28/−37 ms.
- **Non sono le istruzioni in più di R0559:** P1 le ha tolte e il ritardo non è sceso.
- **R0559 ha cambiato la forma del codice compilato.** Il compilatore ora spezza in due il ciclo dei quattro canali al canale 3. Così il codice dell'audio esiste in due copie (288 istruzioni contro 145), e a periodo 1 tutte e due girano a ogni ciclo di colore.
- **Ipotesi, non ancora provata:** è questa forma del codice a costare.
- **Proposta F1:** cambiare una riga in `aud_attach`. La condizione resta vera e falsa esattamente per gli stessi canali, da 0 a 3, che sono gli unici possibili. Il compilatore non spezza più il ciclo. Sul PC i digest sono identici su 2.500 fotogrammi.
- **Cosa decide se è la causa:** solo un avvio sulla scheda dell'immagine F1. La previsione è che t=10 torni vicino a −1,35 ms. Se resta vicino a −30 ms, l'ipotesi è sbagliata.
