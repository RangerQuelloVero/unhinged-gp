# Oggetti nuovi

Hanno un numero proprio (da 21 in poi), si usano con una sola pressione e li ricevono anche le CPU. GP, VS e, dalla 0.1.4, online (da provare). Online la sfera casuale non capita a chi è 1° e il suo effetto è uguale su tutte le console. Quanto spesso escono: vedi [Oggetti](Oggetti.md).

Per ora mentre la roulette gira non compaiono: si vede la loro icona quando arrivano.

## Sfera casuale (21)

Effetto casuale quando la usi. È nella categoria [Casuale](Oggetti.md). Codice: [`MysteryOrb.cpp`](../PulsarEngine/Unhinged/Items/MysteryOrb.cpp). Usa l'icona della piuma.

| Effetto | Non primo | 1° posto |
|---|---|---|
| Fungo | 35,3% | 29,4% |
| Stella | 23,5% | 0 |
| Mega Fungo | 17,6% | 0 |
| Bill Pallottola | 11,8% | 0 |
| Testacoda (senza perdere oggetti) | 11,8% | 70,6% |

## Bolla scudo (22)

Per **7 secondi** nessun colpo ha effetto, Guscio Blu e Fulmine compresi. Con un solo giocatore sullo schermo compare il conto alla rovescia "SCUDO". Chi è protetto ha attorno una sfera verde-ciano semitrasparente, che lampeggia prima di finire. La sfera è disegnata dal codice (provvisoria, senza modello 3D); l'oggetto usa l'icona della mega nuvola fulmine. Codice: [`BubbleShield.cpp`](../PulsarEngine/Unhinged/Items/BubbleShield.cpp) e [`BubbleDraw.cpp`](../PulsarEngine/Unhinged/Items/BubbleDraw.cpp).

Durante la [pioggia di oggetti](Eventi.md#pioggia-di-oggetti-leggero) cadono anche delle bolle piccole: toccandone una lo scudo parte subito, senza perdere l'oggetto in mano. Da provare.

## Boo (23)

Sei un fantasma per **10 secondi se sei avanti, 8 a metà, 7 dietro** e rubi a un rivale **l'oggetto più adatto alla tua posizione**. Categoria difesa, quota 2.

- Chi lo usa vede il proprio kart **semitrasparente**, come i fantasmi delle prove a tempo. Per gli altri è **invisibile**: niente kart, pilota, ombra, fumo, nome e icona sulla mappa.
- Tutto lo attraversa: kart, oggetti in pista e lanciati, ostacoli della pista, fulmine e POW. I muri restano.
- Cosa cerca dipende da dove sei (con 12 kart: avanti 1°-3°, metà 4°-8°, dietro 9°-12°). Se nessuno ha niente di adatto, non ruba quello che non ti spetta.
  - **Avanti**, difesa: Triple Banane, Banana, Triple Verdi, Guscio Verde, Bolla scudo, Falsa Scatola, Guscio Rosso. Mai Bill, Fulmine, Stella, Funghi d'oro o tripli, Mega, Guscio Blu, Blooper, POW, Nuvola.
  - **Metà**, un po' di tutto: Tripli Rossi, Mega, Triplo Fungo, Guscio Rosso, Stella. Mai Bill e Fulmine.
  - **Dietro**, recupero e attacco: Bill, Fulmine, Fungo d'oro, Stella, Triplo Fungo, Mega.
  - Un triplo con un solo pezzo rimasto vale come quello singolo.
- Da fantasma il fuoristrada non ti rallenta e il Fulmine ti passa attraverso: non ti rimpicciolisce e non ti toglie l'oggetto.
- L'oggetto rubato arriva nel riquadro dopo un secondo. Se nessuno ne ha uno, il Boo continua a cercare finché sei un fantasma (solo offline). Non si rubano quelli tenuti dietro al kart o il Fungo d'oro già attivato.
- In schermo condiviso chi lo usa resta semitrasparente in tutti i riquadri.
- Online ogni console sceglie con la stessa regola ma da quello che vede in quel momento: in rari casi le due possono non coincidere.

Codice: [`Boo.cpp`](../PulsarEngine/Unhinged/Items/Boo.cpp) e [`BooGhost.cpp`](../PulsarEngine/Unhinged/Items/BooGhost.cpp). Il modo di disegnare il kart trasparente e di saltare le collisioni viene da mkw-item-expansion (versione MIT, copyright mkwcat: [licenza](../PulsarEngine/Unhinged/Items/MKW-ITEM-EXPANSION-LICENSE)).

## Gusci stradali (24 e 25)

Non vanno dritti e non inseguono nessuno: **seguono il percorso delle CPU**, per 10 secondi, un po' più veloci di un kart. Chi è sulla loro strada viene colpito (una volta per guscio), e lasciano oggetti lungo il tragitto, **sparpagliati** sulla strada e non in fila.

| Guscio | Colore | Lascia | Categoria |
|---|---|---|---|
| Guscio banane | giallo | 12 banane in punti casuali, a partire da un secondo e mezzo dopo il lancio (lontano da chi l'ha tirato) | attacco leggero |
| Guscio funghi | rosa | 6 funghi abbastanza ravvicinati, a partire da poco più di mezzo secondo dopo il lancio, vicino al centro della strada (non al primo) | velocità leggera |

- Tenendo indietro la levetta (o la croce) mentre lo usi, il guscio percorre la pista al contrario.
- Il modello è quello del guscio verde, ricolorato in memoria: due copie da 10 KB più tre istanze per colore (circa 40 KB stimati, non misurati). Niente file del gioco nel pacchetto.
- Stella, Mega e Pallottolo Bill non vengono colpiti; bolla scudo e Boo proteggono. Non si possono distruggere e non si tengono dietro al kart. Al massimo 3 per colore in pista.
- Vale il limite di oggetti del gioco (16 banane e 12 funghi in tutta la gara): se è pieno, quella banana o quel fungo non cade.
- Online la console di chi lo lancia manda agli altri il punto di partenza (nel pacchetto RH1): da lì ogni console fa lo stesso percorso e gli oggetti cadono **negli stessi punti per tutti**. Serve la stessa versione di UGP per tutti. Da provare online, anche la raccolta degli oggetti caduti.

Codice: [`RoadShell.cpp`](../PulsarEngine/Unhinged/Items/RoadShell.cpp).

## Aggiungere un oggetto

Si crea un file in `PulsarEngine/Unhinged/Items/` con una classe derivata da `NewItem` (icona, categoria, quota, vietato al 1°) e la funzione `OnUse`. Istruzioni in [`NewItem.hpp`](../PulsarEngine/Unhinged/Items/NewItem.hpp); limiti del gioco in [`ITEM_EXPANSION.md`](../docs/ITEM_EXPANSION.md). Massimo 11 oggetti nuovi.
