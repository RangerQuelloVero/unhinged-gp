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

Per **7 secondi** nessun colpo ha effetto, Guscio Blu e Fulmine compresi. Con un solo giocatore sullo schermo compare il conto alla rovescia "SCUDO". Non ha ancora un'animazione; usa l'icona della mega nuvola fulmine. Codice: [`BubbleShield.cpp`](../PulsarEngine/Unhinged/Items/BubbleShield.cpp).

## Aggiungere un oggetto

Si crea un file in `PulsarEngine/Unhinged/Items/` con una classe derivata da `NewItem` (icona, categoria, quota, vietato al 1°) e la funzione `OnUse`. Istruzioni in [`NewItem.hpp`](../PulsarEngine/Unhinged/Items/NewItem.hpp); limiti del gioco in [`ITEM_EXPANSION.md`](../docs/ITEM_EXPANSION.md). Massimo 11 oggetti nuovi.
