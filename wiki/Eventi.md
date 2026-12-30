# Eventi casuali

Codice in [`PulsarEngine/Unhinged/Events/`](../PulsarEngine/Unhinged/Events/). Un loghetto vicino al contagiri indica l'evento in corso.

## Come vengono distribuiti

- Ogni evento dura **2 giri**, contati sul 1° in classifica. Mai al primo né all'ultimo giro.
- Due intensità: **estremo** (cambia come devi guidare) e **leggero** (qualcosa in più da gestire).
- Per gara: 1 o 2 estremi. Con 1 estremo ci sono 2 o 3 leggeri, con 2 estremi ce n'è 1.
- Il secondo estremo esiste solo se il primo parte **prima del giro 7**, altrimenti diventa un leggero.
- Almeno **2 giri di pausa** tra due eventi; **6** tra due estremi di fila.
- L'entrata è graduale (circa 3 secondi), l'uscita pure (circa 2).
- Online tutte le console calcolano gli stessi eventi; la pioggia di oggetti è spenta, quindi restano solo gli estremi.

## Nebbia (estremo)

Visibilità molto ridotta. L'HUD sparisce: restano la mappa (con solo i giocatori sullo schermo) e il loghetto dell'evento.

## Pioggia di comete (estremo)

Il cielo diventa rosso, una cometa parte ogni terzo di secondo, si schianta sulla strada in punti casuali e lascia il fuoco. Usa le palle di fuoco di Grumble Volcano.

Richiede le piste preparate dalla propria copia del gioco (`make_pack.py --courses`), quindi **non è nel pacchetto distribuito**.

## Pioggia di oggetti (leggero)

Ogni quarto di secondo cade un oggetto davanti a un pilota: Banana 40%, Fungo 25%, Falsa Scatola 15%, Bob-omba 10%, Stella 10%. Offline cadono davanti ai piloti.

Online è spenta nelle versioni distribuite: nelle build di prova (`-OnlineTest`) gli oggetti cadono sugli stessi punti del percorso per tutti, ma quelli rimasti a terra col tempo non coincidono più fra console.

## Aggiungere un evento

Si deriva da `Event` ([`Event.hpp`](../PulsarEngine/Unhinged/Events/Event.hpp)), si sceglie l'intensità e si crea una sola istanza statica: finisce da solo nel sorteggio e nella modalità sviluppo.
