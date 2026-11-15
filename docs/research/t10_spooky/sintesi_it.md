# Sintesi (t = 10 di Spooky Town con R0559)

- In circa 79 campi della finestra t = 10 (campi 314-392 sull'host) Spooky Town mette i quattro canali audio col periodo = 1.
- Con periodo 1 il contatore e' sempre 1: la scorciatoia pigra di R0559 non puo' saltare nessun colour clock (0 saltati, 227 valutati per riga, contro circa 3.000 valutati per campo nella musica normale).
- In quello stato R0559 fa il lavoro di prima PIU' un piccolo costo extra a ogni colour clock (chiamata di pagamento, test, e un secondo giro sui quattro canali per ricalcolare un orizzonte che vale sempre 0).
- Dalle misure S1 il costo extra e' circa 4.500 cicli per riga (circa 9.500 istruzioni), coerente con la `tmax` salita da 100.817 a 106.510.
- I campi in quello stato sono 79 sull'host; le righe in ritardo sulla scheda sono 75-77: stessa grandezza.
- L'host non lo vede: i tempi misurati non peggiorano (anzi sono un po' migliori); il costo si vede solo sulla scheda.
- Non e' un effetto di cache (istruzioni e IPC scendono insieme, i refill L2 non salgono).
- Proposta (non applicata): fermare il ciclo dell'orizzonte appena vale 0 (P1, stato identico su 2.500 campi) e, in un rilascio a parte, non ricalcolare l'orizzonte quando il periodo e' <= 1 (P2).
- Non stabilito: il costo esatto sulla scheda e chi scrive i registri audio 4 volte per riga.
