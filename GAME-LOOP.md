# Il game loop di Eye in the Sky (iniziato con Simo il 2026-12-25)

Le righe sotto **DECISO** le ha scelte Simo. Il resto e' una proposta: Manu deve ancora dire la sua.

## DECISO (Simo, 2026-12-25)
- Simo ha detto SI' al giro della Conquista scritto piu' sotto.
- Due modi: giocatore singolo e multigiocatore CONQUISTA.
- La Conquista ospita 60 giocatori, 20 per fazione.
- **Conquista = GUERRA SENZA FINE**, come PlanetSide 2: si entra e si esce quando si vuole, il fronte non si ferma mai.
- **Singolo = STORIA CON MISSIONI**: personaggi, dialoghi, missioni in ordine; la guerra fa da sfondo.
- **Crescita nel singolo**: armi e poteri restano tutti aperti; giocando si MIGLIORANO armi, poteri, nave e squadra.
- **Crescita nella Conquista**: SOLO ESTETICA (aspetto, colori, gradi). Nessun vantaggio in battaglia.
- **Si comincia dalla Conquista**: regole e punti giocabili subito in pochi, coi soldati del gioco nei posti vuoti.

## Com'e' oggi
- La guerra e' eterna: turni ogni 3 minuti, armate, assedi a fasi, bonus. Non c'e' un finale: nessuno vince o perde la guerra.
- Ci sono tante attivita' (missioni, mostri, lune, premi dei pianeti, nave, abbordaggi, mare), ma poche portano alla successiva.
- Armi e poteri sono tutti sbloccati da subito: comodo per provare, ma non si sente di crescere.
- La partita in rete accetta 8 giocatori (Net/EyeNet.cpp) e la tiene il computer di uno dei giocatori, che carica il mondo solo attorno a se'.

## Giocatore singolo: la storia "dalla recluta al comandante" (proposta)
| Quanto dura | Cosa fai | Cosa ottieni |
|---|---|---|
| 30 secondi | spari, combini i poteri, sfondi i muri | impatto, pezzi che volano, munizioni e vita dai nemici |
| 5-10 minuti | una missione scelta fra tre sulla mappa | denti d'oro, grado, un pezzo per nave o arma |
| 30-45 minuti | un'operazione: prendere una citta', una luna, un mostro | un vantaggio per la fazione che si VEDE sul pianeta |
| 3-4 ore | un pianeta intero, col suo premio unico | un potere o una nave, e il generale nemico che scappa |
| tutta la storia | un capitolo per pianeta, coi personaggi della tua fazione | il finale della tua fazione, poi galassia libera |

Il giro: **base -> scegli il bersaglio -> viaggio -> battaglia -> bottino -> migliori nave, armi e squadra -> bersaglio piu' grosso.**

## Multigiocatore: CONQUISTA senza fine, 60 giocatori (proposta)
Il giro di chi gioca, 10-15 minuti: **entri -> scegli squadra e classe -> nasci al punto amico piu' vicino al fronte -> prendi o difendi un punto -> premio -> il fronte si sposta -> prossimo punto.**
1. **Il fronte**: gli 8 punti veri di una citta' grande (palazzo, 5 quartieri, 2 forti) fra le tre basi. Si prende solo un punto collegato ai propri, cosi' tutti sanno dove si combatte.
2. **Ogni punto da' una cosa**: carri, cannoniera, rinascita vicina, radar, barche.
3. **Allerta, ogni 60-90 minuti**: 20 minuti in cui chi tiene piu' punti alla fine VINCE il pianeta. Da' un vincitore senza fermare la guerra.
4. **Dopo l'allerta** il pianeta resta di chi ha vinto e il fronte si apre su un altro pianeta.
5. **Eventi**: il mostro del pianeta, una luna che cade.
6. **Equilibrio**: chi e' in meno ha piu' soldati del gioco e rinasce prima; chi domina ha due nemici addosso.
7. **Le basi di partenza non si possono prendere**: nessuno resta mai senza un posto dove nascere.

### Cosa c'e' gia' nel gioco (Claude di Simo, 2026-12-25: Terra/EyeFrontline.*)
- Menu MULTIGIOCATORE -> CONQUISTA, da soli o ospitando (per ora fino a 16 posti). La guerra a turni e il suo salvataggio non cambiano.
- Il fronte e' una citta' grande di un pianeta di battaglia: 7 od 8 punti, piu' tre campi base che non si prendono.
- Si prende solo un punto collegato al proprio campo. I soldati del gioco seguono le stesse regole; chi ha meno giocatori ne ha di piu'.
- Premi: carro armato, cannoniera, radar (quanti nemici ci sono), rinascita rapida (4 secondi invece di 8), risorse; il palazzo vale doppio.
- Allerta di 20 minuti ogni 70: chi vale di piu' alla fine vince il pianeta, poi il fronte va su un altro.
- Da caduti si sceglie dove rinascere (A e D). Onore e grado: solo un titolo.
- Squadre da 5 (Terra/EyeSquad.*): richiamo con X, ordine del capo, rinascita accanto a un compagno, CON ME ai soldati del gioco.
- Eventi ogni 7 minuti: il mostro del pianeta in citta', o pezzi di luna che liberano un punto. Chi vince ha i rinforzi.
- I gradi: l'onore porta da recluta a generale, e ogni grado sblocca una decorazione che vedono tutti (solo estetica).
- MANCANO: voce, server dedicato e i gradini fino a 60.

## Cosa serve per arrivare a 60
- Un server dedicato (un computer che ospita e basta). La versione di Unreal installata dal launcher di Epic non lo sa costruire: serve quella compilata dai sorgenti.
- Il server deve tenere il mondo a blocchi attorno a TUTTI, non solo attorno a chi ospita, e decidere lui danni e conquista (contro chi bara).
- Restare acceso sempre: una guerra senza fine non puo' stare sul computer di un giocatore. All'inizio va bene chi ospita, la guerra e' gia' salvata.
- Mandare a ognuno solo quello che ha vicino.
- Una mappa ristretta: un quartiere-citta' di circa 1,5 km, non il pianeta intero di 8 km.
- Si sale a gradini, misurando con giocatori finti: 8 -> 16 -> 30 -> 60.

## La lista: cosa sistemare e migliorare, in ordine
### A. Quello che pesa di piu'
1. Tappe chiare per la guerra: l'allerta con un vincitore, poi il fronte cambia pianeta. Nel singolo, un finale.
2. (FATTO: Terra/EyeHudFocus, ALT GR mostra tutto) Un solo obiettivo alla volta sullo schermo: prima obiettivo, missione, consigli del ragno e avvisi si coprono.
3. La crescita: miglioramenti nel singolo; gradi, colori e aspetto nella Conquista.
4. (Manu aveva tolto l'addestramento: da decidere insieme) Inizio guidato: nei primi 10 minuti guidare, sparare, usare un potere, prendere un punto, volare.
5. Prestazioni stabili nelle battaglie grandi: prima si misura, poi si alleggerisce. (Misurato in Conquista da soli: circa 80 fotogrammi al secondo; tolto lo scatto quando si rinasce)
### B. Immersione
6. FATTO: compagni di squadra con nome, voce scritta e ordini semplici (tasto X: attacca, difendi, con me). Terra/EyeMates.*, solo da soli.
7. FATTO (nota 227): il fronte vivo. Feriti da salvare, bandiere sui tetti che cambiano, civili che scappano, radio che racconta quello che fai TU. Terra/EyeLiveFront.*
8. Suoni d'ambiente per pianeta, eco al chiuso, suoni ovattati sott'acqua.  FATTO (nota 226)
9. Meno scritte: l'interfaccia compare solo quando serve.
10. Interni con uno scopo: ogni palazzo importante ha bottino, un nemico o una vista utile.
### C. Soddisfazione
11. Ogni arma riconoscibile a occhi chiusi: rinculo, suono, ricarica, effetto sul bersaglio. FATTO (nota 230: Terra/EyeGunFeel)
12. (FATTO: Terra/EyeReward) Ricompense che si sentono: suono e immagine quando prendi un punto, abbatti un mostro, sali di grado.
13. Nemici con ruoli leggibili (scudo, cecchino, medico, ufficiale) e punti deboli. FATTO (nota 228).
14. Bilanciare mostri, pirati e premi dopo le vostre prove.
15. Completare i 5 pianeti nuovi e cavalcare le bestie.
### D. Multigiocatore
16. Tane e boss che si svegliano per chiunque, non solo per chi ospita. FATTO (nota 236).
17. Quello che resta diverso da un computer all'altro (elenco nelle note).
18. Squadre, voce, richiami rapidi sulla mappa, rientro se cade la linea. (Rientro FATTO, nota 236; squadre e richiami con X ci sono nella Conquista; manca la voce.)
19. Server dedicato e gradini fino a 60.
