R0563 - Domande per Francesco sull'addendum D-A3.8 (ADR-0023 A3), revisione 2
=============================================================================

Data: 2026-11-21. Testo dell'addendum: adr0023_a3_addendum_d_a3_8.md (revisione 2, dopo la revisione cieca del Gate 2:
gate2_d_a3_8_blind_review_1.md; le risposte punto per punto: gate2_response_d_a3_8.md).

In breve. L'avvio di ricerca x1 (V2a: A3 con derive_ipl scritta come in main) ha CONFERMATO: la regola L tiene in tutte le 76 finestre
(t = 10 -2.545 us, t = 120 -4.388 us; con A3 com'era: -39.498 e -10.525; la serie: -2.258 e -2.860). Le tue parole: "nessun
rallentamento né crepitio". Sul PC la macchina e' identica ad A3. Quello che NON sappiamo e' perche' il processore della scheda sia piu'
lento con l'altra forma della funzione: e' una lettura su un avvio, come per F1 di R0559. A t = 120 restano 612 us di margine (la serie
ne ha 2.140): ne tengo conto nel registro (R-IPL-STAMPS).

Q1. Ratifichi D-A3.8 (revisione 2)?
    (a) Si'. Nella macchina nuova derive_ipl resta il testo di main: la derivazione a 14 bit scritta due volte e dichiarata (§7.2),
        tenuta uguale da check_ipl_text.sh; il controllo strutturale entra in verify. Il codice della release e' quello di x1, istruzione
        per istruzione; cambiano solo i commenti. Al Gate 3 e al congelamento ricostruisco l'immagine con il nome di x1 e deve essere
        identica byte per byte a quella che hai avviato (3eb38e99...): se lo e', non serve un altro avvio per la regola L. Se prima
        dell'unione cambia il codice di main, la regola L va riletta sulla scheda. (Raccomandata: e' l'unica strada provata che rispetta
        la regola L senza aspettare altro lavoro.)
    (b) No: A3 resta com'e'. Allora o accetti le letture di A3 (t = 10 e t = 120 fuori dalla regola L) per la correzione di Eon, oppure
        R0563 resta ferma finche' il core 0 non ha margine (R-CLEAN-CORE2, R0561).

Q2. Il controllo strutturale in verify: contro che cosa?
    (a) Contro l'immagine di serie ricostruita da un commit FISSATO nello script (821139e1), con lo sha256 dell'immagine che hai avviato
        (357b3311...) verificato a ogni esecuzione. Il riferimento si sposta solo con un commit che porta una lettura della regola L su
        Spooky Town fatta sulla scheda. (Raccomandata: il riferimento sono i byte che hai provato tu, non una loro impronta.)
    (b) Contro un'impronta fissata nel repository (lo sha256 della sequenza mascherata e dei salti interni), spostata con la stessa
        regola. Piu' veloce (una compilazione in meno), ma l'impronta e' un derivato e non si confronta con l'immagine avviata.

Q3. Le righe dell'Oracolo sulla scheda degli avvii 5, 6 e 7 (State of the Art, Capricorn One, Workbench 1.3: tutte PASS; la 5 e la 7 prima
    che la linea UART si guastasse, con il criterio gia' raggiunto) sono state fatte
    con il codice di A3 (baa3af27), cioe' con il vecchio derive_ipl. Valgono ancora per la release?
    (a) Si', valgono. Sul PC l'uscita della macchina nuova e' identica a quella di A3 su tutti e cinque i titoli (lo stesso flusso di
        barriera, l'Oracolo a epsilon = 0). Il cambio e' un testo C con lo stesso significato: cambia solo come il compilatore dispone il
        codice. E il testo di derive_ipl che torna e' quello di main, gia' passato sulla scheda in ogni release fino a R0564. L'Oracolo
        sulla scheda confronta l'uscita della scheda con quella del PC, che non e' cambiata. (Raccomandata, ma te lo dico chiaro: e' un
        argomento, non una misura sulla scheda del codice nuovo.)
    (b) No: una nuova riga H su un titolo (Workbench 1.3, il piu' corto: almeno 3.100 campi) con l'immagine H del codice della release.
        Costa un avvio e chiude la questione con una misura.

Domande della revisione 1 non piu' valide: la vecchia Q3 (se l'avvio confutava) e la vecchia Q4 (se era inconcludente). L'avvio ha
confermato, quindi non servono.

Risposte di Francesco, 2026-11-21, come ricevute (AskUserQuestion, sessione principale)
--------------------------------------------------------------------------------------
- Q1 (D-A3.8): "a: ratifico (Recommended)".
- Il controllo strutturale, se la forma cambia (la Q2 riformulata dalla sessione principale dopo la revisione cieca 2, condizione C-5:
  la domanda chiedeva che cosa fare quando la forma della funzione per colour clock cambia, non piu' contro che cosa confrontare):
  "b: avviso + riga Spooky (Recommended)". Cioe': il controllo NON blocca verify, riporta la differenza (PASS o DIFFERS); una release la
  cui immagine F legge DIFFERS mette una riga Spooky Town con la regola L nel suo piano di seduta, e il suo run sheet lo dice. Sostituisce
  il cablaggio bloccante della revisione 2 (punto 4, compreso 4(h)); il riferimento si sposta con un commit nel congelamento di una
  release, con la regola scritta nell'addendum (revisione 3, punto 4 (f)-(g)). Il riferimento resta l'immagine di serie ricostruita da
  821139e1 e verificata contro 357b3311... (come nella vecchia Q2 a).
- Q3 (le righe dell'Oracolo sulla scheda degli avvii 5, 6 e 7): "a: valgono (Recommended)". Contano per la release, registrate come un
  argomento, non come una misura sulla scheda del codice nuovo (addendum, revisione 3, punto 9).
Revisione 3 dell'addendum: adr0023_a3_addendum_d_a3_8.md (RATIFICATO 2026-11-21), scritta in docs/adr/0023-interrupt-backbone.md.
