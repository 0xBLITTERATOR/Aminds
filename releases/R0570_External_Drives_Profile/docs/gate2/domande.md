R0570 - Gate 2, tentativo 1 (BLOCCATO): una domanda per Francesco (2026-11-24)

D-PBON - Quando il timer A del CIA-B muove da solo la linea di selezione di DF3 (PB6 = SEL3*, con il bit PBON di CRA acceso), come lo tratta la macchina?

Il contesto in breve. Con DF3 collegato (la tua R6 a, "fino a tre"), la linea che seleziona DF3 può essere mossa non solo da una scrittura del programma, ma anche dal timer A del CIA-B, se il programma accende PBON (AHRM node0135, node0146). Oggi la macchina non lo vede: per DF0 non serviva (ADR-0061, riga P7 "irrilevante"). La revisione cieca ha bloccato la bozza perché la strada citata non esisteva. Le due strade, entrambe scritte per intero in ADR-0091 D4.6 e nella spec 5.5:

a) Il "guardiano" di PB6.
   Ogni scrittura di CRA o TAHI del CIA-B con DF3 collegato diventa un evento per i drive; mentre PBON è acceso, il bus controlla PB6 a ogni periodo E (ogni 5 colour clock) e, se è cambiato, avvisa i drive. Ogni fronte di SEL3* fatto dal timer accende o spegne il motore di DF3 come sull'hardware.
   Perché: fedele all'hardware per qualunque software.
   Costo: un percorso nuovo nel ciclo più caldo del bus (zero senza DF3; zero con DF3 e PBON spento; un controllo in più ogni 5 colour clock con PBON acceso), più codice, più test, un controllo di struttura esteso, e un obbligo di progetto con R0561 (il CIA "pigro", in attesa): chi arriva secondo deve rendere esatta la lettura.

b) Una convenzione dichiarata, con un contatore che fa da allarme.
   Un fronte di SEL3* fatto dal solo timer non è un evento: il motore di DF3 si accende o spegne solo alle scritture del programma (come oggi per DF0); quando DF3 gira, il suo lavoro legge SEL3* dal vivo, quindi i dati scorrono comunque. Il bus conta le scritture di CRA del CIA-B con PBON acceso mentre DF3 è collegato; se il contatore non è zero in una tua prova, o una fonte mostra un software che lo fa, scatta la riga di registro R-XD-PBON e si progetta la strada (a).
   Perché: costo zero nel ciclo caldo; meno codice; nessun legame con R0561.
   Costo: è una convenzione, non l'hardware: un software che accendesse il motore di DF3 con il timer vedrebbe una differenza; la vedremmo solo dal contatore.

Cosa ho misurato prima di scegliere (sul PC, la macchina nuova, Kickstart 1.3; docs/gate2/response_1.md, B-1):
- in Workbench 1.3 (6.000 field), State of the Art (12.800), Capricorn One (12.000) ed Eon A (6.000) nessuna scrittura di CRA o CRB, su nessuno dei due CIA, accende PBON; l'avvio di Kickstart fino al Workbench non scrive mai CRA del CIA-B;
- limiti: solo i percorsi che queste prove eseguono (senza input, solo DF0); la ricerca nei byte del ROM non basta a dimostrarlo per tutto il ROM; i giochi di R0565 non sono stati provati (due di essi, Double Dragon e Shinobi, accendono PBON ma sul CIA-A, la porta parallela, non su SEL3*).

Raccomandazione: b) (Recommended). Perché: nessun percorso eseguito, né di Kickstart né dei tre titoli né di Eon, accende PBON sul CIA-B; (b) non tocca il ciclo caldo, dove la regola L su Spooky Town ha 2.615 us di margine e dove piccoli cambi hanno già spostato la regola L (R0559, R0563, R0565); il contatore rende visibile il caso se mai capita, e (a) resta pronta, già progettata.

a) il guardiano di PB6
b) la convenzione con il contatore (Recommended)
