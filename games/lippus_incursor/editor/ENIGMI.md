# Enigmi di Incursor

Questo file è per chi costruisce le mappe. Non va dato ai giocatori: le soluzioni stanno qui.

Un enigma è già risolto se, appena si entra nella stanza, la condizione è vera senza che il giocatore sposti nulla. In quel caso il premio parte da solo.

In una stanza ci stanno al massimo 3 casse da spingere, 16 barili, 2 rotaie, 4 mine, 8 nemici e 6 oggetti a terra. Il contenuto di un barile usa uno di quei 6 posti: se sono già tutti pieni, l'esplosione non lascia nulla.

## Tre casse sulle pedane

Il premio lo decide la mappa. In ogni stanza dove ci sono tre pedane `+` in fila e tre casse da spingere, allineare le casse fa scattare il bonus. Le casse spariscono e arriva il premio. Vale per qualunque tipo di stanza, partenza compresa. Il gioco non sceglie lui la stanza e non piazza lui le casse.

Il numero che conta per il tipo di premio è l'ordine della zona nel file, partendo da zero. La riga `deck` dell'editor è solo un'etichetta.

| Zona nel file | Premio |
|---|---|
| 1ª, 16ª, 31ª (indici 0, 15, 30) | l'arma della fascia: scatter, poi rail, poi minigun. Se l'arma c'è già, munizioni |
| le altre | un medkit: 15 punti sotto la 8ª zona, 35 fino alla 23ª, 70 dalla 24ª |
| dalla 17ª zona in poi | se le tre pedane e le tre casse stanno nella stanza di combattimento sul percorso del boss, la più lontana dalla partenza, il premio di quella stanza è 60 secondi di invulnerabilità, al posto del medkit o dell'arma |

Fasce delle armi, sempre per indice di zona: 0–14 scatter, 15–29 rail, da 30 minigun.

Come montarlo, con il blocco `actors` acceso:

1. Metti tre pedane `+` di fila, in orizzontale o in verticale. Una riga più lunga conta: le mete sono le prime tre di quella riga, letta da sinistra a destra o dall'alto in basso. Se ci sono più righe, vale la prima in orizzontale, riga per riga; se non c'è, la prima in verticale.
2. Metti tre casse da spingere, bordo oro.
3. Ogni meta vuole una cassa, non importa quale. Le pedane fuori da quelle tre fermano una cassa che ci scivola sopra, ma non sono mete.

È già risolto se le tre casse nascono già su quelle tre pedane. Senza tre pedane in fila, o senza tre casse, l'enigma non scatta.

## Barili

Quattro caselle, stesso sprite. In gioco sono identici. Nell'editor il bordo dice il contenuto.

| Casella | Bordo | All'esplosione |
|---|---|---|
| `B` | niente | solo l'esplosione |
| `H` | verde | medkit da 35 |
| `E` | azzurro | cella scudo da 25 |
| `M` | oro | 12 munizioni fusion, quelle dello scatter |

Il barile esplode se un colpo, la rail, un'altra esplosione o la pressa lo distruggono. Il contenuto lo decidi tu, casella per casella.

Un'esplosione ne accende un altro se i centri distano meno di 30 pixel. Una casella di distanza (anche in diagonale) basta. Due caselle in linea, no.

Combinazioni, da lasciare da fare:

- Catena di `B` che arriva a un `H`, `E` o `M` fuori dalla linea di tiro. Il primo barile si vede e si spara, l'ultimo no.
- `M` o `H` dietro una cassa da spingere. I colpi e le granate si fermano sulla cassa: va spostata prima di poter colpire il barile. Se la cassa non copre il tiro, non c'è niente da risolvere.
- Barile accanto a una mina, abbastanza vicino da prenderne l'esplosione. La mina non si spara: scatta se il giocatore le passa a meno di 18 pixel, se un nemico le arriva addosso, o se un'altra esplosione la prende. Non metterla sulla porta d'ingresso, se non vuoi che scoppi da sola all'arrivo.

## Griglie e esplosioni

La griglia `G` pulsa da sola, che ci sia o no un barile o una mina. Quando è accesa fa danno a chi ci sta sopra. Un barile o una mina vicini non la tengono spenta: servono solo se vuoi interromperla.

Un'esplosione da 30 danni in su spegne tutte le griglie della stanza per circa cinque secondi, poi ripartono. I barili (36) e una mina fatta scattare (30) ci riescono. La granata no: ne fa 18.

Per l'enigma del passaggio serve un tratto di griglia da attraversare e un barile, o una mina, che il giocatore possa far esplodere prima di passarci. Senza quell'esplosione la griglia continua a pulsare.

## La pressa

Ogni riga che contiene una `R` ha una pressa. Nasce sulla colonna 2 e corre in orizzontale per tutta la riga.

- Se incontra una cassa da spingere, inverte la marcia e non va oltre. Il lato opposto della rotaia resta libero.
- Se incontra un barile, lo fa esplodere, contenuto compreso.

Due enigmi, uno l'inverso dell'altro. Non vanno lasciati già nel verso giusto.

- La pressa va fermata: la cassa parte fuori dalla riga `R`, e il giocatore deve spingercela. Se nasce già sulla rotaia, la pressa è già bloccata.
- La pressa deve colpire un barile (per esempio per spegnere una griglia, o per aprire un barile fuori tiro): la cassa non deve già starle davanti, e il barile non deve stare sulla colonna 2, perché la pressa lo prende subito.

## Lo sfiato

Lo sfiato `V` sputa fiamma per due caselle, verso l'interno della stanza. Una cassa da spingere su quelle caselle taglia la fiamma da lì in poi.

L'enigma è arrivare a passare. La cassa parte fuori dal getto. Se nasce già sulla fiamma, il varco è già aperto.

I colpi non spengono lo sfiato. Solo la cassa lo tappa.

## Chiave e porta

La porta bloccata si scrive `l` da tutti e due i lati. Si apre con X solo se si ha una chiave, e la chiave si consuma.

Nella stanza di tipo chiave, con «Solo questi, senza nemici a caso» acceso, la chiave va messa come elemento `key`. Senza quell'elemento la stanza non ne ha una.

La porta non va lasciata `o` se il passaggio deve essere chiuso: aperta, l'enigma non esiste.

## Passaggio segreto

È un elemento, non una casella. In una stanza ce ne sta uno. La zona ha al massimo una stanza di tipo nascosta, oltre le 18 stanze normali: sta sulla griglia, ma senza porte. Il gioco non la collega al resto.

L'ingresso sta in un'altra stanza, coperto da una cassa da spingere oppure da un barile. In gioco si vede solo la copertura. Spostare la cassa, o far esplodere il barile, scopre il passaggio. Camminarci sopra porta nella stanza nascosta. Lì il passaggio di ritorno è scoperto e riporta sulla stessa casella da cui si è entrati. Appena arrivati non si riparte: bisogna uscire dalla casella e ripassarci.

La copertura già tolta non rinasce sopra il giocatore. Un barile esploso resta tolto anche dopo un salvataggio. La cassa, una volta usciti dalla stanza, non viene rimessa.

## Pulsante e passaggio

Sono un altro enigma, diversi dal passaggio segreto. In una stanza: un pulsante e un solo passaggio, fisso oppure a tempo.

Il pulsante si preme con X, stando sulla sua casella. Camminarci sopra non basta.

- Passaggio fisso: chiuso è un muro. Dopo la prima pressione resta aperto, anche uscendo dalla stanza e nei salvataggi.
- Passaggio a tempo: la pressione lo apre per 15 secondi, poi si richiude e il pulsante va ripremuto. Se allo scadere ci sei ancora sopra, o c'è una cassa, aspetta che la casella si liberi e poi si chiude. Uscendo dalla stanza si richiude. Il tempo non resta nel salvataggio.

## Combinazioni

Si possono incastrare. L'unica regola è che il primo gesto resti al giocatore.

- Tre pedane in fila e tre casse nella stessa stanza, casse lontane da quelle pedane.
- Passaggio segreto sotto una cassa o un barile, con il ritorno nella stanza nascosta.
- Pulsante e passaggio fisso, oppure pulsante e passaggio a tempo, per aprire un muro.
- Catena di barili vuoti fino a un barile salute, scudo o munizioni.
- Cassa davanti al barile che serve, da spostare per avere il tiro.
- Barile vicino a una griglia da attraversare.
- Cassa da mettere sulla rotaia per tagliare la pressa, oppure da togliere per lasciarla arrivare al barile.
- Cassa da spingere nel getto dello sfiato.
- Chiave in una stanza, porta `l` più avanti, non già aperta.
- Mina che, fatta scattare, accende una catena o spegne una griglia. Non sulla soglia.
