# Oggetti: algoritmo e probabilità

Codice: [`ItemTable.cpp`](../PulsarEngine/Unhinged/Items/ItemTable.cpp) (dati) e [`ItemPicker.cpp`](../PulsarEngine/Unhinged/Items/ItemPicker.cpp) (scelta).

Vale in Grand Prix, VS e gare online, con le scatole oggetto normali. In battaglia e con le scatole speciali decide il gioco originale.

Online ([dalla 0.1.2](Changelog.md)) ogni console sceglie per il proprio giocatore. Online gli [oggetti nuovi](Oggetti-nuovi.md) sono attivi dalla 0.1.4, da provare.

## Come funziona

Conta la **distanza dal primo** in giri, non la posizione, quindi funziona con qualsiasi numero di piloti.

1. Si misura la distanza dal 1° (massimo 2 giri). Il 1° ha una colonna tutta sua.
2. Ogni **categoria** ha un peso per ogni distanza; tra due distanze i pesi vengono sfumati.
3. Il peso si divide tra gli oggetti della categoria secondo la loro **quota**.
4. Si scartano gli oggetti non permessi: vietati al 1°, in cooldown, al limite, tripli quando il gioco li esclude.
5. Si estrae tra quelli rimasti (se non ne resta nessuno: Fungo).

**Quanti corrono:** il distacco vero resta quello che conta, corretto di poco con la posizione: per il 2° ne vale l'85%, per l'ultimo il 125%, per gli altri una percentuale in mezzo (massimo 2 giri). Col gruppo compatto nessuno riceve roba speciale; in due non si corregge nulla. Le tabelle sotto si leggono con questo distacco corretto.

Online il gioco originale contava le scatole di ogni pilota e dalla 17ª dava un fungo una volta su due, dalla 22ª sempre: il conteggio è stato tolto.

Le **CPU** contano al massimo come distaccate di **0,65 giri**, quindi il Bill Pallottola arriva loro al massimo al 14%.

Vietati al 1° posto: Triplo Fungo, Guscio Blu, Blooper, Blocco POW. Le quantità e i cooldown restano quelli del gioco.

## Probabilità per categoria (%)

| Categoria | 1° posto | 0 giri | 0,15 | 0,35 | 0,65 | 1 | 2+ |
|---|---|---|---|---|---|---|---|
| Difesa | 48 | 22 | 10 | 2 | 0 | 0 | 0 |
| Attacco leggero | 35 | 39 | 29 | 16 | 6 | 0 | 0 |
| Velocità leggera | 6 | 17 | 21 | 20 | 12 | 4 | 0 |
| Attacco medio | 3 | 8 | 12 | 14 | 10 | 4 | 0 |
| Velocità media | 0 | 6 | 18 | 30 | 33 | 28 | 20 |
| Attacco devastante | 0 | 0 | 2 | 8 | 17 | 22 | 25 |
| Velocità devastante | 0 | 0 | 0 | 2 | 14 | 34 | 47 |
| **Casuale** | 8 | 8 | 8 | 8 | 8 | 8 | 8 |

La categoria **Casuale** contiene gli oggetti con effetto a sorte (Nuvola Fulmine e Sfera casuale): ha lo stesso peso a qualsiasi distanza. Online chi è 1° non riceve la Sfera casuale, quindi gli resta solo la Nuvola.

## Probabilità per oggetto (%)

Giocatore umano, tutti gli oggetti disponibili. Se uno è escluso, il suo peso si ridistribuisce sugli altri.

| Oggetto | Categoria | Quota | 1° | 0 | 0,15 | 0,35 | 0,65 | 1 | 2+ |
|---|---|---|---|---|---|---|---|---|---|
| Banana | Difesa | 4 | 14,8 | 6,8 | 3,1 | 0,6 | 0 | 0 | 0 |
| Falsa Scatola | Difesa | 3 | 11,1 | 5,1 | 2,3 | 0,5 | 0 | 0 | 0 |
| Triple Banane | Difesa | 2 | 7,4 | 3,4 | 1,5 | 0,3 | 0 | 0 | 0 |
| [Bolla scudo](Oggetti-nuovi.md) | Difesa | 2 | 7,4 | 3,4 | 1,5 | 0,3 | 0 | 0 | 0 |
| [Boo](Oggetti-nuovi.md#boo-23) | Difesa | 2 | 7,4 | 3,4 | 1,5 | 0,3 | 0 | 0 | 0 |
| Guscio Verde | Attacco leggero | 2 | 11,8 | 13,0 | 9,7 | 5,3 | 2,0 | 0 | 0 |
| Guscio Rosso | Attacco leggero | 2 | 11,8 | 13,0 | 9,7 | 5,3 | 2,0 | 0 | 0 |
| Tripli Gusci Verdi | Attacco leggero | 1 | 5,9 | 6,5 | 4,8 | 2,7 | 1,0 | 0 | 0 |
| Tripli Gusci Rossi | Attacco leggero | 1 | 5,9 | 6,5 | 4,8 | 2,7 | 1,0 | 0 | 0 |
| Fungo | Velocità leggera | 1 | 6,1 | 17,0 | 21,0 | 20,0 | 12,0 | 4,0 | 0 |
| Bob-omba | Attacco medio | 2 | 1,5 | 4,0 | 6,0 | 7,0 | 5,0 | 2,0 | 0 |
| Blooper | Attacco medio | 1 | 0 | 2,0 | 3,0 | 3,5 | 2,5 | 1,0 | 0 |
| Blocco POW | Attacco medio | 1 | 0 | 2,0 | 3,0 | 3,5 | 2,5 | 1,0 | 0 |
| Stella | Velocità media | 4 | 0 | 1,7 | 5,1 | 8,6 | 9,4 | 8,0 | 5,7 |
| Fungo d'Oro | Velocità media | 4 | 0 | 1,7 | 5,1 | 8,6 | 9,4 | 8,0 | 5,7 |
| Triplo Fungo | Velocità media | 3 | 0 | 1,3 | 3,9 | 6,4 | 7,1 | 6,0 | 4,3 |
| Mega Fungo | Velocità media | 3 | 0 | 1,3 | 3,9 | 6,4 | 7,1 | 6,0 | 4,3 |
| [Sfera casuale](Oggetti-nuovi.md) | Casuale | 1 | 4,1 | 4,0 | 4,0 | 4,0 | 4,0 | 4,0 | 4,0 |
| [Nuvola Fulmine](#nuvola-fulmine) | Casuale | 1 | 4,1 | 4,0 | 4,0 | 4,0 | 4,0 | 4,0 | 4,0 |
| Guscio Blu | Attacco devastante | 2 | 0 | 0 | 1,3 | 5,3 | 11,3 | 14,7 | 16,7 |
| Fulmine | Attacco devastante | 1 | 0 | 0 | 0,7 | 2,7 | 5,7 | 7,3 | 8,3 |
| Bill Pallottola | Velocità devastante | 1 | 0 | 0 | 0 | 2,0 | 14,0 | 34,0 | 47,0 |

## Secondo oggetto (riserva)

Come in Mario Kart 8 Deluxe: se hai già un oggetto in mano (o la roulette sta girando), la scatola successiva riempie una **riserva**, mostrata in un riquadro come quello principale, grande la metà: gli oggetti scorrono come in una roulette per un secondo, poi compare il tuo e, quando tocca a lui, scivola nella finestra principale. La seconda scatola vale solo **2,5 secondi** dopo la prima, per non prendere due oggetti di fila sulle file di scatole sfalsate. Quando la finestra resta vuota per mezzo secondo, la riserva passa in mano.

- L'oggetto di riserva si sceglie **quando prendi la scatola**, con la posizione e il distacco di quel momento.
- Non c'è un tasto per scambiare i due oggetti.
- Mentre sei invisibile col [Boo](Oggetti-nuovi.md#boo-23) la riserva aspetta, per lasciare posto all'oggetto rubato.
- Fulmine e colpi tolgono solo l'oggetto in mano, non la riserva.
- Vale anche per i bot. Online ogni console tiene la riserva dei suoi kart. **Non ancora provato in gioco.** Codice: [`Reserve.cpp`](../PulsarEngine/Unhinged/Items/Reserve.cpp).

## Calamako

Codice: [`SquidEffect.cpp`](../PulsarEngine/Unhinged/Items/SquidEffect.cpp). L'inchiostro è quello del gioco; in più, **finché il kart è sporco**, perde un po' di statistiche.

- Ogni colpo abbassa da **2 a 4** statistiche a caso, ognuna dal **5% al 10%** per conto suo.
- Le statistiche possibili: velocità massima, accelerazione, maneggevolezza, derapata, fuoristrada, durata del mini turbo.
- Vale per chiunque venga sporcato, CPU comprese, in Grand Prix, VS e online.
- Quando l'inchiostro finisce tutto torna normale. Da provare.

## Nuvola Fulmine

Codice: [`ThunderCloud.cpp`](../PulsarEngine/Unhinged/Items/ThunderCloud.cpp). L'aspetto è invariato; cambia cosa succede quando scarica su chi l'ha addosso. Conta la **posizione in quel momento**.

| Posizione | Mega Fungo | Fulmine (rimpicciolimento) |
|---|---|---|
| 1° | 20% | 80% |
| 2°–5° | 35% | 65% |
| 6°–9° | 70% | 30% |
| 10° e oltre | 90% | 10% |

- Vale in Grand Prix, VS e online; in battaglia resta la regola del pacchetto.
- Online (da provare) ogni console ricava l'esito dagli stessi dati. Se due console non concordano sulla posizione al confine tra due fasce, possono vedere esiti diversi.
- La finestra di sviluppo non mostra la percentuale della categoria Casuale.
