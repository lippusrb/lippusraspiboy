# Editor delle mappe di Lippus Incursor

L'editor serve a disegnare le campagne di Incursor. Ogni file `limapXX.txt` è un gioco intero: titolo, testo iniziale e tutte le zone. I file stanno in `games/lippus_incursor/sd/GAMES/INCURSOR/`. È la stessa cartella da copiare sulla SD in `/GAMES/INCURSOR/`.

Si apre con Python 3, senza altri pacchetti:

```bash
python3 games/lippus_incursor/editor/incursor_map_editor.py
```

Dopo aver chiuso l'editor, rilancialo per vedere le modifiche all'interfaccia.

## Salvare e provare

Il dischetto verde in alto a destra è **Salva**. Scrive tutti i file `limapXX.txt` della cartella aperta. La stessa azione è nel menu **Archivio**.

Per vedere la mappa nel gioco, chiudi l'emulatore e rilancialo:

```bash
./play lippus_incursor
```

Il firmware non va riflashato. In basso compare il percorso in cui i file sono stati scritti.

## La finestra

A sinistra restano sempre due elenchi: le mappe e, sotto, le zone della mappa selezionata.

Il resto della finestra mostra o la mappa della zona (griglia 8×8) o l'editor di una stanza. **Torna alla mappa**, in alto nell'editor della stanza, riporta alla griglia.

In alto a destra del pannello della zona ci sono gli avvisi, per esempio una stanza chiave senza chiave o un boss senza il boss.

## Icone, menu e tasti

I comandi in alto sono icone. Passandoci sopra con il mouse compare il nome e la scorciatoia. Le stesse azioni sono nei menu **Archivio**, **Modifica** e **Zona**.

Su Mac il tasto è ⌘. Su Linux e Windows è Ctrl.

| Azione | Tasto |
|---|---|
| Salva | ⌘S |
| Annulla | ⌘Z |
| Ripeti | ⌘⇧Z |
| Apri cartella | ⌘O |
| Importa file | ⌘⇧O |
| Importa di serie | ⌘⇧I |
| Nuova mappa | ⌘N |
| Elimina mappa | ⌘⇧⌫ |
| Testo iniziale | ⌘⇧T |
| Nuova zona | ⌘⇧N |
| Elimina zona | ⌘⌫ |
| Sposta zona su / giù | ⌘↑ / ⌘↓ |

Da sinistra le icone sono: apri cartella, importa la campagna di serie, importa un file, nuova mappa, elimina mappa, testo iniziale, annulla, ripeti, nuova zona, elimina zona, sposta su, sposta giù. Il dischetto verde sta a destra, da solo.

**Importa di serie** ricarica la campagna originale. **Importa file** legge un altro testo di campagna. **Testo iniziale** è il testo che scorre all'avvio, in italiano e in inglese.

Annulla e ripeti valgono anche per le modifiche dentro una stanza. Mentre stai scrivendo in un campo di testo, ⌘Z resta l'annulla di quel campo.

## La mappa della zona

Ogni zona è una griglia 8×8. Una stanza occupa una casella.

- Clic al **centro** della casella: apre l'editor di quella stanza. Se la casella è vuota, la stanza viene creata. Una zona tiene 18 stanze normali e, in più, una sola nascosta. Se le normali sono già 18 e la nascosta non c'è, il clic crea la nascosta. Se ci sono già le 18 normali e la nascosta, la zona è piena.
- Clic sul **bordo** della casella: cambia la porta su quel lato. L'ordine è nessuna porta, chiusa, bloccata, aperta. La porta compare anche sulla stanza vicina.

I colori delle porte sono gli stessi del gioco: **oro** chiusa, **rosso** bloccata, **verde** aperta.

A destra si impostano nome della zona (al massimo 9 caratteri), seed, ponte, area e, con una stanza selezionata, il tipo: combattimento, partenza, chiave, boss, segreta, nascosta. La nascosta è la stanza del passaggio segreto: una per zona, senza porte, e non conta fra le 18 stanze normali. Con 18 stanze normali già in zona, il tipo non si può togliere finché non se ne elimina una. I disegni sotto sono punti di partenza, non la stanza finita: **Metti questo disegno** copia il disegno scelto dentro la stanza. **Elimina stanza** toglie la stanza dalla zona.

## Modificare una stanza

L'editor della stanza occupa tutta l'area a destra dell'elenco mappe. La stanza è 20 caselle per 14. Gli oggetti si vedono come nel gioco. Passandoci sopra, la descrizione compare nella riga in basso.

In alto, accanto al nome, c'è l'elenco delle uscite, per esempio `uscite: E chiusa · S chiusa`. Sulla mappa le uscite sono disegnate al loro posto, con la lettera del lato: **N**, **E**, **S**, **O**. Le porte non si dipingono qui: si cambiano dalla griglia 8×8, cliccando il bordo della stanza.

A destra si sceglie cosa fa il clic.

- **Casella vuota:** ci mette l'elemento selezionato. Per le caselle si può anche trascinare, e il tratto scrive solo sulle caselle vuote.
- **Casella già occupata:** il clic la seleziona, con il bordo bianco, e non la sostituisce. Tieni premuto e trascina per spostarla su una casella vuota.
- **Rimuovi**, in cima alla colonna: dopo averlo premuto, il clic cancella l'elemento sotto il mouse. Si capisce che è attivo perché il pulsante diventa più chiaro.

Canc o Backspace, fuori da un campo di testo, toglie l'elemento selezionato. Non cancella la stanza: per quello c'è **Elimina stanza**.

La casella **Solo questi, senza nemici a caso** decide il resto della stanza. Se è spenta, il gioco aggiunge da solo nemici e oggetti, come nelle mappe di serie. Se è accesa, in quella stanza compaiono solo le cose che hai messo tu, anche se l'elenco è vuoto.

**Valore** vale per gli oggetti raccolti. Su un medkit, 0 rimette tutta la salute.

## Caselle ed elementi

Le **caselle** sono il pavimento e i muri: muro, cassa fissa, barile, rotaia, griglia, sfiato, pedana, tubi, console e gli altri pezzi del disegno. I barili esplodono se colpiti. Il bordo dice il contenuto: nessuno, medkit (verde), scudo (azzurro), munizioni fusion (oro). La rotaia è la pressa che corre sul binario. La pedana serve ad allineare le casse.

Gli enigmi da montare con questi pezzi stanno in `ENIGMI.md`, nella stessa cartella di questo file. Le regole da dare ai giocatori stanno in `REGOLE.md`, una cartella sopra: lì non ci sono le soluzioni.

Gli **elementi** sono nemici, mine, la cassa da spingere e gli oggetti da raccogliere: medkit, scudo, munizioni, chiave, dati, armi. In più: il passaggio segreto, il pulsante, il passaggio fisso e il passaggio a tempo. Il passaggio segreto si mette su pavimento, su un barile, o sulla stessa casella di una cassa da spingere. Il pulsante si preme con X, stando sulla sua casella. Come montarli sta in `ENIGMI.md`.

In una stanza ci stanno al massimo 8 nemici, 1 boss, 4 mine, 3 casse da spingere e 6 oggetti raccolti.

## Le due casse

Il disegno della cassa è lo stesso. Si distinguono dal bordo:

- **Bordo azzurro**, tra le caselle: cassa fissa. È un muro, non si spinge.
- **Bordo oro**, tra gli elementi: cassa da spingere.

## Errori in basso

Se la mappa non torna, il riquadro in basso a destra lo dice. I casi più utili: una stanza di tipo chiave senza una chiave, o una stanza boss senza il boss, quando hai scelto **Solo questi, senza nemici a caso**.
