# Unhinged GP

Mod per Mario Kart Wii: gare lunghe (20 giri), eventi casuali in gara, oggetti nuovi e, come obiettivo, 24 giocatori online.

Il motore è [Pulsar](https://github.com/MelgMKW/Pulsar) di MelgMKW (licenza MIT, vedi `LICENSE`; il suo README è in `docs/PULSAR.md`).
Le modifiche di Unhinged GP stanno in `PulsarEngine/Unhinged/`.

## Compilare

Serve CodeWarrior Special Edition for MPC55xx/MPC56xx v2.10 di NXP (non è incluso: ha una sua licenza).
Imposta la variabile d'ambiente `CWCC` con il percorso di `mwcceppc.exe`, poi lancia `BuildPulsar.bat`.
Il risultato è `build/Code.pul`.

## Stato

| Parte | Stato |
|---|---|
| Base Pulsar | importata, non ancora compilata |
| Eventi casuali e nebbia | scritti in C++, non ancora compilati né provati |
| 20 giri | da fare |
| Algoritmo degli oggetti e oggetti nuovi | da fare |
| Menu di personalizzazione | da fare |
| Online e 24 giocatori | da fare |

Nel repository non vanno mai file del gioco (ISO, WBFS, tracce originali) né il compilatore.
