# Eventi casuali

Codice in [`PulsarEngine/Unhinged/Events/`](../PulsarEngine/Unhinged/Events/). Un loghetto vicino al contagiri indica l'evento in corso.

## Come vengono distribuiti

- Ogni evento dura **2 giri**, contati sul 1° in classifica. Mai al primo né all'ultimo giro.
- Due intensità: **estremo** (cambia come devi guidare) e **leggero** (qualcosa in più da gestire).
- In una gara di 20 giri ci sono **4 o 5 eventi** (metà e metà), di cui **2 o 3 estremi**. Le gare corte ne hanno meno.
- Raramente (**1 gara su 20**) gli eventi sono **6**: le pause scendono a 1 giro e due estremi non sono mai di fila.
- Pausa di norma di **2 giri**, fino a 4. Con 5 eventi la gara è piena, quindi una pausa è di **1 giro** (mai tra due estremi), per non avere sempre gli stessi giri.
- Al massimo 2 estremi di fila.
- **Coppie:** un evento leggero su 3 ne porta con sé un secondo, sugli stessi giri: la Frenesia della derapata insieme alla Pioggia di oggetti o all'Orda di Goomba. Mai Pioggia e Orda insieme, e gli estremi sono sempre da soli. Si vedono due loghetti.
- **Giri nascosti:** nei [giri a sorpresa](Gare-e-online.md#20-giri) ci sono al massimo 2 eventi in più, di 2 giri (o 1 se la gara finisce), con un giro di pausa fra loro. Mai sull'ultimo giro vero.
- Per risparmiare memoria, gli eventi della gara si decidono al caricamento e si carica solo quello che serve. Ogni evento ha un costo: **niente** (Nebbia, Bufera, Tornado, Frenesia derapa, Pioggia di oggetti: possono uscire in ogni gara), **poco** (Comete, Orda di Goomba) o **tanto** (nessuno per ora). In una gara il costo arriva al massimo a 2. Un evento forzato dalla finestra di sviluppo va scelto prima che la gara si carichi.
- Nella stessa gara un evento non si ripete finché ce n'è uno della stessa intensità non ancora uscito, e mai due volte di fila.
- L'entrata è graduale (circa 3 secondi), l'uscita pure (circa 2).
- Online tutte le console calcolano gli stessi eventi.

## Nebbia (estremo)

Visibilità molto ridotta. L'HUD sparisce: restano la mappa (con solo i giocatori sullo schermo) e il loghetto dell'evento.

## Bufera (estremo)

Il vecchio evento Ghiaccio, rifatto. Il cielo diventa bianco, la neve attraversa la pista spinta dal vento e il loghetto è il fiocco di neve.

- **Strada ghiacciata:** quando sterzi il kart continua a scivolare nella direzione di prima. Vale per giocatori e CPU.
- **Gusci più lenti:** verdi, rossi e blu vanno al 65% della velocità.
- **Banane e false scatole:** quelle che cadono dopo un lancio scivolano ancora un poco prima di fermarsi.

Codice: [`IceEvent.cpp`](../PulsarEngine/Unhinged/Events/IceEvent.cpp) (`ICE_GRIP`, `ICE_DRIFT_GRIP`, `SHELL_SPEED`, `SLIDE_FRAMES`, `SLIDE_SPEED`), [`BlizzardDraw.cpp`](../PulsarEngine/Unhinged/Events/BlizzardDraw.cpp) per la neve.

Da provare. Lo scivolamento non segue la pendenza della strada, e online le banane scivolate potrebbero fermarsi in punti leggermente diversi fra le console.

## Pioggia di comete (estremo)

Il cielo diventa rosso, una cometa parte ogni terzo di secondo, si schianta sulla strada in punti casuali e lascia il fuoco. Usa le palle di fuoco di Grumble Volcano.

Sul Bosco degli Aceri, nelle gare con le comete, spariscono le foglie che si sollevano da terra: il gioco ha posto per gli effetti di 8 tipi di oggetto per pista, e lì erano già tutti occupati. Prima il fuoco finiva fuori posto e bloccava il gioco. Provato in Dolphin.

Richiede le piste preparate dalla propria copia del gioco (`make_pack.py --courses`), quindi **non è nel pacchetto distribuito**.

## Tornado (estremo)

Il cielo diventa grigio con una leggera foschia e all'orizzonte gira un tornado gigante, disegnato via codice ([`TornadoDraw.cpp`](../PulsarEngine/Unhinged/Events/TornadoDraw.cpp)): sta sempre nella stessa direzione, quindi si vede quando si guarda da quella parte.

Il vento trascina i kart come l'acqua di Koopa Cape: a favore si va più veloci, contro più lenti, di lato si viene spinti. Direzione e forza sono casuali e durano da circa 2 a 8 secondi. Ogni tanto una **botta** sbalza i kart nella direzione del vento, con forza casuale (non con Stella, Mega, Pallottolo o in aria).

- Il vento è lo stesso per tutti, ma arriva prima a chi è davanti: chi sta dietro lo sente fino a 4 secondi dopo.
- Il peso conta: i veicoli piccoli subiscono di più (x1,35), i grandi di meno (x0,7).

Codice: [`TornadoEvent.cpp`](../PulsarEngine/Unhinged/Events/TornadoEvent.cpp). Il loghetto (imbuto bianco su grigio) è provvisorio; mancano le scie del vento sullo schermo. Questa versione è da provare. Non richiede piste modificate.

## Pioggia di oggetti (leggero)

Cadono circa 15 oggetti al secondo, presi da quasi tutta la ruota: Banana 20%, bolla scudo 4%, Fungo 18%, Falsa Scatola 10%, Bob-omba 8%, Stella 8%, Guscio Verde 8%, Mega 6%, Fungo d'oro 6%, Guscio Rosso 5%, Pallottolo Bill 3%, Calamako 2%, POW 1%, Fulmine 1%. Offline cadono davanti ai piloti, online su punti del percorso uguali per tutti. Quando un tipo di oggetto è quasi al limite del gioco sparisce il più vecchio della pioggia, così non smette di cadere. Da provare.

La Nuvola Fulmine non può stare a terra (seguirebbe un pilota da sola): ogni 6 secondi ne arriva una a un pilota a caso.

Tutti questi oggetti si usano appena li tocchi, senza perdere quello che hai in mano (il Fungo d'oro raccolto da terra dà un solo scatto). Vale anche fuori dalla pioggia per quelli che volano via a un pilota colpito: prima sparivano, ora restano in pista.

Online ([dalla 0.1.3](Changelog.md)) è **sperimentale**: i punti di caduta coincidono, ma gli oggetti rimasti a terra col tempo possono differire fra console, quindi si può urtare qualcosa che un altro non vede.

## Frenesia della derapata (leggero)

Le derapate si caricano **3 volte più in fretta** e hanno **un livello in più**: i kart arrivano a quattro (blu, arancione, viola, verde), le moto a tre (blu, arancione, viola). Il verde dura il doppio di un arancione ed è un po' più veloce. Il loghetto (scia e scintille su viola) è provvisorio. Codice: [`TurboEvent.cpp`](../PulsarEngine/Unhinged/Events/TurboEvent.cpp) e [`DriftCharge.cpp`](../PulsarEngine/Unhinged/Race/DriftCharge.cpp).

Provata offline, online da provare.

## Orda di Goomba (leggero)

Fino a 8 gruppi da 4 Goomba lungo la pista, che la attraversano avanti e indietro in versi opposti. Sono i Goomba del gioco: fanno andare in testacoda, muoiono se colpiti e dopo un po' tornano. Fuori dall'evento sono nascosti, fermi e senza collisioni. Codice: [`GoombaHordeEvent.cpp`](../PulsarEngine/Unhinged/Events/GoombaHordeEvent.cpp); i percorsi li crea `tools/add_comets.py`.

**Spento per ora:** con i Goomba nelle piste il gioco si bloccava caricando la gara successiva. La causa erano le comete sul Bosco degli Aceri, non i Goomba: corretta. L'Orda va riprovata prima di riaccenderla. Le piste vengono preparate senza Goomba (`HORDE_GROUPS = 0` in `tools/add_comets.py`), quindi l'evento non viene sorteggiato.

È pensato come evento di intensità media: per ora segue le regole dei leggeri. Da provare (anche memoria su console, altezza sulle piste in pendenza e online). Il loghetto (tre mostriciattoli su verde) è un disegno originale. Come le comete richiede le piste preparate con `make_pack.py --courses`, quindi non è nel pacchetto distribuito.

## Aggiungere un evento

Si deriva da `Event` ([`Event.hpp`](../PulsarEngine/Unhinged/Events/Event.hpp)), si sceglie l'intensità e si crea una sola istanza statica: finisce da solo nel sorteggio e nella modalità sviluppo.
