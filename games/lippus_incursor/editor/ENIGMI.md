# Enigmi di Incursor

Questo file è per chi costruisce le mappe. Non va dato ai giocatori: le soluzioni stanno qui.

Un enigma è già risolto se, appena si entra nella stanza, la condizione è vera senza che il giocatore sposti nulla. In quel caso il premio parte da solo.

In una stanza ci stanno al massimo 3 casse da spingere, 16 barili, 2 rotaie, 4 mine, 8 nemici e 6 oggetti a terra. Il contenuto di un barile usa uno di quei 6 posti: se sono già tutti pieni, l'esplosione non lascia nulla.

## Tre casse sulle pedane

È l'enigma del premio di zona. Il gioco sceglie una stanza di combattimento, la più vicina alla partenza (distanza almeno 1: di solito la seconda stanza). Quando tre casse coprono tre pedane, le casse spariscono e arriva il premio.

Il numero che conta è l'ordine della zona nel file, partendo da zero. La riga `deck` dell'editor è solo un'etichetta.

| Zona nel file | Premio |
|---|---|
| 1ª, 16ª, 31ª (indici 0, 15, 30) | l'arma della fascia: scatter, poi rail, poi minigun. Se l'arma c'è già, munizioni |
| le altre | un medkit: 15 punti sotto la 8ª zona, 35 fino alla 23ª, 70 dalla 24ª |
| dalla 17ª zona in poi | la stanza di combattimento sul percorso del boss, la più lontana dalla partenza, dà 60 secondi di invulnerabilità. Se è la stessa stanza del premio qui sopra, resta solo l'invulnerabilità |

Fasce delle armi, sempre per indice di zona: 0–14 scatter, 15–29 rail, da 30 minigun.

Come montarlo a mano, con il blocco `actors` acceso:

1. Nella stanza del premio metti almeno tre pedane `+`.
2. Metti tre casse da spingere, bordo oro, fuori da quelle pedane.
3. Le mete sono le prime tre pedane in ordine di lettura: riga per riga, da sinistra a destra. Ogni meta vuole una cassa, non importa quale.
4. Le pedane in più fermano una cassa che ci scivola sopra, ma non sono mete.

È già risolto se le tre casse nascono già su quelle tre pedane. Senza tre pedane l'enigma non scatta, anche se le casse sono tre.

Senza il blocco `actors` il gioco, in quella stanza, piazza da solo tre casse spostate di una casella rispetto a tre pedane. Quella versione non nasce risolta.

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

La griglia `G` fulmina a intermittenza. Un'esplosione da 30 danni in su la spegne per circa cinque secondi. I barili (36) e le mine (30) ci riescono. La granata no: ne fa 18.

Per l'enigma serve un tratto di griglia da attraversare e un barile, o una mina, che il giocatore possa far esplodere prima di passarci. Il passaggio resta chiuso finché non lo fa.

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

## Combinazioni

Si possono incastrare. L'unica regola è che il primo gesto resti al giocatore.

- Tre pedane e tre casse nella stanza del premio, casse lontane dalle prime tre pedane.
- Catena di barili vuoti fino a un barile salute, scudo o munizioni.
- Cassa davanti al barile che serve, da spostare per avere il tiro.
- Barile vicino a una griglia da attraversare.
- Cassa da mettere sulla rotaia per tagliare la pressa, oppure da togliere per lasciarla arrivare al barile.
- Cassa da spingere nel getto dello sfiato.
- Chiave in una stanza, porta `l` più avanti, non già aperta.
- Mina che, fatta scattare, accende una catena o spegne una griglia. Non sulla soglia.
