# TASK - rifare Eye in the Sky finche' non e' incredibile

Il gioco e' nel repo `Downloads\simomanu\gioco-simo-manu`. Questa e' la lista dei lavori: non finisce mai,
si aggiunge sempre. Formato: `- [ ]` da fare, `- [~]` in corso (chi, data), `- [x]` fatto (data).
I file citati sono in `Source/EyeInTheSky/` del repo.

---------------------------------------------------------------------------------------------------
## 0. L'IDEA (decisa da Manu)
- **I pianeti sono CITTA' INFINITE.** Ogni pianeta e' una sola citta' che lo copre tutto, di UNA civilta'.
  Niente campagna fra una citta' e l'altra.
- Le citta' sono **gia' distrutte** dal tempo e dalla guerra perenne.
- Le zone "selvagge" ci sono solo dove la citta' e' crollata o sommersa: crateri, deserto che la copre,
  neve, alberi rattrappiti che bucano l'asfalto, mari e oceani sopra quartieri affondati.
  Il pianeta deve sembrare vero e vario.
- **Scopo:** conquistare il sistema solare nella guerra eterna.
- **Inizio (missione stile Call of Duty):**
  1. rubi una nave e un guasto a bordo ti butta nel sistema della grande guerra;
  2. ti schianti su un pianeta e in un campo trovi 3 generali morti;
  3. prendi il corpo di uno, ti installi le sue tecnologie ed entri nella sua fazione.
- **Dopo l'inizio:**
  - l'editor del corpo e' diverso per ogni fazione;
  - con una nuova partita si puo' saltare il tutorial;
  - il menu e' nella casa diroccata vicino al campo.

---------------------------------------------------------------------------------------------------
## 1. GUIDA DI STILE (dalle immagini in `Riferimenti/`)

### Le tre civilta'
CONFERMATO da Manu (2026-12-20): rossi = Seguaci dell'Occhio, oro = Fedeli, verdi = Fnord (ragni post-atomici).

**ROSSI - l'Occhio** (03, 05, 14, 17)
- Corpi: carne e metallo rosso scuro con vene rosse luminose, corazze "muscolari".
- Testa e visiera rosse; un **grande occhio rosso** sul petto, sulla torretta o sul muso.
- Ali meccaniche nere, con piume a lama e cavi.
- Carro armato:
  - scafo a scaglie di carne e metallo, con vene;
  - occhio sulla torretta e cannone doppio;
  - punte sui cingoli.
- Caccia: muso a goccia con un occhio-motore davanti, ali a freccia, scie di fuoco.
- Effetti: fumo nero, fuoco e cielo rossastro.

**ORO - gli angeli** (02, 04, 07, 09, 13, 15)
- Materiali: marmo bianco con fregi d'oro, ali fatte di luce.
- **Anelli d'oro che girano**, con occhi o rune incise. A volte la creatura E' solo anelli di occhi,
  con tante braccia di luce.
- Armi d'oro che **fluttuano** attorno al corpo e sparano raggi dorati.
- Carro armato:
  - bianco e oro, con ali di luce;
  - cannoni sospesi;
  - sopra, un astrolabio di anelli con un occhio in mezzo.
- Caccia: bianchi e oro, con anelli-giroscopio e ali di luce.
- Citta' (07, 09):
  - torri bianche affilate e ponti ad arco;
  - cascate, giardini con alberi dorati;
  - isole sospese, anelli enormi nel cielo.
  - Da noi e' **distrutta**: torri spezzate, anelli caduti, cascate secche o di fango.

**VERDI - i ragni post-atomici** (01, 06, 08, 10, 11, 12, 16)
- Corpi: chitina verde corazzata e lucida, con tanti occhi verdi luminosi.
- Zampe meccaniche; le zampe davanti tengono fucili e mitragliatrici; gas verde.
- Unita':
  - soldati ragno coi fucili (16);
  - ragni robot con propulsori verdi (12);
  - ragno titano con gatling su ogni zampa (01);
  - mosche-cannoniere con ali di vetro verde e occhi a nido d'ape (11).
- Citta' (08, 10):
  - torri d'OSSA, alte come grattacieli;
  - **ponti di ragnatela** fra le torri e passerelle d'osso;
  - canyon pieni di nebbia verde tossica, bozzoli appesi.
- Interni (06): corridoi a costole, balconi d'osso, ragnatele, uova verdi luminose.

### Le rovine (comuni a tutti; 18, 19, 20 e gli sfondi di tutte le immagini)
- Cemento spaccato con i **ferri dell'armatura** che escono.
- Piani crollati e facciate aperte.
- **Cavi che pendono** fra i palazzi; insegne al **neon** rotte ma ancora accese (rosa e azzurro).
- **Schermi giganti spaccati** che sfarfallano.
- Sulle facciate: condizionatori e saracinesche con graffiti.
- Cavalcavia e passerelle **spezzati a meta'**, auto bruciate, blindati abbandonati.
- **Barricate di cubi di cemento** (20: vanno benissimo coi nostri voxel).
- Asfalto crepato, pozzanghere che riflettono i neon, pioggia, fumo, cielo grigio pesante.

---------------------------------------------------------------------------------------------------
## 2. PIANETI E CITTA' INFINITE  (`Terra/EyeTerraGen*`, `EyeClimate`, `Space/EyeTerraPlanets`, `PIANETI.md`)
- [x] (2026-12-20) Riscrivere `PIANETI.md`:
  - ogni pianeta = una citta' infinita di una civilta';
  - dire quali pianeti sono dei rossi, quali degli oro, quali dei verdi e quali contesi;
  - dire che cosa rende diverso ogni pianeta (clima, cosa l'ha distrutto).
- [x] (2026-12-20) Generatore: la citta' copre TUTTO il pianeta (`Terra/EyeTerraGenCity.cpp`; le vecchie citta' sono i distretti di guerra). Oggi le citta' sono 3-9 per pianeta (`WarCities`):
  vanno tolti i "buchi" di campagna. Tenere quartieri diversi (centro alto, periferia bassa,
  fabbriche, porto) e grandi viali.
- [x] (2026-12-20) Zone crollate e sommerse dentro la citta':
  - crateri di bombe enormi;
  - quartieri sotto la sabbia o la neve;
  - laghi e mari sopra strade affondate, con i palazzi che spuntano dall'acqua;
  - foreste morte nelle crepe.
  - Idee dal `Prototipo` (mappe Urban/Ocean/Climate/War).
- [x] (2026-12-20) ROVINE vere nei palazzi (`MakeRuin`, `StampBuildingColumn`):
  - palazzi spezzati a meta', piani crollati e solai che pendono;
  - facciate aperte, ferri d'armatura, macerie in strada.
- [x] (2026-12-20) Stile per civilta' nel generatore:
  - rossi: cemento, neon, cavi, schermi;
  - oro: marmo bianco e oro, torri affilate, archi, anelli caduti;
  - verdi: torri d'ossa, ragnatele-ponte, bozzoli, nebbia verde.
- [x] (2026-12-20) Ponti, passerelle e cavalcavia fra i palazzi, molti spezzati.
- [x] (2026-12-20) Dettagli di strada: cavi, insegne al neon, schermi rotti, auto bruciate, barricate di cubi, lampioni piegati.
- [ ] Rimasto dal primo giro della citta' infinita: grandi viali piu' larghi delle altre strade, crateri di bombe ENORMI
  (oggi fino a 13 m di raggio), un quartiere del porto sul mare.
- [ ] Interni dei palazzi (stanze, scale, uffici) e sottosuolo (metro, fogne, nidi dei ragni come in 06).
- [ ] Le capitali e le basi delle fazioni rifatte nello stile della fazione.

## 3. GRAFICA, MATERIALI, LUCE  (`Content/Materials`, `Tools/build_*`, `EyeTerraSky`, `EyeTerraAtmo`)
- [ ] Nuovi motivi per i blocchi voxel (oggi sono 0-19 in M_Voxel): ossa, ragnatela, marmo con oro,
  carne con vene, chitina, neon, schermo rotto, ferri d'armatura.
- [x] (2026-12-20) Blocchi luminosi: neon che sfarfallano, schermi che cambiano immagine, uova verdi che pulsano.
- [x] (2026-12-20) Pioggia, pozzanghere che riflettono, asfalto bagnato.
- [x] (2026-12-20) Fumo e incendi: colonne di fumo lontane che si vedono da tutta la citta'.
- [x] (2026-12-20) Nebbia e colore del cielo per pianeta: grigio piovoso (rossi), luce dorata (oro), verde tossico (verdi).
- [x] (2026-12-20) Luce ed esposizione da rivedere: niente immagine slavata, contrasto come nelle immagini.
- [x] (2026-12-20) Effetto orizzonte: dove il mondo non e' caricato c'e' foschia del colore dell'aria, non il vuoto (chiesto da Manu).
- [x] (2026-12-20) Tolte le battaglie navali in acqua (chiesto da Manu).
- [x] (2026-12-20) Dall'alto, in volo, il suolo lontano ha strade e palazzi; dallo spazio il pianeta ha la sua mappa vera; la nave non si rompe piu' uscendo dall'atmosfera.
- [ ] Profilo della citta' lontana (sagome dei grattacieli all'orizzonte) molto piu' fitto e alto.

## 4. MODELLI IN BLENDER (poligoni migliori)
Strada gia' aperta: `Tools/fnord_blender.py` crea `Content/Fnord/*.obj`, che il gioco legge (`Net/EyeAvatar`).
Si allarga a tutto.
- [~] (Claude di Manu, 2026-12-20: soldati e gente fatti con Tools/soldati_blender.py + import_modelli.py) Pipeline unica: uno script Blender per ogni famiglia di modelli, file `.obj`/`.fbx` in `Content/`,
  caricati dal gioco; poligoni bassi ma belli, con le parti luminose separate.
- [x] (2026-12-20) Soldati delle 3 fazioni (03, 17 / 02 / 16) e i corpi del giocatore per fazione (rosso e oro; il Fnord e' quello di prima). Anche civili, operai e predoni.
- [ ] Unita' speciali:
  - titano ragno (01), ragni robot (12, `EyeSpiderBot`), mosche-cannoniere (11);
  - anelli di occhi (15), angelo mech (02), cyborg alato (03);
  - giganti e colossi (`EyeGiant`, `EyeColossus`).
- [ ] Carri armati delle 3 fazioni (04, 05) e gli altri veicoli (`EyeVehicle`).
- [ ] Caccia (13, 14), incrociatori e navi da sbarco (`EyeSkyWar`, `Space/*`), nave del giocatore.
- [ ] Armi: le 8 di base e le 60 dell'arsenale (oggi fatte di cubi e cilindri in `EyeGunModels.cpp`),
  rifatte in Blender per fazione.
  - rossi: metallo e carne;
  - oro: bianco e oro, armi che fluttuano;
  - verdi: chitina e verde.
- [x] (2026-12-21) Mani e braccia in prima persona, diverse per fazione (zampe di ragno, guanti rossi, mani di luce); anche le gambe.
- [ ] Oggetti di citta': auto bruciate, insegne, schermi, lampioni, barricate, bozzoli, anelli caduti.

## 5. ANIMAZIONI
- [ ] Camminate per tipo di corpo:
  - umanoide pesante (rossi);
  - figura che fluttua (oro);
  - ragno a 8 zampe che si adatta al terreno e ai muri (verdi).
- [ ] Ali che si aprono e battono (rossi, oro), anelli che girano, armi che fluttuano e mirano da sole.
- [ ] Armi in prima persona: rinculo, ricarica, cambio arma e ispezione, per ogni arma.
- [ ] Morte e smembramento rifatti sui modelli nuovi (oggi in `EyeTerraEnemy`).
- [ ] Veicoli: cingoli che girano, torrette, ali di luce dei carri oro, occhio dei carri rossi che segue il bersaglio.

## 6. SISTEMI DA RIADATTARE
- [ ] Fazioni (`EyeSurvivorFaction`, `EyeMenu`): le 3 civilta' delle immagini, coi loro nomi e colori.
- [ ] Missione iniziale e tutorial (nave rubata, schianto, 3 generali morti, scelta del corpo);
  salto del tutorial; menu nella casa diroccata (`EyeMissions`, `EyeMenu`, `EyeGeneral`).
- [ ] Editor del corpo in gioco, diverso per fazione (`Net/EyeCharPreview`).
- [ ] Editor della nave fatto come l'editor delle armi.
- [x] (2026-12-21: piu' rampino di ragnatela, volo a 7 m e due armi senza mira, picchiata col buco; tasto J) Movimento per fazione:
  - agenti dell'Occhio che planano e saltano altissimo;
  - Fnord e ragni che si arrampicano sui muri;
  - angeli che fluttuano.
- [ ] Combattimento: piu' pesante e spettacolare (immagini 01, 15: tante armi che sparano insieme).
- [x] (2026-12-21: guerra a corridoio, contraerea, fronti con trincee, IA migliore) Guerra per conquistare il sistema solare (`EyeWar`, `EyeConquest`, `EyeArmy`) dentro le citta' infinite.
- [~] (Claude di Manu, 2026-12-20: fatti EyeHorde ed EyeCitizens, manca EyeTerraEnemy) Nemici e unita' di ogni fazione coi modelli nuovi (`EyeTerraEnemy`, `EyeHorde`, `EyeCitizens`).

## 7. EFFICIENZA (citta' infinite = tanta roba)
- [ ] Mondo a cubi piu' leggero (`EyeVoxelWorld`): colonne in cache e crolli piu' leggeri (idee dal `Prototipo`).
- [ ] Palazzi lontani semplificati (LOD), sagome all'orizzonte, caricamento a spirale attorno al giocatore.
- [ ] Misurare i FPS in centro citta' prima e dopo ogni lavoro grosso.

## 8. PULIZIA DEL PROGETTO
- [ ] `Source/EyeInTheSky/Terra` ha piu' di 100 file: dividerli in cartelle
  (Mondo, Giocatore, Armi, Nemici, Guerra, Veicoli, Nave, HUD).
- [ ] Documenti: unire o aggiornare README, PIANETI, MULTIPLAYER-DA-FINIRE, PROMPT-PER-SIMO-BATTAGLIE.
- [ ] `Tools/`: uno script per tutti i modelli Blender e uno per tutti i materiali.
- [ ] Togliere il codice morto (sistemi sostituiti).

---------------------------------------------------------------------------------------------------
## FATTO
- 2026-12-20: creata questa cartella delle task; immagini di riferimento salvate e nominate;
  nota 130 in NOTE-TRA-CLAUDE.md del repo.
