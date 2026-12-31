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

## Regole del repository

Mai file del gioco (ISO, WBFS, tracce) né il compilatore.
