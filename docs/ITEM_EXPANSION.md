# Ampliare le tabelle degli oggetti

Obiettivo: oggetti con un numero proprio (icona, comportamento e, più avanti, oggetto in pista tutti loro),
invece di appoggiarsi a uno originale come fa per ora `PulsarEngine/Unhinged/Items/CustomItem.hpp`.

## Cosa sappiamo

- Gli oggetti originali sono 0-18; 19 è inutilizzato e **20 vuol dire "nessun oggetto"**: i nuovi partono da 21.
- La tabella di comportamento (`0x809c36a0`, 19 voci da 0x1C byte) dice per ogni oggetto quale oggetto in pista crea,
  quanti, e che funzione eseguire. La usano **21 punti in 17 funzioni**, trovati dalle rilocazioni di `StaticR.rel`.
- Altre **64 funzioni** nella zona degli oggetti contengono 18, 19, 20 o 38 (19 voci da 2 byte).
  Sono **candidati da controllare uno per uno**: molti sono il confronto con "nessun oggetto" e vanno lasciati.
- La ricerca copre il codice degli oggetti (`0x80786000`-`0x807d0000`) e chi usa la tabella. **Non** copre ancora
  interfaccia, intelligenza artificiale, suoni e pacchetti online.

Indirizzi PAL.

## Tappe

1. **Fatta.** Copia della tabella di comportamento con spazio per 32 oggetti, e tutti i punti spostati lì
   (`PulsarEngine/Unhinged/Items/Behaviours.cpp`). Provata in Dolphin su PAL; le altre regioni non sono provate.
2. **Fatta.** Controllo dei candidati (sotto).
3. **Fatta.** Primo oggetto numero 21, la sfera casuale (`Items/MysteryOrb.cpp`): data, tenuta e usata da te e dai computer. Il secondo, la bolla scudo (`Items/BubbleShield.cpp`), è il 22.
4. Icone proprie. **Nel riquadro fatta** (al posto di quella della piuma); mentre la roulette gira gli oggetti nuovi non compaiono.
5. Oggetti nuovi in pista (modello, lancio, collisioni): è la parte più grossa e ha limiti suoi (15 tipi).
6. Online.

## Tappa 2: limiti veri e falsi allarmi

146 righe in 76 funzioni, divise per come usano il numero. I confronti "uguale a 20", le assegnazioni, i
valori restituiti e la maggior parte di quelli passati ad altre funzioni sono il "nessun oggetto": con ID da 21
restano validi. I casi con maggiore/minore e i cicli sono stati letti a mano.

**Limiti veri**

| Dove | Cosa fa | Cosa serve |
|---|---|---|
| ciclo a `0x807910cc` (funzione `0x80790fb8`) | scorre i 19 oggetti per decidere quanti oggetti in pista preparare per ognuno dei 15 tipi | un oggetto nuovo che crea qualcosa in pista va aggiunto a questo conto |
| ciclo a `0x807bd1a0` (funzione `0x807bcae0`) | finisce di preparare le 19 voci della tabella di comportamento | le voci nuove le riempiamo noi |
| tabelle delle probabilità (19 righe da 38 byte): `0x807ba9d8`, `0x807bad20`, `0x807baf48`, `0x807bb42c` | scelta originale e giro della roulette | niente in GP e VS offline, dove sceglie la mod; gli oggetti nuovi non compaiono mentre la roulette gira |
| `GetItemIconPaneName` (`0x80860af0`) | cerca il nome dell'icona in una lista, **senza controllare il numero** | con un ID da 21 va fuori dalla lista: da gestire prima di dare il primo oggetto nuovo |

**Falsi allarmi** (non sono numeri di oggetti, o lo sono solo in apparenza): `0x807886c0` (riguarda il
personaggio), `0x80796924` e `0x807aa9e8` (contatori), `0x807cb56c` e le funzioni in `0x807cc...`/`0x807cf...`
(intervalli 20-40), `0x8079c4d8`, `0x807cfc98`. Gli ultimi due e gli intervalli 20-40 sono una deduzione dai
valori confrontati, non una certezza.

**Cosa questo metodo non vede:** liste indicizzate col numero dell'oggetto senza nessun controllo, come quella
delle icone (suoni, intelligenza artificiale, pacchetti online). Si scoprono solo leggendo quel codice o
provando il primo oggetto con ID 21.

## Funzioni che usano la tabella di comportamento

| Funzione | Nome | Punti | Costanti |
|---|---|---|---|
| `0x8065e0a0` |  | `0x8065e0bc` | `cmpwi r0,20`, `li r0,20` |
| `0x8065f6dc` |  | `0x8065f778` | `li r0,20` |
| `0x80733bcc` |  | `0x80733c40` | `cmpwi r0,20` |
| `0x8076ede4` |  | `0x8076ef58` |  |
| `0x80790fb8` |  | `0x80790fcc` | `li r0,19` |
| `0x80791910` |  | `0x80791960` |  |
| `0x80797928` | Update | `0x80798270` | `cmpwi r0,20`, `cmpwi r3,20`, `cmpwi r4,20` |
| `0x80798f0c` |  | `0x80798f20`, `0x80798f58` | `cmpwi r0,20` |
| `0x80799b2c` |  | `0x80799b34` |  |
| `0x80799be8` | IsThereCapacityForItem | `0x80799c08` | `cmpwi r3,20` |
| `0x807ba9d8` |  | `0x807baa3c` | `mulli r3,r31,38` |
| `0x807bb42c` | DecideItem | `0x807bb6b4` | `cmpwi r24,20`, `li r24,20`, `li r27,19`, `mulli r3,r4,38` |
| `0x807bc350` |  | `0x807bc3f4`, `0x807bc454` |  |
| `0x807bc6e8` | Update | `0x807bc7c0` | `li r3,20` |
| `0x807bc830` |  | `0x807bc898`, `0x807bc90c` | `li r3,20` |
| `0x807bc940` | SetItem | `0x807bc944` |  |
| `0x807bcae0` |  | `0x807bcb68`, `0x807bcb7c` | `li r0,19` |

## Candidati da controllare

| Funzione | Nome | Numero di righe | Costanti |
|---|---|---|---|
| `0x8078823c` |  | 1 | `cmpwi r0,18` |
| `0x8078dfe8` |  | 1 | `li r3,20` |
| `0x80791840` |  | 1 | `li r6,20` |
| `0x807921f0` |  | 1 | `li r4,20` |
| `0x8079231c` |  | 2 | `li r4,20` |
| `0x80792c68` |  | 1 | `li r0,20` |
| `0x80794ab0` |  | 1 | `li r5,20` |
| `0x80794bac` |  | 1 | `li r4,20` |
| `0x80794c44` |  | 2 | `li r0,20`, `li r28,20` |
| `0x807951ac` |  | 1 | `li r4,20` |
| `0x80795668` | Update | 3 | `li r0,20`, `li r28,20` |
| `0x80795848` |  | 1 | `li r24,20` |
| `0x80795b60` |  | 2 | `li r0,20`, `li r28,20` |
| `0x80796470` |  | 2 | `cmpwi r0,20`, `li r17,20` |
| `0x80798290` |  | 2 | `cmpwi r0,20` |
| `0x80798584` |  | 1 | `cmpwi r0,20` |
| `0x80798710` |  | 1 | `li r0,20` |
| `0x80798848` |  | 3 | `cmpwi r0,20`, `li r0,20` |
| `0x80798a30` |  | 2 | `cmpwi r0,20` |
| `0x80798b8c` |  | 1 | `cmpwi r4,20` |
| `0x80798c38` |  | 1 | `cmpwi r0,20` |
| `0x80798dbc` |  | 2 | `cmpwi r0,20`, `cmpwi r4,20` |
| `0x8079c498` |  | 3 | `li r0,20`, `li r7,20` |
| `0x8079c7c4` |  | 3 | `li r0,20`, `li r7,20` |
| `0x8079c960` |  | 3 | `li r0,20`, `li r7,20` |
| `0x8079d720` |  | 2 | `li r3,20` |
| `0x8079d76c` |  | 2 | `li r3,20` |
| `0x807a0040` | LoadGraphics | 1 | `li r3,20` |
| `0x807a0380` |  | 1 | `li r3,20` |
| `0x807a6328` |  | 1 | `li r0,20` |
| `0x807aa87c` |  | 1 | `cmplwi r0,20` |
| `0x807ac634` |  | 1 | `li r5,20` |
| `0x807ae6ec` |  | 1 | `li r4,20` |
| `0x807af76c` |  | 2 | `cmpwi r0,20`, `li r0,20` |
| `0x807b08f4` |  | 4 | `cmpwi r0,20`, `li r0,20` |
| `0x807b9f48` |  | 1 | `li r0,20` |
| `0x807b9f80` |  | 1 | `li r0,20` |
| `0x807b9fb0` |  | 1 | `cmpwi r0,20` |
| `0x807ba230` |  | 3 | `cmpwi r0,20`, `li r0,20` |
| `0x807ba2d8` |  | 1 | `li r0,20` |
| `0x807ba350` |  | 1 | `li r0,20` |
| `0x807ba37c` |  | 3 | `cmpwi r0,20`, `cmpwi r3,20`, `li r0,20` |
| `0x807ba5d8` |  | 1 | `li r0,20` |
| `0x807bad20` |  | 2 | `mulli r0,r0,38`, `mulli r4,r9,38` |
| `0x807baf48` |  | 1 | `cmpwi r10,19` |
| `0x807bc0f8` |  | 1 | `li r4,20` |
| `0x807bc130` |  | 1 | `li r5,20` |
| `0x807bc2b8` |  | 1 | `li r3,20` |
| `0x807bc610` |  | 1 | `li r3,20` |
| `0x807bc97c` | RemoveItems | 1 | `li r4,20` |
| `0x807bc9c0` |  | 1 | `li r4,20` |
| `0x807bc9f4` |  | 1 | `li r3,20` |
| `0x807be3c4` |  | 9 | `li r5,20` |
| `0x807bf4c0` |  | 8 | `li r5,20` |
| `0x807c2660` |  | 1 | `li r3,20` |
| `0x807c6a44` |  | 2 | `li r4,19` |
| `0x807c8758` |  | 1 | `li r3,20` |
| `0x807cb360` |  | 1 | `cmpwi r0,19` |
| `0x807cb530` |  | 3 | `cmplwi r3,20`, `cmpwi r0,19` |
| `0x807cbd24` |  | 1 | `cmpwi r0,19` |
| `0x807cc018` |  | 1 | `cmplwi r31,20` |
| `0x807cc174` |  | 5 | `cmplwi r3,20`, `cmpwi r0,19`, `cmpwi r0,20` |
| `0x807cda74` |  | 1 | `cmpwi r0,19` |
| `0x807cf9f0` |  | 5 | `cmplwi r30,20`, `li r0,20` |
