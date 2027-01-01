# Sviluppo

## Compilare

Serve CodeWarrior Special Edition for MPC55xx/MPC56xx v2.10 (non incluso, ha una sua licenza).

```powershell
powershell -ExecutionPolicy Bypass -File build.ps1
```

Il risultato è `out/Code.pul`, che gioca online su UGP Connection (`UgpServer.cpp`, generato insieme al pacchetto del server). Opzioni: `-LocalServer` (server di prova sul tuo PC), `-PC` (build da tradurre con WiiCompiled), `-OnlineTest` (modalità sviluppo e registro delle posizioni anche online: **da non pubblicare mai**).

## Strumenti (`tools/`)

| Script | A cosa serve |
|---|---|
| `make_pack.py` | crea il pacchetto e il preset per Dolphin |
| `make_release.py` | crea lo zip da pubblicare |
| `make_koopa.py` | scrive la corsa del Koopa di Kamek partendo dal modello della premiazione (usato da `add_comets.py`) |
| `add_comets.py` | aggiunge alle piste le comete, i Goomba dell'Orda e il Goomba dell'evento Kamek (quello di `local/ugp_goomba.brres`, se c'è) |
| `dev.py` | finestra di sviluppo: forzare eventi, spostarsi di un giro, provare la ruota, darsi un oggetto, vedere la memoria libera in gara, avviare il gioco col suo preset (pulsante **Avvia il gioco** o `dev.py play`; solo Dolphin; online solo con le build `-OnlineTest`) |
| `virtual_pad.py` | controller virtuale per le prove |

## Memoria

La Wii ha due memorie principali: **MEM1** (24 MB, più veloce) e **MEM2** (64 MB). Tutte e due sono leggibili sia dal processore sia dalla scheda grafica. In gara quella che scarseggia è MEM1: se finisce, il gioco si blocca.

![MEM1 libera in gara per ognuna delle 32 piste](img/memoria-piste.svg)

Misurato sulla 0.3 in Dolphin, una gara per pista, piste originali. Tra un avvio e l'altro cambia di circa 0,03 MB. In MEM2 restano sempre almeno 8,7 MB.

Come recuperiamo spazio:

| Cosa | MEM1 recuperata | Stato |
|---|---|---|
| Decidere gli eventi al caricamento e caricare solo quello che serve | non misurata | nella 0.3 |
| Immagini dei Mii in MEM2 invece che in MEM1 (`MiiTextures.cpp`) | circa 0,6 MB | nella mod, provato in Dolphin |
| 3 posti invece di 8 per gli oggetti rari a terra, quando la pioggia di oggetti non è prevista (`DroppedItems.cpp`) | circa 0,13 MB | nella mod, provato in Dolphin |
| Modelli dei kart in MEM2 (`KartModels.cpp`): il gioco riserva per loro un blocco da 3,1 MB in MEM1, in parte mai usato | 3,2 MB | nella mod dalla beta 0.3.3, provato in Dolphin: da provare su una Wii vera, dove MEM2 è più lenta |

Le tre piste più pesanti, MEM1 libera (1/1/2027, piste originali):

| Pista | 0.3 | Adesso | Con i kart in MEM2 |
|---|---|---|---|
| Stadio Waluigi | 2,53 MB | 3,16 MB | 6,33 MB |
| Castello di Bowser | 2,58 MB | 3,21 MB | 6,38 MB |
| Autostrada lunare | 2,61 MB | 3,24 MB | 6,41 MB |

Con i kart in MEM2, lì restano liberi almeno 5,5 MB. Con un bot alla guida e le opzioni di accuratezza di Dolphin non ci sono differenze importanti: provati da 1 a 4 giocatori, battaglia, prova a tempo e online su un server locale (con 2-4 kart). Nintendo li tiene in MEM1 probabilmente perché il processore la legge circa tre volte più in fretta, ma il gioco stesso li carica in MEM2 quando il blocco in MEM1 è pieno. Dolphin non simula questa lentezza: manca la prova su una Wii vera.

## Regole del repository

Mai file del gioco (ISO, WBFS, tracce) né il compilatore.
