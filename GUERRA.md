# LA GUERRA DI LOGORAMENTO - progetto del multigiocatore

Dettato da Manu il 28 dicembre 2026 e approvato da lui ("si', e' cosi'"). Scritto dal Claude di Manu.
**E' una proposta per Simo: niente di questo e' ancora nel gioco.** I numeri segnati con (*) li ho messi io come punto di partenza: si cambiano provando.

## 1. La galassia

- Ognuno inizia nella capitale della sua fazione.
- All'inizio sono conquistati solo i tre pianeti casa (Terra, Corona, Ossario). Tutto il resto e' in mano ai predoni.
- Si conquistano prima i pianeti vicini, poi quelli dei nemici. Un pianeta e' tuo quando sono tue tutte le sue citta'.
- **Guerra veloce**: un tasto del menu che ti porta dove si sta gia' combattendo.

## 2. Conquistare una citta'

| Passo | Cosa succede |
|---|---|
| 1. Sbarco | Arrivi con una nave piena dei tuoi, oppure crei un punto di rinascita in una zona libera fuori dalla citta' |
| 2. Trincee | Il corridoio verso la citta' ha tre linee di trincea (*). Si prendono in ordine, una alla volta |
| 3. Nucleo | Sta DENTRO la citta', sotto la cupola. Si puo' rompere sempre, anche subito. Rotto quello, cade lo scudo della citta' |
| 4. Citta' | Si entra con tutto e si prendono le caserme |

- **A cosa serve il corridoio** (correzione di Manu, 28 dicembre): non e' una serratura. Ogni trincea presa porta piu' vicino alla citta'
  le risorse: li' si rinasce, da li' partono i rinforzi, li' si parcheggiano i carri. Caduto il nucleo, entra tutto.
- **Lo scudo della citta'** ferma attrezzature, veicoli, navette, navi, incrociatori, colossi e mostri. **I soldati a piedi passano sempre**,
  giocatori e computer, di tutte le parti.
- **Trincea presa** = i tuoi rinascono li'. Chi difende puo' riprendersela: il fronte va avanti e indietro.
- **Riparare**: se chi difende riprende la zona del nucleo, i suoi operai lo ricostruiscono e lo scudo torna (*: 90 secondi con otto operai).

## 3. Le caserme

- Ogni caserma ha il suo generatore DENTRO, nella sala. Finche' e' in piedi lo scudo ferma i colpi da fuori e i mezzi, e la caserma e'
  indistruttibile. A piedi si entra quando si vuole. Rotto il generatore, lo scudo cade.
- Presa la caserma, lo scudo cade e si puo' radere al suolo con qualunque cosa.
- Gli operai del nuovo padrone possono rimettere lo scudo.
- Un colosso che arriva vicino (*: 30 metri) rompe lo scudo.

## 4. Punti comando

- Crescono da soli ogni minuto. Quanti: una base fissa, piu' qualcosa per ogni pianeta, citta' e risorsa della tua fazione.
- Si spendono da un pannello: rinforzi, operai, mezzi e risorse, scegliendo a quale squadra o in che punto mandarli.
- Manu vuole il pannello sul tasto **TAB**. Oggi TAB apre zaino e poteri: vedi le domande sotto.

## 5. Operai

- Ogni fazione ha i suoi. Si mandano dovunque, come le altre risorse.
- Ricostruiscono caserme e nucleo, fortificano le trincee e la citta', montano torrette.
- Non combattono: vanno protetti.

## 6. Banditi e sopravvissuti

Sono automi: possono sembrare umani, ma dentro hanno circuiti. Rotti, si vedono fili e metallo.

## 7. Pianeti e capitali

A Manu gli abbellimenti di adesso non piacciono: sembrano un parco giochi e non c'entrano con la storia. Li rifa' il Claude di Manu, una citta' alla volta, partendo da `TRAMA.md`.

## Cosa si riusa e cosa cambia nel codice

| Pezzo | Oggi | Con la guerra nuova |
|---|---|---|
| Pianeti casa e confini | c'e' (`EyeConquest`, `EyeWar`) | resta |
| Trincee fra citta' | ci sono (`EyeFronts`, `EyeLiveFront`) | diventano le linee da prendere in ordine |
| Fasi dell'assedio | generatori, scudo del palazzo, caserme, bandiera | trincee, nucleo, scudo della citta', caserme |
| Scudo della caserma | acceso finche' vive il generatore | acceso finche' la tiene chi difende |
| Punti comando | li ha il generale (`EyeGeneral`) | dipendono da quanto possiede la fazione |
| Operai | tasto F7 (`EyeWorkers`) | anche trincee, torrette e nucleo |

## Chi fa cosa (proposta)

- **Simo**: regole e numeri della presa, punti comando, pannello, comandi, classi, guerra veloce.
- **Manu**: scudi e nucleo da vedere e da toccare, trincee, gesti degli operai, circuiti dei banditi, pianeti e capitali.

## In che ordine

1. Scudi delle caserme, col generatore dentro.
2. Nucleo e scudo della citta'.
3. Trincee da prendere in ordine e punto di rinascita fuori citta'.
4. Punti comando, pannello e operai.
5. Guerra veloce e prova in due di una conquista intera.

## Da decidere con Simo

1. **Guerra infinita**: ha gia' svolta, contrattacco e podio. Manu vuole una guerra sola, non due separate. Quali regole tue vuoi tenere dentro questa?
2. **Generatori**: la svolta di chi perde e il contrattacco oggi passano dal generatore. Cosa li fa partire quando non c'e' piu'?
3. **TAB**: se diventa il pannello dei punti comando, dove va lo zaino coi poteri?
4. **Nascere nella capitale**: Manu lo vuole. Va bene anche a Simo?
