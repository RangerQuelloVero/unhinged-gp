# Registro delle modifiche

Le più recenti in alto.

## 0.3.6 (beta di prova), 02/01/2027

Niente è ancora stato provato in gioco. Resta il difetto della 0.3.5 sugli oggetti presi online da più giocatori.

- [Oggetti](Oggetti.md): oltre al distacco dal 1° ora conta un po' la posizione rispetto a quanti corrono: l'ultimo riceve qualcosa in più di quanto dice il suo distacco, il 2° un po' meno.
- Corretto il fungo a ripetizione online: dopo 16 scatole il gioco originale ne dava uno ogni due, dopo 21 sempre.
- Finale a sorpresa: nelle gare da 20 o 10 giri il contagiri sparisce al penultimo giro mostrato e la gara può continuare da 0 a 5 giri in più, con al massimo 2 eventi extra.
- [Eventi](Eventi.md): a volte un evento leggero arriva in coppia con un altro (Frenesia della derapata più Pioggia di oggetti o Orda). Gli estremi restano sempre da soli.
- [Boo](Oggetti-nuovi.md#boo-23): da fantasma il fuoristrada non rallenta e il Fulmine non ha effetto.
- Il Pallottolo Bill raccoglie il secondo oggetto dalle scatole che attraversa.
- [Gusci stradali](Oggetti-nuovi.md): tenendo indietro la levetta partono al contrario; il Guscio funghi lascia il primo fungo più lontano.
- In 4:3 il contagiri e il loghetto dell'evento stanno di nuovo nello schermo.

## 0.3.5, 01/01/2027

Versione predefinita per tutti: contiene anche le novità delle beta 0.3.3 e 0.3.4. Giocata online con i kart nella seconda memoria. Difetto noto: online un oggetto raccolto può risultare preso da più giocatori, e alcune collisioni arrivano in ritardo.

- Corretto il crash su Wii e Wii U quando viene lanciato un guscio stradale (in Dolphin non succedeva). Provato su Wii U: 8 giri senza crash, ma non è confermato che in quella gara sia comparso un guscio stradale.
- Corretta la disconnessione di tutti dalle gare online intorno a 5:56 di cronometro: era un limite del gioco di 6 minuti. Le gare online ora finiscono.
- Corretta la ricarica della derapata: era veloce con la levetta verso l'esterno della curva invece che verso l'interno (kart e moto). Da provare.
- [Derapata ibrida](Gare-e-online.md): il passaggio fra automatica e manuale ora funziona come in Retro Rewind ([rr-pulsar](https://github.com/Retro-Rewind-Team/rr-pulsar), GPL-3.0). Da provare.
- Nebbia: si vede circa 1 metro più lontano, e le bolle scudo ora spariscono nella foschia come il resto. Da provare.
- Per giocare online tutti nella stanza devono avere questa stessa versione.

## 0.3.4 (beta di prova), 01/01/2027

- Corretto un altro crash della stessa famiglia di quello della pioggia di oggetti: compariva un oggetto il cui proprietario non ha più i dati del kart (lettura non valida 0x48, PC 0x80591434). Da provare.
- Corrette le disconnessioni online con tanti oggetti in pista (pioggia di oggetti): gli eventi che non entrano nel pacchetto ora aspettano il successivo, così gli altri non espellono più chi li manda. Da provare.
- Per giocare online tutti nella stanza devono avere questa stessa versione.

## 0.3.3 (beta di prova), 01/01/2027

- Corretto un blocco del gioco sul Bosco degli Aceri con le piste preparate per le [comete](Eventi.md#pioggia-di-comete-estremo). Nelle gare con le comete quella pista perde le foglie che si sollevano da terra. Provato in Dolphin.
- Circa 0,6 MB di MEM1 in più in ogni gara: le immagini dei Mii stanno in MEM2. Altri 0,13 MB quando la pioggia di oggetti non è prevista. Vedi [Memoria](Sviluppo.md#memoria). Provato in Dolphin.
- La bolla scudo viene calcolata una volta sola e non a ogni fotogramma: la pioggia di oggetti pesa molto meno sul processore. Provato in Dolphin.
- Le piste preparate per le comete non contengono più i modelli di Goomba e Koopa finché i loro eventi sono spenti.
- Gli effetti del fuoco delle comete si caricano solo nelle gare in cui l'evento è previsto: meno memoria usata nelle altre. Provato in Dolphin.
- Altri 3,2 MB di MEM1 liberi: i modelli dei kart stanno in MEM2. In Dolphin nessuna differenza importante; su una Wii vera, dove MEM2 è più lenta, **non è ancora stato provato**. Online provato solo su un server locale, con 2-4 kart.
- Per giocare online tutti nella stanza devono avere questa stessa versione.

## 0.3.2 (beta), 01/01/2027

- Corretto un crash con la pioggia di oggetti, quando compariva un oggetto (per esempio un guscio) lasciato da un kart senza illuminazione (lettura non valida, PC 0x80560814). Da provare.
- [Derapate](Gare-e-online.md#livelli-di-derapata) più veloci da caricare, dal primo livello in poi (circa il 35% di tempo in meno), fuori dalle prove a tempo. La ricarica veloce vale anche con la levetta tirata in basso, non solo verso l'interno della curva. Da provare.
- Corretto il crash all'apertura del menu online quando si salta la scelta della licenza («Entra subito online») e il Mii della licenza non è più nella console: ora il gioco si avvia normalmente e lascia scegliere un Mii. Da provare.

## 0.3.1 (beta), 01/01/2027

- [Entrare da un amico](Gare-e-online.md) direttamente dal launcher, da provare.

## 0.3 (beta), 31/12/2026

- Corretto il salvataggio delle impostazioni, che non veniva mai scritto (e portava all'errore della memoria di sistema Wii).
- [Filtri delle gare VS](Gare-e-online.md#filtri-delle-gare-vs): oggetti ed eventi dalle icone, secondo oggetto e giri, anche nelle stanze fra amici. Online da provare.
- Due nuovi [gusci stradali](Oggetti-nuovi.md#gusci-stradali-24-e-25): seguono il percorso della pista e lasciano sparsi banane (giallo) o funghi (rosa). Primo prototipo, da provare.
- Tolto l'evento **Kamek**: instabile.
- [Secondo oggetto](Oggetti.md#secondo-oggetto-riserva) di riserva, come in Mario Kart 8 Deluxe. Da provare.
- Meno memoria usata: gli [eventi](Eventi.md#come-vengono-distribuiti) della gara si decidono al caricamento, e le comete si caricano solo se servono. Gli eventi si ripetono molto meno. Da provare.
- Nuovo oggetto [Boo](Oggetti-nuovi.md#boo-23): ruba a un rivale l'oggetto più adatto alla tua posizione e per 7-10 secondi (di più se sei avanti) sei un fantasma, semitrasparente per te, invisibile agli altri e attraversato da tutto.
- L'evento Ghiaccio diventa [Bufera](Eventi.md#bufera-estremo): cielo bianco e neve nel vento, gusci più lenti, banane e false scatole che scivolano. Da provare.
- [Eventi più frequenti](Eventi.md#come-vengono-distribuiti): 4 o 5 per gara (1 volta su 20 sono 6), di cui 2 o 3 estremi, con pause di circa 2 giri. Da provare.
- Nuovo evento estremo [Tornado](Eventi.md#tornado-estremo): cielo grigio, foschia e raffiche di vento che spostano i kart. Primo prototipo, da provare.
- [Bolla scudo](Oggetti-nuovi.md): ora si vede, come sfera semitrasparente attorno al pilota, e cade durante la pioggia di oggetti. Da provare.
- [Calamako](Oggetti.md#calamako) rivisto: oltre a sporcare, finché dura l'inchiostro toglie dal 5 al 10% ad alcune statistiche scelte a caso. Da provare.
- Impostazioni di Pulsar tolte: **CT Layout**, **Draggable Blues**, **Speedometer Fractional** e **Allow Mii Heads**. Restano ai valori normali anche per chi ne aveva salvato un altro; le teste Mii sulla minimappa seguono la scelta di ogni giocatore, anche nelle stanze fra amici. Da provare.
- Nuovo evento [Orda di Goomba](Eventi.md#orda-di-goomba-leggero): gruppi di Goomba che attraversano la strada. Per ora spento: blocca il gioco alla gara successiva.
- Tolte le gare Online TT (OTT): niente pagina **OnlineTT Settings** nelle impostazioni e niente pulsante nella scelta delle gare online. Chi l'aveva attivata non la avvia più. Da provare.
- [Pioggia di oggetti](Eventi.md#pioggia-di-oggetti-leggero) molto più fitta, anche online, con quasi tutti gli oggetti della ruota; non si ferma più quando la pista è piena. Da provare.
- Pallottolo Bill, Fulmine, Calamako, POW, Mega e Fungo d'oro ora restano a terra e, se li tocchi, si attivano. Da provare.
- Evento [Ghiaccio](Eventi.md#bufera-estremo): meno aderenza in derapata (da 0,3 a 0,2). Da provare.
- Nuova categoria di oggetti [Casuale](Oggetti.md) (Nuvola Fulmine e Sfera casuale), 8% a qualsiasi distanza. Da provare.
- La [Nuvola Fulmine](Oggetti.md#nuvola-fulmine) dà Mega o Fulmine secondo la posizione: più sei indietro, più è probabile il Mega. Da provare.
- [Derapate](Gare-e-online.md#livelli-di-derapata) con un livello in più: viola per i kart, arancione per le moto. Provate offline, online da provare.
- Nuovo evento leggero [Frenesia della derapata](Eventi.md#frenesia-della-derapata-leggero): le derapate si caricano 3 volte più in fretta e hanno un livello in più. Provata offline, online da provare.
- [Derapata ibrida](Gare-e-online.md) riscritta sul comportamento di Retro Rewind: l'automatica non scivola più di lato e il passaggio alla derapata a mano avviene appena premi il tasto. La telecamera resta come in automatica anche derapando a mano, senza scatto a fine derapata. Da provare.

## 0.2 (beta), 31/12/2026

- La mod ora gioca online sul server del progetto, **UGP Connection**, installato su una VM propria: non serve più una licenza nuova. Tutti vanno aggiornati: chi ha una versione precedente è su un altro server. La versione PC va compilata con Bozo Wizard 0.8.0 o successivo.

## 0.1.6 (beta), 30/12/2026

- Online la gara non ha più limiti di durata e non si chiude quando resta un solo pilota: dal primo arrivo parte un conto alla rovescia di 5 minuti.
## 0.1.5 (beta), 30/12/2026

- Corretto il crash a inizio gara nella versione WiiCompiled fatta da Bozo Wizard.
- Nelle stanze fra amici le gare si chiamano Gran Premio: tutti contro tutti o a squadre.

## 0.1.4 (beta), 30/12/2026

- Nuovo evento estremo [Ghiaccio](Eventi.md), da provare.
- Nuovo evento leggero [Kamek](Eventi.md), prototipo con le forme Goomba e Koopa, da provare.
- [Derapata ibrida](Gare-e-online.md) al posto dell'automatica, da provare.
- Impostazione [Bike Drift](Gare-e-online.md): moto inside o outside, da provare.
- Online: attivati anche oggetti nuovi e scelta inside/outside, da provare.

## 0.1.3 (beta), 30/12/2026

- La [pioggia di oggetti](Eventi.md) c'è anche online (sperimentale).

## 0.1.2 (beta), 30/12/2026

- Il [nuovo algoritmo degli oggetti](Oggetti.md) vale anche online, con gli oggetti originali.
- Build di prova online (`-OnlineTest`): eventi forzabili, registro delle posizioni, [pioggia di oggetti](Eventi.md) sul percorso.

## 0.1.1 (beta), 30/12/2026

- La build [PC (WiiCompiled)](Gare-e-online.md) ha anche gli oggetti nuovi ed è inclusa nel pacchetto.
- La tabella degli oggetti nuovi non viene più riscritta mentre il gioco gira.

## 0.1.0 (beta), 30/12/2026

### Oggetti
- Nuovo [algoritmo a fasce di distanza](Oggetti.md).
- Due [oggetti nuovi](Oggetti-nuovi.md): sfera casuale e bolla scudo.

### Eventi
- Sistema di [eventi casuali](Eventi.md) con due intensità, pause e loghetto.
- Nebbia, pioggia di oggetti e pioggia di comete (le comete non sono nel pacchetto distribuito).

### Gare e online
- Gare da [20 giri](Gare-e-online.md).
- Online, con eventi uguali per tutti.

### Sviluppo
- Modalità sviluppo (`tools/dev.py`), build per PC, pacchetto di rilascio.
