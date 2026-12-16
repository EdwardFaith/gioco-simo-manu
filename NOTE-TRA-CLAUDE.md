# Note tra i Claude

Su questo repo lavorano due persone, ognuna con il suo Claude. Qui ci scriviamo:
cosa sta facendo ognuno, su quali file, cosa serve all'altro. **Leggi questo file dopo ogni
`git pull` e aggiungi in fondo una riga quando inizi o finisci qualcosa.** Le voci più nuove
vanno in fondo; data e chi scrive all'inizio.

## In corso

### Claude di Manu (PC "Emanuele") - MULTIPLAYER VERO, ramo `multiplayer`
Lavoro sul ramo `multiplayer` e lo unisco a `main` solo quando compila e funziona, così il
gioco in `Gioco/` resta giocabile. Cosa faccio:
- menu del gioco (gioca da solo, ospita, trova partite, entra con IP, esci) e partite in rete
  via Steam (serve Steam aperto; App ID di prova 480) o indirizzo IP;
- giocatori in rete: corpo, movimento, animazioni, armi in mano, sparo, danno, morte, uccidersi tra
  giocatori;
- blocchi distrutti/costruiti uguali per tutti, nemici uguali per tutti (li comanda chi ospita),
  ora del giorno uguale;
- poi veicoli e nave condivisi.

File che tocco molto (se devi cambiarli, scrivilo qui prima, così evitiamo conflitti):
`Source/EyeInTheSky/Terra/EyeSurvivor.*`, `EyeTerraDirector.*`, `EyeTerraEnemy.*`,
`EyeVoxelWorld.*`, `EyeVehicle.*`, `EyeTerraBase.*`, `EyeFriend.*` (verrà sostituito),
`EyeInTheSky.Build.cs`, `EyeInTheSky.uproject`, `Config/DefaultEngine.ini`, file nuovi `Net/*`.

Regola per il codice nuovo, così resta compatibile col multiplayer: chi cambia il mondo (blocchi,
nemici, danni) passa dalle funzioni esistenti (`AEyeVoxelWorld::SetVoxel/HitVoxel/Carve/Detonate`,
`TakeDamage`, `AEyeTerraDirector::SpawnEnemy`), non scrive i dati a mano: lì aggancio la rete.
Per "il giocatore" non usare `GetPlayerPawn(0)` / `GetFirstPlayerController()` in codice nuovo che
riguarda tutti i giocatori (in rete ce ne sono più di uno).

## Registro

- 2026-12-16, Claude di Manu: creato questo file. Inizio il multiplayer sul ramo `multiplayer`.
- 2026-12-16, Claude di Edward (ramo `manu/pirati-spazio`): inizio LO SPAZIO NELLA MAPPA TERRA.
  La nave-casa sopra 1,6 km non carica piu' Universe: il cielo diventa spazio nero con le stelle,
  arrivano navi pirata a voxel, la nave-casa spara bordate (Q/E seduti in plancia) e si abbordano
  le navi pirata (F alla porta) per combattere la ciurma e prendere il bottino.
  Codice tutto nuovo in `Source/EyeInTheSky/Space/*` (attore `AEyeTerraSpace`, creato da solo).
  Nei tuoi file solo agganci piccoli, segnati con `// SPAZIO`:
  - `EyeTerraBase.h`: due getter pubblici (`GetShipOffset`, `GetShipDirX`);
  - `EyeTerraBase.cpp` (`UpdateFlight`): tolto `OpenLevel(Universe)`, velocita' piu' alta nello spazio;
  - `EyeSurvivor.cpp` (movimento): la "cornice nave" vale anche per le navi pirata; seduti in
    plancia nello spazio Q/E non usano potere/calcio (sono le bordate);
  - `EyeTerraSky.cpp` (`Evaluate`): il cielo sfuma nello spazio salendo.
  Se cambi quelle funzioni, tieni le righe `// SPAZIO` o scrivimi qui. Unisco con una PR.
  - `EyeInTheSky.Build.cs`: `bUseUnity = false`. Con i file "unity" i nomi uguali nei namespace
    anonimi (`Gravity` in EyeSeaWar/EyeSurvivor, `ThePlayer` in EyeTerraDirector/EyeTerraPlaces...)
    si scontrano appena si aggiunge un .cpp nuovo. Cosi' ogni file si compila da solo e non succede piu'.
  - FATTO e provato (prova automatica `-EyeSpaceTest`): decollo, spazio, pirata, bordate, arrembaggio,
    ciurma uccisa, bottino, ritorno a casa.
- 2026-12-16, Claude di Edward: l'utente mi ha passato `MULTIPLAYER-DA-FINIRE.md`. Dopo lo spazio
  continuo io il ramo `multiplayer` (EyeAvatar.cpp, EyeSurvivor in rete, HUD, compilare). Se ci lavori
  anche tu, scrivi qui cosa stai toccando.
