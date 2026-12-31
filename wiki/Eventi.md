# Eventi casuali

Codice in [`PulsarEngine/Unhinged/Events/`](../PulsarEngine/Unhinged/Events/). Un loghetto vicino al contagiri indica l'evento in corso.

## Come vengono distribuiti

- Ogni evento dura **2 giri**, contati sul 1° in classifica. Mai al primo né all'ultimo giro.
- Due intensità: **estremo** (cambia come devi guidare) e **leggero** (qualcosa in più da gestire).
- Per gara: 1 o 2 estremi. Con 1 estremo ci sono 2 o 3 leggeri, con 2 estremi ce n'è 1.
- Il secondo estremo esiste solo se il primo parte **prima del giro 7**, altrimenti diventa un leggero.
- Almeno **2 giri di pausa** tra due eventi; **6** tra due estremi di fila.
- L'entrata è graduale (circa 3 secondi), l'uscita pure (circa 2).
- Online tutte le console calcolano gli stessi eventi.

## Nebbia (estremo)

Visibilità molto ridotta. L'HUD sparisce: restano la mappa (con solo i giocatori sullo schermo) e il loghetto dell'evento.

## Ghiaccio (estremo)

La strada si ghiaccia: quando sterzi il kart continua a scivolare nella direzione di prima. Vale per giocatori e CPU. Il ghiaccio non si vede: compare solo il loghetto col fiocco di neve. Codice: [`IceEvent.cpp`](../PulsarEngine/Unhinged/Events/IceEvent.cpp) (`ICE_GRIP` regola quanto si scivola, `ICE_DRIFT_GRIP` in derapata, dove c'è più aderenza).

Provato una volta offline: in derapata si andava troppo di traverso, l'aderenza è stata alzata e va riprovata. È nel pacchetto distribuito dalla 0.1.4.

## Pioggia di comete (estremo)

Il cielo diventa rosso, una cometa parte ogni terzo di secondo, si schianta sulla strada in punti casuali e lascia il fuoco. Usa le palle di fuoco di Grumble Volcano.

Richiede le piste preparate dalla propria copia del gioco (`make_pack.py --courses`), quindi **non è nel pacchetto distribuito**.

## Pioggia di oggetti (leggero)

Ogni quarto di secondo cade un oggetto davanti a un pilota: Banana 40%, Fungo 25%, Falsa Scatola 15%, Bob-omba 10%, Stella 10%. Offline cadono davanti ai piloti, online su punti del percorso uguali per tutti.

Online ([dalla 0.1.3](Changelog.md)) è **sperimentale**: i punti di caduta coincidono, ma gli oggetti rimasti a terra col tempo possono differire fra console, quindi si può urtare qualcosa che un altro non vede.

## Frenesia della derapata (leggero)

Le derapate si caricano **3 volte più in fretta** e hanno **un livello in più**: i kart arrivano a quattro (blu, arancione, viola, verde), le moto a tre (blu, arancione, viola). Il verde dura il doppio di un arancione ed è un po' più veloce. Il loghetto (scia e scintille su viola) è provvisorio. Codice: [`TurboEvent.cpp`](../PulsarEngine/Unhinged/Events/TurboEvent.cpp) e [`DriftCharge.cpp`](../PulsarEngine/Unhinged/Race/DriftCharge.cpp).

Provata offline, online da provare.

## Aggiungere un evento

Si deriva da `Event` ([`Event.hpp`](../PulsarEngine/Unhinged/Events/Event.hpp)), si sceglie l'intensità e si crea una sola istanza statica: finisce da solo nel sorteggio e nella modalità sviluppo.
