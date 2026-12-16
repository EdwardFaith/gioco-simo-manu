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
