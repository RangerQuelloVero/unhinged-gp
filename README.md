# Unhinged GP

Mod per Mario Kart Wii: gare lunghe (20 giri), eventi casuali in gara, oggetti nuovi e, come obiettivo, 24 giocatori online.

Il motore è [Pulsar](https://github.com/MelgMKW/Pulsar) di MelgMKW (licenza MIT, vedi `LICENSE-PULSAR`; il suo README è in `docs/PULSAR.md`).
Le modifiche di Unhinged GP stanno in `PulsarEngine/Unhinged/`.

## Compilare

Serve CodeWarrior Special Edition for MPC55xx/MPC56xx v2.10 di NXP (non è incluso: ha una sua licenza).
Installato nella cartella predefinita, basta lanciare `build.ps1`; altrimenti imposta `CWCC` con il percorso di `mwcceppc.exe`.
Il risultato è `out/Code.pul`.

```powershell
powershell -ExecutionPolicy Bypass -File build.ps1
```

La licenza gratuita non compila per `gekko` (il processore del Wii), quindi usiamo `604e`.
`BuildPulsar.bat` è quello originale di Pulsar e con questa licenza non funziona.

## Stato

| Parte | Stato |
|---|---|
| Base Pulsar | compila e gira in Dolphin |
| Eventi casuali | nebbia (estremo), ghiaccio (estremo, si scivola), pioggia di comete (estremo, serve `make_pack.py --courses`) e pioggia di oggetti (leggero): al massimo 2 estremi, il secondo solo se il primo parte prima del giro 7, e allora 1 leggero; con 1 estremo, 2 o 3 leggeri. Almeno 2 giri di respiro tra un evento e l'altro, 6 tra due estremi; un loghetto vicino al contagiri dice quale evento è in corso; offline e online |
| Modalità sviluppo | `python tools/dev.py`: finestra per forzare eventi, spostarsi di un giro, provare la ruota oggetti e darsi un oggetto; solo Dolphin, offline |
| 20 giri | provati in una gara VS in Dolphin |
| Algoritmo degli oggetti | a fasce di distanza, in GP, VS e online (online con gli oggetti nuovi, da provare) |
| Oggetti nuovi | sfera casuale (21) e bolla scudo (22), offline e online (online da provare); per aggiungerne altri vedi `PulsarEngine/Unhinged/Items/NewItem.hpp` |
| Menu di personalizzazione | da fare |
| Derapata ibrida | chi sceglie l'automatica può anche derapare a mano tenendo il tasto di derapata, con i mini turbo; non nelle prove a tempo (da provare) |
| Derapata delle moto | impostazione "Bike Drift": la propria moto può derapare inside o outside; anche online (da provare) |
| Online | su UGP Connection, il server del progetto, solo versione europea (PAL): gara con 20 giri ed eventi uguali per tutti, provata in due fra Dolphin e anche con una build PC WiiCompiled (`build.ps1 -PC`). Online l'algoritmo degli oggetti vale per gli oggetti originali; la pioggia di oggetti è sperimentale (quello che resta a terra può differire fra console); oggetti nuovi e scelta inside/outside sono attivi nel codice e da provare. Server di prova locale: `build.ps1 -LocalServer` |
| 24 giocatori | da fare |

## Provare in Dolphin

`python tools/make_pack.py --iso <copia del gioco>` crea il pacchetto in `out/pack` e il preset `out/unhinged-gp.json`.
`tools/virtual_pad.py` è un controller virtuale (DSU) per provare senza usare la tastiera.

Nel repository non vanno mai file del gioco (ISO, WBFS, tracce originali) né il compilatore.

Online communications credit to WiiLink WFC - https://wfc.wiilink.ca

## Licenza e crediti

Unhinged GP è di **RangerQuelloVero**, sotto [GPL-3](LICENSE). Chi distribuisce una mod con questo codice deve citare RangerQuelloVero e pubblicare tutto il sorgente con la stessa licenza. Dicitura esatta, condizioni e crediti agli altri autori sono in [NOTICE.md](NOTICE.md).
