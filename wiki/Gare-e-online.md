# Gare e online

## 20 giri

Grand Prix, VS e gare online durano 20 giri ([`LapCount.cpp`](../PulsarEngine/Unhinged/Race/LapCount.cpp)). Prove a tempo e fantasmi tengono i giri della pista.

**Finale a sorpresa:** nelle gare da 20 o 10 giri il contagiri sparisce al penultimo giro mostrato (il 19° di 20) e la gara vera è più lunga di un numero di giri da 0 a 5, che nessuno conosce. Il numero viene dal seme della gara, quindi online è uguale per tutti. Quando inizia l'ultimo giro vero il gioco lo annuncia come al solito. Con lo schermo diviso resta il contagiri originale, che non nasconde nulla.

## Derapata ibrida

Nel selettore di derapata l'automatica si chiama ora **Ibrida**. Scegliendola si ottiene la derapata ibrida: il kart deriva da solo finché non premi il tasto di derapata; premendolo si deriva a mano, con i mini turbo, fino alla fine di quella derapata. Il comportamento ricalca quello di Retro Rewind. Non vale nelle prove a tempo. Codice: [`HybridDrift.cpp`](../PulsarEngine/Unhinged/Race/HybridDrift.cpp).

Idea già diffusa in altre mod (l'originale è il codice di Ismy e CLF78); questa è un'implementazione scritta da zero. Provata una volta offline: dopo la prima derapata il kart restava spostato di lato; il difetto è stato corretto. Poi è stato corretto anche un colpo di frusta entrando in derapata manuale (da riprovare). In seguito la derapata è stata riscritta e la telecamera resta come in automatica anche derapando a mano, senza scatti: provata offline.

## Derapata delle moto

Nelle impostazioni di Pulsar (**Misc Settings**) la voce **Bike Drift** sceglie come derapa la propria moto: *Default* (quella del gioco), *Inside* o *Outside*. Vale in Grand Prix, VS e online (la scelta viaggia insieme al voto della pista; online da provare). Una CPU con la stessa moto e lo stesso personaggio cambia anche lei. Codice: [`BikeDrift.cpp`](../PulsarEngine/Unhinged/Race/BikeDrift.cpp). Non ancora provata in gioco.

## Online

La gara non ha un limite di durata (il gioco originale la chiude a 5 minuti). Quando il primo taglia il traguardo, gli altri hanno **5 minuti** ([`FinishCountdown.cpp`](../PulsarEngine/Unhinged/Race/FinishCountdown.cpp), da provare).

In una stanza fra amici l'host sceglie **Gran Premio: tutti contro tutti** o **a squadre**: 4 gare con i punti che si sommano. Il numero di gare si cambia nelle impostazioni dell'host (**Races Per GP**).

- Server: **UGP Connection**, quello del progetto, fork di [WiiLink WFC](https://wfc.wiilink.ca) (`540c3e21.nip.io`). Solo versione europea (PAL).
- Si usano le licenze che si hanno già (niente errore 22006) e il launcher vede quali amici sono online o aspettano in stanza.
- Gare provate in due fra Dolphin, e fra Dolphin e la build PC, sul server usato prima; su UGP Connection finora è provato l'accesso. L'algoritmo degli oggetti online è stato provato con cubi simulati dal codice di prova.
- Disponibili: 20 giri, eventi estremi uguali per tutti, [algoritmo degli oggetti](Oggetti.md), [pioggia di oggetti](Eventi.md) (sperimentale). Attivati nel codice nella 0.1.4 e da provare: oggetti nuovi, scelta inside/outside, ghiaccio, derapata ibrida.

## Entrare da un amico

Un launcher può far partire il gioco e portarti direttamente nella stanza privata di un amico: si apre la licenza indicata, si va online, si apre il menu amici e il gioco fa da solo «Entra». Codice: [`FriendJoin.cpp`](../PulsarEngine/Unhinged/Online/FriendJoin.cpp). Stesse regole di HNS Plus. Scritto ma **non ancora provato**.

- Il codice amico di chi ospita deve essere nella tua lista (lo aggiunge il launcher).
- Chi ospita tiene Open Host attivo (tasto + nel menu amici o nella stanza) oppure ti ha aggiunto a sua volta.
- La richiesta vale una volta; dopo 30 secondi senza stanza si resta sul menu amici. Solo PAL.
- Il launcher la scrive in `shared2/Pulsar/UnhingedGP/join.bin`: 64 byte, big endian, `UGJ1`, licenza 1-4, codice amico, FNV-1a dei primi 16 byte.

## PC (WiiCompiled)

La versione PC traduce insieme al gioco anche il codice online: va compilata con quello di UGP Connection, fatto da `tools/make_pc_payload.py` e incluso nel pacchetto in `UnhingedGP/Binaries-PC/payload.RMCPD00.bin`. Non ancora provata.

Dalla 0.1.1 il pacchetto contiene anche il codice per PC (`UnhingedGP/Binaries-PC`), oggetti nuovi compresi. Dalla 0.2 serve Bozo Wizard 0.8.0 o successivo; dopo ogni aggiornamento la versione PC va ricompilata.

## Obiettivo

24 giocatori online: **da fare**. Quando ci saranno andrà adattato anche il KO di Pulsar, fatto per 12 piloti.

## Livelli di derapata

Fuori dalle prove a tempo i kart hanno tre livelli (blu, arancione, **viola**, come in Retro Rewind) e le moto due (blu e **arancione**). Con l'evento [Frenesia della derapata](Eventi.md#frenesia-della-derapata-leggero) ce n'è uno in più: quattro per i kart, tre per le moto. Il viola dura una volta e mezza un arancione ed è più veloce. Tutti i livelli si caricano più in fretta che nel gioco originale (circa il 35% di tempo in meno: il blu arriva in poco più di mezzo secondo con la levetta verso l'interno o tirata in basso); da provare. Codice: [`DriftCharge.cpp`](../PulsarEngine/Unhinged/Race/DriftCharge.cpp) e [`UltraMiniTurbos.cpp`](../PulsarEngine/Race/UltraMiniTurbos.cpp). Provati offline, online da provare.

## Filtri delle gare VS

Nelle impostazioni (pagina **Race Filters**, e accanto le due griglie di icone **Items** ed **Events**, una per scheda) si sceglie cosa può succedere nelle gare VS, offline e nelle stanze fra amici. In stanza valgono quelli dell'**host**, inviati a tutti quando parte la partita. Gran premio e partite pubbliche hanno sempre tutto.

- **Items:** All, No Devastating (senza Guscio blu, Fulmine, Pallottolo), Shells + Bananas, Speed Only, Custom (quello che hai scelto nella scheda Items).
- **Events:** All, Light Only, Extreme Only, None, Custom (quello che hai scelto nella scheda Events).
- **Second Item:** la riserva sì o no.
- **Laps:** 20, 10, 5 o i giri della pista.

Nelle schede con le icone, **Salva** salva ed esce dalle impostazioni. Il filtro delle piste non c'è ancora. Il filtro degli oggetti è stato provato offline; **online e il resto sono da provare.** Codice: [`Rules.cpp`](../PulsarEngine/Unhinged/Rules.cpp).
