# Unhinged GP

Mod per Mario Kart Wii: gare lunghe (20 giri), eventi casuali in gara, oggetti nuovi e, come obiettivo, 24 giocatori online.

Il motore è [Pulsar](https://github.com/MelgMKW/Pulsar) di MelgMKW (licenza MIT, vedi `LICENSE`; il suo README è in `docs/PULSAR.md`).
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
| Base Pulsar | compila, non ancora avviata in gioco |
| Eventi casuali e nebbia | scritti in C++, compilano; non ancora provati in gara |
| 20 giri | da fare |
| Algoritmo degli oggetti e oggetti nuovi | da fare |
| Menu di personalizzazione | da fare |
| Online e 24 giocatori | da fare |

Nel repository non vanno mai file del gioco (ISO, WBFS, tracce originali) né il compilatore.
