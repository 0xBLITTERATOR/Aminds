# R0574: il foglio di ratifica (corretto dal controllo, question_check_ratifica.txt, sezione 2)

```

R0574 (il mouse e il joystick USB): foglio di ratifica
======================================================

COSA RATIFICHI. Tre testi, nelle bozze finali:
- la specifica specs/usb_mouse_joystick.md, revisione 3;
- ADR-0090, Emendamento A4, bozza 3 (il Competition Pro mai interrogato; le regole del core 3 per il mouse e il joystick);
- ADR-0093, Emendamento A1, bozza 3 (il mouse e il joystick sul "filo virtuale" della tastiera, la coda in memoria tra core 3 e core 0).

In breve: il Pi legge il mouse USB e il joystick Competition Pro sul core 3, li trasforma negli stessi pacchetti che oggi manda il Pico (RP2040) e li passa al core 0 sul filo virtuale di R0573. Tutto dietro un'opzione di costruzione, spenta di serie. Qui c'e' solo testo, letto contro il sorgente: nulla e' stato costruito ne' provato, ne' sul PC ne' sulla scheda.

LE DECISIONI DENTRO I TESTI (ciascuna e' tua: la ratifichi o la cambi)

1. Il Competition Pro non viene mai interrogato, con UNA eccezione (A4-N1). E' la tua D1 a: il Pi non gli chiede mai il descrittore (la scheda che dice come leggere i suoi tasti), nemmeno al primo avvio, e usa quello salvato di 123 byte. Perche': quando glielo chiedevamo il joystick cambiava identita' 4 volte su 4; senza la richiesta e' rimasto stabile per 355 s (ma ricollegato, non a freddo). NON sappiamo PERCHE' cambi: la regola e' un rimedio a un'associazione, non a una causa. L'eccezione: il nome del joystick arriva al core 3 da una tabellina costruita dal core 0; se la tabellina manca (un difetto di costruzione) il Pi non ha un nome da consultare e gli chiede il descrittore come oggi; il lettore della seduta lo dice FAIL. L'alternativa e' scrivere il nome nel codice del core 3: duplica un dato che ha una sola fonte.

2. Se a freddo il joystick cambia identita' lo stesso, la release NON passa (A4-N2), anche se ricollegandolo poi funziona. Perche': la regola esiste proprio perche' il joystick funzioni al primo avvio di ogni accensione; un joystick morto li' e' peggio del Pico di oggi. Il prezzo della tua D2 a: se il joystick fallisce, anche il mouse aspetta la correzione. L'esito sarebbe una scoperta e la release dopo decide. Alternativa a tua scelta: "puo' servire un ricollegamento a freddo; P6 non congela il predefinito finche' non e' chiuso". La seduta controlla anche nel log che il joystick fosse davvero collegato prima di dare corrente (il suo primo collegamento deve cadere entro 2 secondi dal record dell'hub; in S2b furono 0,1 s): i 2 secondi sono una convenzione, non una misura; se il controllo non torna l'avvio e' INVALID, non un difetto.

3. Il mouse e' pilotato solo se accetta SET_PROTOCOL (il passaggio al formato "boot"); se risponde STALL (un rifiuto) non si riprova (A4-N6). Perche': e' quello che il codice fa gia' per ogni STALL e che R0573 fa per la tastiera, e la specifica HID non dice altro. Il prezzo: dietro l'hub un errore di trasmissione puo' comparire come STALL, quindi un solo guasto passeggero in quel punto puo' lasciare il mouse muto per tutta la sessione. Se la seduta lo mostra, una release correttiva puo' aggiungere un secondo tentativo, per il mouse e per la tastiera insieme.

4. Il codice del mouse e del joystick va nello stesso "recinto" della tastiera (A4-N3): le regole che il controllo automatico fa rispettare al core 3. Si allungano gli elenchi (le funzioni che il core 3 puo' chiamare; quelle autorizzate a metterlo in DEAD, lo stato di errore, da tre a otto), non cambia nessuna regola e non nasce un terzo recinto. Una frase di R0573 cambia due parole ("esattamente quattro" diventa "esattamente cinque" indirizzi di funzione). Perche' lo riteniamo una modifica di elenco: le unita' sono state lette per intero. Se la leggi come modifica di contratto, la release torna al Gate 1. Che l'immagine vera rispetti le regole lo controlla il Gate 3.

5. Il mouse manda i due segnali periodici, il joystick no (A1-N1, A1-N4). Il mouse ripete lo stato dei tasti ogni 8 ms e "sono qui" ogni secondo, come oggi dal Pico: 630 byte al secondo, contro circa 450 KB al secondo che il core 0 sa leggere. Un filo in memoria non perde byte, ma lo facciamo perche' i testi ratificati chiedono "gli stessi eventi" (A2.2 (3)). Il joystick manda solo i cambiamenti: i testi ratificati dicono "un dispositivo", ma il codice del Pico e A2.2 (3) dicono "puntatore"; seguiamo il codice. L'alternativa (a entrambi) costerebbe 625 byte al secondo in piu' e cambierebbe quello che il joystick fa oggi. Una release successiva potra' togliere i segnali del mouse, con un testo suo. Due nuove frasi del contratto dei pacchetti (confine congelato; W8) lo dicono.

6. Il punto in cui i pacchetti entrano nella coda cambia (A1-N2). Oggi (R0573) la funzione conta e, se perde un gruppo, riavvia lo stato della tastiera: con tre produttori un gruppo perso del mouse farebbe risultare premuti tutti i tasti della tastiera al rapporto successivo. Ora ritorna soltanto quanti pacchetti sono entrati e quanti scartati, e a contare e riavviare provvede la tastiera. E' l'unico cambio che tocca come la tastiera conta i pacchetti (le altre modifiche a R0573 sono gli elenchi e la condizione dei punti 3 e 4); tutto sotto l'opzione, senza l'opzione i file restano identici. La tastiera deve restare identica: lo proveremo rifacendo girare i test di R0573 sul PC. Se uno chiamasse quella funzione per nome, servirebbe un involucro nei test di R0574 (non una modifica ai test di R0573) e te lo riporto. Una frase nuova (W9) del contratto dei pacchetti dice chi manda i pacchetti di stato.

7. Un rapporto del mouse che non trova posto viene tenuto da parte, non scartato (A1-N3). La coda ha un posto d'attesa per un solo rapporto, riempito appena c'e' spazio. Perche': scartarlo poteva lasciare un tasto del mouse bloccato (una frase della prima bozza lo negava, ed era falsa). Il Gate 2 ha trovato un caso raro in cui il mouse sarebbe rimasto muto senza segnali: corretto nel testo; la prova sul PC e' prevista, non fatta. Il prezzo: mentre il mouse e' in attesa il dispositivo ricorda solo l'ultimo rapporto, quindi un clic intero (premuto e rilasciato) dentro quella pausa non arriva alla macchina; lo stesso vale per la tastiera di R0573. La pausa e' quella in cui il core 0 non svuota la coda (da 0,24 s in su; la regola L la segnala); ci aspettiamo che non accada mai.

8. Le convenzioni che i testi ereditano e che sono tue (A4-N4, A1-N5): la risoluzione del mouse (1000), da dove si conta la direzione del cappello, la soglia di un quarto di corsa e "i primi due tasti", le porte (mouse = J12, joystick = J11). Nessuna ha una fonte primaria; i testi lo dicono. Nulla di nuovo da deciderne.

9. Il prezzo della tua E1 a (A4-N5): e' pilotato solo il Competition Pro. Ogni altro joystick viene contato e i byte del suo descrittore vanno nel log (al massimo 256), ma non e' usato. Gli altri joystick arrivano in una release successiva, prima della fine della milestone (R-USB-OTHERPAD).

GIA' DECISO DA TE: D1 a, D2 a (con il prezzo del punto 2), E1 a (punto 9). Prezzi di D1 a: un clone con lo stesso codice ma un altro descrittore sarebbe letto male; il primo avvio a freddo senza richiesta e' provato solo nella seduta.

CHE COSA NON COPRE
- Joystick diversi dal Competition Pro (punto 9); un secondo mouse o joystick (non pilotati); mouse non "boot".
- Il Pico, la scelta dell'ingresso predefinito, l'avvio con l'immagine "hash" e la coppia USB + DF1-DF3: P6.
- Un core 3 che si blocca senza arrivare a DEAD: un tasto o una direzione tenuti premuti restano premuti nell'Amiga (rischio registrato).
- Perche' il Competition Pro cambia identita': non lo sappiamo.
- Le regole del core 3 e le istruzioni del codice sull'immagine vera: le legge il Gate 3.

CHE COSA CAMBIA
Cambiano solo testi. L'immagine di serie resta kernel8-r0569-shipped.img; le immagini con l'opzione spenta devono restare identiche byte per byte. Le immagini di R0574 nascono al Gate 3, dopo la tua ratifica e dopo il congelamento e l'unione di R0573.

IL GATE 2
Due revisioni alla cieca, entrambe PASSA CON MODIFICHE (la prima: sei correzioni, tra cui la frase falsa del punto 7; la seconda: il caso del mouse muto e un punto spezzato in due). Le correzioni sono applicate nelle bozze finali, ma NON c'e' stato un terzo Gate 2 su di esse.

DOPO LA RATIFICA
Gate 3 dopo il congelamento e l'unione di R0573 (ordine: R0572, R0573, R0574): il codice dietro l'opzione e le prove sul PC. Poi la seduta S3b: una visita, DUE AVVII, tuoi (io non collego ne' avvio niente), con il Competition Pro collegato PRIMA di dare corrente; prima il PC decide tutto cio' che puo'. Se una lettura del Gate 3 non da' quello che i testi dicono, torno da te.

LA DOMANDA

"Ratifichi R0574 (mouse e joystick USB): la specifica rev 3, ADR-0090 A4 e ADR-0093 A1?"

- "a: ratifico (Recommended)": "Gate 3 dopo il congelamento e l'unione di R0573: il codice dietro l'opzione, le prove sul PC, poi la seduta con due avvii. Se a freddo il joystick cambia identita' lo stesso, la release non passa e anche il mouse aspetta."
- "b: ratifico, ma cambio qualcosa": "Dimmi cosa. Correggo i testi come dici e te li ripresento prima di qualsiasi codice; se la modifica e' sostanziale (per esempio il punto 2 o il punto 4) vale come c."
- "c: non ratifico": "La release torna al Gate 1 sul punto che indichi (per esempio la regola del Competition Pro: tollerare un ricollegamento a freddo, o il nome scritto nel codice); poi un terzo Gate 2 alla cieca. Nessun codice viene scritto e R0574 resta ferma mentre le altre release proseguono."
```

## His answer (2026-11-26), verbatim

The question as put to him: "Ratifichi R0574 (mouse e joystick USB): la specifica rev 3, ADR-0090 A4 e ADR-0093 A1? Le decisioni principali: il Competition Pro mai interrogato, e se a freddo cambia identità lo stesso la release non passa; il mouse pilotato solo se accetta SET_PROTOCOL, senza riprovare; il mouse manda i segnali ogni 8 ms e ogni secondo come oggi, il joystick no; un rapporto del mouse senza posto tenuto da parte invece che scartato; solo il Competition Pro, gli altri joystick in una release successiva. Il foglio completo ti è arrivato come file."

The options as put to him:
- "a: ratifico (Recommended)": "Gate 3 dopo il congelamento e l'unione di R0573: il codice dietro l'opzione, le prove sul PC, poi la seduta con due avvii. Se a freddo il joystick cambia identità lo stesso, la release non passa e anche il mouse aspetta."
- "b: ratifico, ma cambio": "Dimmi cosa. Correggo i testi come dici e te li ripresento prima di qualsiasi codice; se la modifica è sostanziale (per esempio il punto 2 o il punto 4) vale come c."
- "c: non ratifico": "La release torna al Gate 1 sul punto che indichi (per esempio la regola del Competition Pro: tollerare un ricollegamento a freddo, o il nome scritto nel codice); poi un terzo Gate 2 alla cieca. Nessun codice viene scritto e R0574 resta ferma mentre le altre release proseguono."

His answer: **"a: ratifico (Recommended)"**.

The following are therefore RATIFIED on 2026-11-26 at head 808425db:
- spec `specs/usb_mouse_joystick.md` revision 3;
- ADR-0090 Amendment A4 draft 3;
- ADR-0093 Amendment A1 draft 3.

They are placed in `docs/adr/` at Gate 3. Gate 3 is cut from `main` after R0573's freeze-merge.
