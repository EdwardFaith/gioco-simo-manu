# I 15 pianeti di Eye in the Sky

## LE CITTA' INFINITE (deciso da Manu il 2026-12-20: vale piu' di quello che c'e' scritto sotto)
- **Ogni pianeta e' UNA citta' sola** che lo copre tutto, costruita da una civilta' e gia' distrutta dalla guerra eterna.
- Il clima, i nemici e gli obiettivi decisi con Simo (sotto) restano: si vedono dove la citta' e' **crollata** (dune, neve,
  boschi, crateri sopra le strade), sulle montagne e nei mari, che coprono quartieri affondati.
- Le vecchie citta' (3-9 per pianeta) sono i **DISTRETTI di guerra** della citta' infinita: caserme, governo, conquista e
  mappa della guerra funzionano come prima.
- **Chi ha costruito** la citta' non cambia mai; **chi la comanda** cambia con la guerra. Le capitali sono intere e nello stile
  della fazione che ci vive.

| N | Pianeta | Chi l'ha costruita | Che cosa l'ha distrutta, e come si presenta |
|---|---|---|---|
| 0 | TERRA | Rossi (CASA) | Le bombe: cemento sotto la cenere, funghi e boschi nei quartieri crollati |
| 1 | RUGGINE | Rossi | Le tempeste di sabbia: lamiera e mattoni arrugginiti, canyon che tagliano i viali |
| 2 | GRAN BANDA | Verdi | La giungla luminosa: torri d'ossa e funghi, sotto le isole sospese |
| 3 | CORONA | Oro (CASA) | Il deserto d'oro: guglie spezzate, anelli caduti, oasi |
| 4 | GELO | Oro | Il ghiaccio: guglie di marmo e ghiaccio sotto la neve, geyser |
| 5 | VELO | Verdi | La palude tossica: quartieri mezzi affondati nel fango giallo |
| 6 | BRACE | Rossi | I vulcani: cemento annerito, fiumi di lava fra i palazzi |
| 7 | SELVA | Verdi | La foresta: torri d'ossa e di corteccia, alberi-mondo che bucano le strade |
| 8 | OSSARIO | Verdi (CASA) | La fame: l'alveare di ossa e carne, scheletri di giganti sopra i tetti |
| 9 | ABISSO | Oro | Il mare: quasi tutta affondata, le guglie spuntano dall'acqua |
| 10 | FORGIA | Rossi | Le sue stesse fabbriche: lamiera, mattoni, crateri |
| 11 | MIRAGGIO | Oro | Il deserto di vetro: guglie fuse dal calore |
| 12 | TEMPESTA | Rossi | La pioggia senza fine: lamiere e cemento scuro |
| 13 | CINERARIA | Verdi | La cenere: torri d'ossa in mezzo alle ceneri |
| 14 | AURORA | Oro | Il gelo: marmo e ghiaccio sotto le aurore |

**I grandi scenari** (chiesti da Manu il 2026-12-27): ogni civilta' ha i suoi quattro monumenti sparsi per la citta', un pezzo grande agli
incroci, e sopra le citta' dei Fedeli le isole sospese (`Terra/EyeTerraGenScenes.cpp`).

Nel codice: `CityStyle` (chi l'ha costruita), `SprawlLot` (i lotti), `Terra/EyeTerraGenCity.cpp` (palazzi, rovine, strade).

---

# Le scelte pianeta per pianeta (decise con Simo)

Ogni pianeta e' una mappa finita di 8x8 km che si avvolge (si fa il giro come su una palla), col mare al bordo.
Qui sotto le scelte dell'utente, pianeta per pianeta. Quando un pianeta e' "DECISO" si puo' implementare.

## REGOLE DI TUTTI I PIANETI (decise 2026-12-18)
- Su OGNI pianeta c'e' una guerra continua fra le tre fazioni.
- Tre pianeti sono le CASE (spawn) delle fazioni: TERRA = Seguaci dell'Occhio, CORONA = Fedeli, OSSARIO = Fnord.
  Su una casa puo' sbarcare liberamente solo la sua fazione: le altre devono prima SOPRAVVIVERE A UN'IMBOSCATA
  di navi della fazione padrona (in orbita), poi possono scendere.
- Gli altri 7 pianeti sono CAMPI DI BATTAGLIA A TRE FRONTI (come PlanetSide 2): si conquistano le roccaforti nemiche
  e si distruggono le basi strategiche per prendere il controllo del pianeta.
- Ogni fazione ha veicoli unici e armi uniche, ma piu' o meno tutte possono fare tutto (equilibrio).

## 0 - TERRA (pianeta di casa) - DECISO 2026-12-18
- Ambienti: citta' in rovina (palazzi, fabbriche della Edward Industries), foreste e colline cupe fuori dalle citta'.
- Nemici: banditi (covi e strade), droni dell'Occhio (sorveglianza volante che chiama rinforzi).
- Obiettivo: costruire la nave (raccogliere pezzi e materiali per finirla e partire).
- Clima: pioggia quasi sempre (cielo grigio pesante, asfalto bagnato e pozzanghere), ogni tanto temporali con lampi e tuoni.
- Le citta' sono CITTA' RIBELLI dei Seguaci dell'Occhio. Le altre fazioni (dopo l'imboscata in orbita) vengono su
  Terra per PORRE FINE ALLA RIBELLIONE: assaltano le citta' ribelli.

## 1 - RUGGINE (il pianeta rosso) - DECISO 2026-12-18 (campo di battaglia a tre fronti)
- Ambienti: crateri (rottami e minerali), canyon rossi (gole strette, agguati).
- Nemici: macchine selvatiche (branchi di robot), predoni di rottami (con veicoli), torrette antiche (vicino ai tesori),
  vermi delle sabbie (enormi, escono dal terreno).
- Obiettivo: la FABBRICA PERDUTA, da trovare e riaccendere: produce armi.
- Clima: tempeste di sabbia che riducono SOLO la visibilita' (non rovinano nave o armi).

## 2 - GRAN BANDA (il gigante a bande) - DECISO 2026-12-18 (campo di battaglia a tre fronti)
- Ambienti: isole sospese (rocce che galleggiano, si raggiungono volando) e, SOTTO le nubi, una giungla
  bioluminescente fitta e selvaggia (tipo Pandora: piante luminose, alberi enormi, liane).
- Nemici: bestie giganti (grandi come navi, si abbattono in gruppo).
- Obiettivo: le TORRI DI GAS da conquistare (estraggono il carburante).
- Unico: la giungla si TAGLIA con le armi da taglio e PRENDE FUOCO con le armi incendiarie;
  si possono CAVALCARE le bestie domate.

## 3 - CORONA (CASA DEI FEDELI, il gigante con gli anelli) - DECISO 2026-12-18
- Ambienti: deserti d'oro, la citta'-cattedrale (capitale dei Fedeli: torri, templi, mura bianche e oro),
  miniere d'oro (scavi a cielo aperto e gallerie), oasi (laghi e giardini intorno ai templi).
- Difese/nemici oltre ai soldati Fedeli: guardiani d'oro (statue-robot dei templi), inquisitori (Fedeli d'elite che
  cacciano gli intrusi), bestie del deserto (scorpioni e serpenti giganti).
- Per le altre fazioni (dopo l'imboscata in orbita): ASSEDIARE LA CAPITALE (grandi assalti per entrare nella citta').
- Clima/unico: anelli enormi nel cielo (solo visivo).

## 4 - GELO (il pianeta di ghiaccio) - DECISO 2026-12-18 (campo di battaglia a tre fronti)
- Ambienti: distese di ghiaccio (piane bianche, laghi ghiacciati), caverne di ghiaccio (gallerie blu sotto la
  superficie), vulcani di ghiaccio (geyser di vapore e ghiaccio).
- Nemici: yeti/bestie del gelo (grandi e forti), congelati (soldati morti nel ghiaccio che si risvegliano).
- Obiettivo: CRISTALLI DI ENERGIA da estrarre (alimentano armi e navi).
- Clima/unico: il FREDDO FA MALE (lontano dal calore perdi vita: fuochi o tute); il GHIACCIO SI ROMPE sotto il peso;
  aurore di notte (visivo).

## 5 - VELO (sempre coperto da nubi gialle) - DECISO 2026-12-18 (campo di battaglia a tre fronti)
- Ambienti: paludi gialle (acqua torbida, gas, alberi marci), rovine sommerse (citta' antiche affondate nel fango).
- Nemici: piante vive (carnivore, afferrano e mordono), la regina dell'alveare (boss enorme), mutati dal gas
  (umani deformati dall'aria tossica).
- Obiettivo: CONQUISTARE IL PIANETA per aprire rotte commerciali e rifornimenti per il fronte (chi lo tiene ha
  rifornimenti/commercio migliori).
- Clima/unico: ARIA TOSSICA (senza maschera o filtri perdi vita); GAS ESPLOSIVO (sacche che saltano col fuoco).

## 6 - BRACE (il piu' vicino all'Occhio) - DECISO 2026-12-18 (campo di battaglia a tre fronti)
- Ambienti: fiumi di lava fra rocce nere, campi di cenere (pianure grigie bruciate), vulcani attivi.
- Nemici: creature di fuoco (bestie di magma), salamandre (lucertole veloci che nuotano nella lava).
- Obiettivo: IL CUORE DEL VULCANO, una fonte di energia enorme al centro del pianeta.
- Clima/unico: CALDO ESTREMO (senza ombra o tuta perdi vita); ERUZIONI (lapilli e colate che cambiano la mappa);
  la LAVA SCIOGLIE I BLOCCHI che tocca; cielo rosso con l'Occhio enorme e vicino.

## 7 - SELVA (nuovo) - DECISO 2026-12-18 (campo di battaglia a tre fronti)
- Ambienti: foreste di occhi (alberi con occhi che seguono chi passa), alberi-mondo (alberi enormi con villaggi e basi
  sui rami).
- Nemici: tribu' della foresta (nativi che difendono i templi), guardiani dei templi (costrutti antichi).
- Obiettivo: IL TEMPIO DELL'OCCHIO al centro, da raggiungere per un potere/segreto.
- Unico: LA FORESTA TI OSSERVA (gli alberi-occhio rivelano ai nemici dove sei); RICRESCITA (la foresta tagliata o
  bruciata ricresce col tempo).

## 8 - OSSARIO (CASA DEGLI FNORD, cimitero di giganti) - DECISO 2026-12-18
- Ambienti: scheletri giganti (costole e crani come montagne, ci si entra), l'ALVEARE FNORD (capitale: nido
  insettoide scavato nelle ossa), mari di carne (paludi vive di carne e vene), pianure d'ossa.
- Difese/nemici oltre ai soldati Fnord: sciami (alleati degli Fnord), Fnord giganti (guardie del nido), larve
  (piccole e tante, escono dal terreno).
- Per le altre fazioni (dopo l'imboscata in orbita): UCCIDERE LA REGINA (raid fino al centro del nido).
- Clima/unico: aria pesante (nebbia densa, odore di morte: visivo e suoni); TERRENO VIVO (il suolo di carne si muove
  e ricresce).

## 9 - ABISSO (nuovo, pianeta-mare) - DECISO 2026-12-18 (campo di battaglia a tre fronti)
- Ambienti: isole di corallo (arcipelaghi, spiagge, scogliere), fondali (sott'acqua: alghe, grotte, luci),
  citta' galleggianti (piattaforme e chiatte unite), fosse abissali (buchi profondissimi e bui).
- Nemici: macchine sommerse (robot antichi), mostri marini (affondano navi e veicoli), pirati del mare (barche veloci).
- Obiettivo: IL RISVEGLIO - qualcosa di enorme dorme nella fossa: fermarlo o usarlo.
- Clima/unico: tempeste marine (onde enormi, pioggia); SI VA SOTT'ACQUA (nuoto, ossigeno, veicoli subacquei);
  MAREE (l'acqua sale e scende, copre e scopre le isole); VEICOLI NAVALI di fazione (barche e sottomarini).

## COMMERCIO (deciso 2026-12-18)
- Si commercia SOLO sul pianeta casa della propria fazione o su un pianeta che la propria fazione ha conquistato.

## LE LUNE (chieste da Simo, 2026-12-23)
- Le 25 lune sono mappe piccole (2 km che si avvolgono), senza aria (cielo nero anche di giorno), gravita' da 1/6 a 1/3 della Terra.
- Al centro di ognuna c'e' una base coi quattro motori: via la guarnigione, dodici secondi li', e la luna e' della fazione. Le lune dei tre pianeti-casa
  nascono della loro fazione, le altre di nessuno.
- Bonus (uno per luna, Terra/EyeMoons.h): +80 armate a turno, +40 risorse a turno, RADAR, FABBRICA DI CARRI, HANGAR, OSPEDALE.
- Al quadro di comando (F) la luna si GUIDA: si sceglie il punto sul suo pianeta, SPAZIO, e in 45 secondi cade (si corregge ancora coi tasti).
  Cratere di 400 m di diametro, palazzi rasi al suolo, citta' colpita senza mura, scudi e caserme (quelle nella conca). La luna non c'e' piu', col suo bonus,
  fino a una guerra nuova. Le tre capitali hanno lo scudo: li' non cade.
- I NEMICI (2026-12-24): le fazioni senza giocatori prendono le lune sopra i pianeti dove hanno citta'. Su quelle dei giocatori SBARCANO: due minuti di avviso,
  chi va alla base e uccide gli assalitori la tiene. Dal turno 6, di rado, ne fanno cadere una su una citta' nemica con 90 secondi di preavviso:
  chi ne prende la base mentre cade ne ha i comandi e la puo' deviare. Dopo 10 lune cadute i nemici smettono di lanciarle.

## I MOSTRI GIGANTI (2026-12-25, Terra/EyeBeast.*)
- RUGGINE: IL TARLO DELLA GUERRA (il verme delle sabbie, 75 m). Viaggia sotto terra e sente i PASSI: chi sta fermo o cammina piano non viene trovato. Salta fuori dove ti ha
  sentito, o si alza come una torre e sputa massi. Punto debole: la gola, quando apre la bocca.
- GELO: PAZIENTE ZERO (lo yeti, 18 m). Pugni a terra con la crepa di ghiaccio, massi, la carica: se sbatte in un palazzo resta stordito. Punto debole: il cuore nel petto, gli occhi.
- BRACE: LA FEBBRE (la salamandra, 45 m). Soffio di fuoco (poi riprende fiato), frustata di coda, palle di lava. Punto debole: la gola, la lava sulla schiena, gli occhi.
- Ne arriva uno circa 70 secondi dopo che qualcuno e' a terra; abbattuto, il prossimo dopo 7 minuti. Premio a tutti i vicini: 120 denti, 80 risorse.
- ABISSO: IL DILUVIO (il leviatano, 70 m). Vive solo in mare: salta da un'acqua all'altra passandoti sopra, o si alza e spazza la riva con un getto. Lontano dal mare
  sei al sicuro. Punto debole: la gola.
- SELVA: IL CUSTODE DELL'EDEN (il guardiano del tempio, 18 m). Pugni, il raggio dell'occhio (poi resta accecato), le radici tre volte sotto i piedi. Punto debole: l'occhio, il cuore di linfa.
- VELO: LA MADRE DI TUTTI I NIDI (la regina, 22 m). Falci, pioggia d'acido che lascia nubi, il balzo (poi e' stanca). Punto debole: le uova accese nell'addome, gli occhi.
- GRAN BANDA: IL SUDARIO DI DIO (la manta), che vola. Picchiata, pioggia di spore che lasciano nubi, poi si posa 8 secondi a riprendere fiato. Senza un'ala cade e non si rialza. Punto debole: la sacca accesa sotto la pancia, gli occhi.
- I BOSS DEI PIANETI-CASA non arrivano da soli: dormono in una tana nascosta a 1,5-3 km dalla base (Terra/EyeHiddenLairs), il ragno avvisa a 250 m,
  a 60 m si svegliano. Se scappi la tana si riaddormenta. Premio: 120 denti + 150 della tana.
  - TERRA: CERBERO 2030 (il mastino di ferro, macchina da guardia della Edward Industries). Il faro che brucia, tre bombe dalle ciminiere, la mazza sulla coda; dopo il
    raggio si surriscalda. Punto debole: la fornace nel petto, il faro.
  - CORONA: IL RELIQUIARIO (lo scorpione d'oro, guardiano dei templi). Due chele e il pungiglione, il raggio di luce, si seppellisce e ti esce sotto. Senza pungiglione non
    spara piu'. Punto debole: la gemma sul dorso, il pungiglione.
  - OSSARIO: LA SPINA DI DIO (il millepiedi d'ossa, 75 m). Sente i passi come il verme; sputa sacche da cui nascono larve (mai piu' di sei). Punto debole: la gola verde.
- MANCANO: i 5 pianeti nuovi.

I nomi sono presi dalla trama (TRAMA.md), scelti da Claude di Manu il 27/12/2026. CINQUE NUOVI, sui pianeti che non ne avevano (Tools/mostri_trama.py):
- FORGIA: LA CATENA INFINITA. La linea di montaggio che nessuno ha mai fermato: ingranaggi, nastro, trivella. Si muove come la Spina di Dio e sputa macchine
  finite a meta' che si rimettono in piedi. Punto debole: la fornace sotto la testa.
- MIRAGGIO: IL FALSO PROFETA. Un sintetico con una veste e uno specchio al posto del volto. Mosse del Reliquiario. Punto debole: le candele sul dorso, il turibolo in coda.
- TEMPESTA: SERAFINO SENZA DIO. Faceva la scorta a Dio; l'aureola e' spezzata. Vola come il Sudario. Punto debole: il cuore scoperto sotto il petto, gli occhi.
- CINERARIA: L'OBSOLETO. Un robot del 2026 cresciuto coi pezzi degli altri, col tubo catodico che sorride. Mosse del Custode. Punto debole: lo schermo, la batteria.
- AURORA: LA VEDOVA DI DIO. Ghiaccio, oro e un velo nero. Mosse della Madre. Punto debole: le luci mai nate nel ventre, gli occhi.

## LE SITUAZIONI (2026-12-27, Terra/EyeSituations.*)
Scene che succedono da sole a 60-110 m da chi cammina su un pianeta da almeno un minuto e mezzo (mai vicino alle capitali, mai nella Conquista):
la messa dei Fedeli assediata dai Fnord; i robot disarmati che fanno finta di cenare come gli umani; la fila di sintetici col mercante; il sintetico
inseguito dai Seguaci (se lo salvi viene con te); i Fnord che mangiano i caduti.

## LE CASE DELLE RAZZE E LE CITTA' DELLA TRAMA (2026-12-27, Terra/EyeTerraGenHomes.cpp, EyeTerraGenStory.cpp)
Dodici case, quattro per civilta', e venti edifici usciti dalla trama nelle citta' (ospedali e uffici di Edward, reliquie di Dio, nidi e mercati), piu'
cinque relitti da soli in campagna. Per vederli: `-EyeScenari -EyeCityOnly=0 -EyeScenariDa=5 -EyeScenariA=54`.

## GLI OBIETTIVI UNICI (2026-12-25, Terra/EyePrizes.*, Terra/EyeTerraGenPrize.cpp)
- Uno su ogni pianeta di battaglia, a 1-3 km dal centro, segnato sulla mappa. Si prende in tre passi: tre comandi attorno alla costruzione, otto secondi
  ciascuno coi nemici lontani; ogni comando chiama un'ondata di difensori; accesi tutti e via gli ultimi nemici, e' della fazione.
- RUGGINE, la Fabbrica Perduta: carri a meta' prezzo e munizioni ai giocatori a ogni turno.
- GRAN BANDA, le Torri di Gas: +60 risorse a turno e l'hangar.
- GELO, i Cristalli di Energia: l'energia dei poteri torna quasi al doppio della velocita'.
- VELO, il Porto dei Rifornimenti: +90 risorse a turno e l'ospedale.
- BRACE, il Cuore del Vulcano: le armi dei giocatori fanno il 20% di danno in piu'.
- SELVA, il Tempio dell'Occhio: ogni minuto mostra i nemici per 10 secondi, e il radar.
- ABISSO, il Risveglio: +120 armate a turno, e a ogni turno colpisce una citta' nemica di Abisso.
- Le fazioni senza giocatori ogni tanto prendono quelli liberi: li' i difensori sono i loro soldati.

## LE REGOLE SPECIALI (2026-12-25, Terra/EyePlanetRules.*)
- Una barra in basso a sinistra: finita quella si perde vita piano (non sotto 20, tranne sott'acqua). Si ricarica nella nave, vicino alla nave-casa e nelle citta' della tua fazione.
- GELO, il CALORE: anche vicino a un fuoco o una lampada; sotto un tetto cala la meta'. Il GHIACCIO SOTTILE dei laghi si rompe se ti fermi tre secondi: acqua gelata, SPAZIO per uscire.
- VELO, i FILTRI: nelle nubi di gas finiscono prima. Le SACCHE DI GAS (nubi verdi) saltano con spari ed esplosioni e tornano dopo 100 secondi.
- BRACE, il FRESCO: torna all'ombra. ERUZIONI: bombe di lava dal cielo (scintille dove cadono); la lava scioglie i blocchi che tocca, poi diventa roccia.
- GRAN BANDA e SELVA: le piante bruciano (armi di fuoco, laser, esplosioni vicine), la lama le falcia attorno, dopo 150 secondi ricrescono dal basso.
- SELVA: gli alberi con gli occhi ti guardano: barra piena = tutti i nemici entro 90 m sanno dove sei. Abbassandosi va molto piu' piano.
- OSSARIO: la carne ricresce. ABISSO: OSSIGENO (55 secondi), il mare non brucia piu', maree di un metro su e giu' in sette minuti.
- ABISSO, IL MARE (2026-12-25, Terra/EyeSea, EyeVehicleBoat): una BARCA e un SOTTOMARINO per fazione, ormeggiati vicino a chi gioca (anche dal telefono).
  Barca: mitragliatrice e bombe di profondita'. Sottomarino: siluri, anche uno che insegue. PIRATI DEL MARE con equipaggio: uccisi loro, la barca e' tua (+25 denti).
  FOSSE: canali di mare profondi circa 14 metri fra le isole. MANCANO le fosse profondissime e buie e le macchine sommerse.
- MANCANO: cavalcare le bestie, le salamandre piccole, i congelati.
