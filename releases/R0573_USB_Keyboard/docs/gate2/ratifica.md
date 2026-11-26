# R0573: il foglio di ratifica (corretto dal controllo, question_check_ratifica.txt, sezione 4)

```

R0573 (la tastiera USB): foglio di ratifica
===========================================

COSA RATIFICHI. Quattro testi, nelle bozze finali dopo il Gate 2:
- la specifica specs/usb_keyboard.md, revisione 5;
- ADR-0093 (la tastiera virtuale sul core 3 e il "filo virtuale"), bozza 5;
- ADR-0090, Emendamento A3 (le regole del core 3 per la tastiera), bozza 5;
- ADR-0086, Emendamento A4 (il menu F12 e la tastiera: solo parole), bozza 4.

In breve: il Pi legge la tastiera USB sul core 3, la trasforma negli stessi pacchetti che oggi manda il Pico (RP2040) e li passa al core 0 in una coda in memoria (il "filo virtuale"); il core 0 li legge come oggi legge la porta seriale. Tutto dietro un'opzione di costruzione, spenta di serie. Nessun codice e' ancora scritto.

LE DECISIONI DENTRO I TESTI

1. Una sola eccezione alle regole del core 3. Il core 3 ha regole nuove (K1-K9) accanto a quelle gia' ratificate (U1-U12). Quelle di prima dicevano "niente memoria di sola lettura". Ora: "salvo una tabellina di 8 byte (k_modifiers), letta da una sola funzione (am_keymap_modifier)". Perche': i sei moduli della tastiera non si possono modificare e quella funzione la chiamano per nome. E' sicura perche' il codice non la scrive mai (verificato sul sorgente: un solo accesso, una lettura); NON perche' l'hardware lo impedisca. Il controllo sull'immagine vera lo fa il Gate 3. Se rifiuti: la release torna al Gate 1 e il core 0 costruisce anche questa tabella, a costo di tre eccezioni di costruzione per evitarne una (specifica KB-5.7).

2. SET_IDLE(0). Chiediamo alla tastiera di mandare un rapporto solo quando qualcosa cambia (di serie ne manda uno anche ogni 500 ms): meno traffico sull'hub. Se la tastiera rifiuta SET_IDLE la usiamo lo stesso e lo scriviamo nel log: la specifica USB HID non lo richiede all'host. Se invece rifiuta SET_PROTOCOL (il passaggio al formato "boot", che la specifica richiede ai dispositivi boot) NON la usiamo come tastiera: e' nel log, il resto continua. Il costo di SET_IDLE(0): un rapporto perso non verrebbe ripetuto entro 500 ms; lo leggiamo nella seduta.

3. Il filo virtuale. Coda di 512 byte, pacchetti da 5 byte: il core 3 scrive, il core 0 legge al massimo 16 byte per chiamata. Un gruppo di pacchetti entra intero o non entra. Se la coda si riempie, il core 3 smette di chiedere altri rapporti alla tastiera finche' c'e' posto: i tasti non si perdono in silenzio. Ultima risorsa: uno scarto contato; se il contatore e' sopra zero il lettore della seduta dice FAIL. Il lavoro del core 0 resta limitato (16 byte), ma il tempo di una lettura puo' variare: per questo la regola L (il margine di tempo della macchina) e' un criterio nella seduta, non un'informazione.

4. I due rinvii che hai scelto, ora scritti. D3 a: nessun avvio con l'immagine "hash" in R0573; l'Oracolo di scheda con la tastiera USB e' di P6; la regola R0568-4 non viene tolta (scritto in A3.3). D2 a: la coppia USB + drive DF1-DF3 la pianifica e la legge P6; R0573 legge la regola L sulla configurazione di serie senza DF1-DF3, con la tastiera (scritto in A4.5: e' l'unico punto che richiede il tuo si' esplicito a D2 a; se lo rifiuti, serve un avvio in piu' e un'immagine in piu'). A4.1-A4.3 dicono soltanto che il "produttore" della tastiera e' il core 3 invece del Pico.

5. Le regole del lettore sul log: quali controlli sono uguaglianze esatte, quali disuguaglianze, e quali valgono solo dopo almeno due secondi di quiete (altrimenti una tastiera sana darebbe FAIL). Il core 0 legge tutte le sue parole una volta all'inizio della riga di stato, prima di scrivere sulla seriale; in caso di DEAD (core 3 morto) lo scarico dei tasti avviene prima dell'ultima pubblicazione. Decidono il verdetto della seduta sulla scheda.

6. La spia del Caps Lock. E' l'unico meccanismo nuovo di trasferimento: una richiesta con un byte di dati dal Pi alla tastiera. La direzione di un suo passo e' una deduzione dichiarata nel testo; se e' sbagliata, al peggio una richiesta inutile e la spia resta spenta. Spia spenta = informazione, non un difetto.

7. Il caso peggiore. Un rapporto di tastiera produce al massimo 20 pacchetti = 100 byte (la prima bozza diceva 105: la derivazione e' nella specifica, KB-6.7). Il buffer di appoggio e' di 128 byte; se mai si superasse, il core 3 va in DEAD invece di scrivere oltre.

GIA' DECISO DA TE, NIENTE DA SCEGLIERE: solo tastiera (D1 a, mouse e joystick restano a P5); per la seduta un dischetto con la Shell (D4 a: il tuo, o una copia di Workbench 1.3 con la CLI aperta solo per la scheda, mai nel repository); ISO o ANSI e' una riga informativa (due tasti da premere), non una domanda.

CHE COSA NON COPRE
- Nessun avvio dell'immagine hash con la tastiera USB (P6). Mouse, joystick, Pico (P5, P6). La coppia USB + DF1-DF3 (P6).
- Tastiere senza protocollo boot e piu' tastiere insieme: fuori ambito.
- Un core 3 che si blocca senza arrivare a DEAD: i tasti premuti in quel momento restano premuti nell'Amiga (rischio registrato, R-USB-KBD-STALL).
- Le regole K1-K9 sull'immagine vera: le legge il Gate 3.

CHE COSA CAMBIA
Cambiano solo testi. L'immagine di serie resta kernel8-r0569-shipped.img; le immagini con l'opzione spenta devono restare identiche byte per byte. Le immagini di R0573 nascono al Gate 3, dopo la tua ratifica e dopo il congelamento e l'unione di R0572.

IL GATE 2 (tre revisioni alla cieca)
1. BLOCCATO (la chiamata a am_keymap_modifier; una citazione che non reggeva; 13 correzioni): applicato. 2. BLOCCATO (l'argomento di sicurezza dell'eccezione; una verifica che avrebbe dato FAIL a una tastiera sana): applicato. 3. PASSA CON MODIFICHE (letture a meta' riga; ordine delle operazioni in DEAD; tre note): applicato nelle bozze finali.

DOPO LA RATIFICA
Gate 3: il codice dietro l'opzione e le prove sul PC. Poi la seduta sulla scheda: due immagini, DUE AVVII, tuoi (io non collego ne' avvio niente); prima il PC decide tutto cio' che puo'. Se una lettura del Gate 3 non da' quello che i testi dicono, torno da te.

LA DOMANDA

"Ratifichi R0573 (la tastiera USB): la specifica rev 5, ADR-0093, ADR-0090 A3 e ADR-0086 A4?"

- "a: ratifico (Recommended)": "Gate 3 dopo il congelamento e l'unione di R0572: il codice dietro l'opzione, le prove sul PC, poi la seduta con due avvii."
- "b: ratifico, ma cambio qualcosa": "Dimmi cosa."
- "c: non ratifico": "La release torna al Gate 1 sul punto che indichi (se e' l'eccezione di k_modifiers: la tabella costruita dal core 0, con le tre eccezioni di costruzione di KB-5.7); poi un nuovo Gate 2 alla cieca. Nessun codice viene scritto e R0573 resta ferma mentre R0572 prosegue."
```

## His answer (2026-11-26), verbatim

The question as put to him: "Ratifichi R0573 (la tastiera USB): la specifica rev 5, ADR-0093, ADR-0090 A3 e ADR-0086 A4? Dentro: una sola eccezione alle regole del core 3 (la tabellina di 8 byte k_modifiers, mai scritta dal codice); SET_IDLE(0), tollerato se rifiutato, mentre un SET_PROTOCOL rifiutato esclude la tastiera; il filo virtuale (coda di 512 byte, al massimo 16 byte per chiamata del core 0); i tuoi rinvii D2 a e D3 a scritti in A4.5 e A3.3; la spia del Caps Lock; il caso peggiore di 100 byte."

The options as put to him:
- "a: ratifico (Recommended)": "Gate 3 dopo il congelamento e l'unione di R0572: il codice dietro l'opzione, le prove sul PC, poi la seduta con due avvii."
- "b: ratifico, ma cambio": "Dimmi cosa."
- "c: non ratifico": "La release torna al Gate 1 sul punto che indichi (se è l'eccezione di k_modifiers: la tabella costruita dal core 0, con le tre eccezioni di costruzione di KB-5.7); poi un nuovo Gate 2 alla cieca. Nessun codice viene scritto e R0573 resta ferma mentre R0572 prosegue."

He was also sent the full sheet above. His answer: **"a: ratifico (Recommended)"**.

The following are therefore RATIFIED on 2026-11-26 at head b3a35652:
- spec `specs/usb_keyboard.md` revision 5;
- ADR-0093 draft 5;
- ADR-0090 Amendment A3 draft 5;
- ADR-0086 Amendment A4 draft 4.

They are placed in `docs/adr/` at Gate 3. Gate 3 is cut from `main` after R0572's freeze-merge, because A4 is drafted against R0572's A3.
