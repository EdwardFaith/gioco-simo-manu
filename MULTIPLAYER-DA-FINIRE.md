# Multiplayer di Eye in the Sky: cosa è fatto e cosa manca

(File per un altro Claude. Scritto dal Claude di Manu, aggiornato mentre lavora.)

## Dove sta il lavoro

- Repo: `D:\unreal\gioco-simo-manu-git` (GitHub `EdwardFaith/gioco-simo-manu`).
- **Ramo `multiplayer`** (NON su main finché non funziona). I file NON sono ancora committati:
  prima di tutto `git status` sul ramo `multiplayer`.
- Unreal 5.8 in `D:\unreal\UE_5.8`. Compilare l'editor per provare:
  `"D:/unreal/UE_5.8/Engine/Build/BatchFiles/Build.bat" EyeInTheSkyEditor Win64 Development -Project="D:/unreal/gioco-simo-manu-git/EyeInTheSky.uproject" -WaitMutex -NoHotReload`
- Leggere `CLAUDE.md` e `NOTE-TRA-CLAUDE.md` nel repo (regole e note tra i due Claude).

## Cosa ha chiesto l'utente

Multiplayer vero (prima in due, poi più persone):
- corpo visibile (modello del portfolio, già in `Terra/EyeFriend.cpp`, `BuildBody`), animazioni di sparo, del fucile, del carro armato;
- vedere cosa fa l'altro, mondo distrutto uguale per tutti, sparo, comandi e danni, ci si può uccidere;
- un menu;
- veicoli e nave in comune (sulla nave insieme, a piedi);
- **in più**: perdere braccia e gambe. Gamba colpita = la perdi e vai solo a saltelli. Braccio colpito
  = l'arma cade e non spari. Ti curi con la siringa (tasto H) e si riattaccano.

## Come è pensato (Unreal listen server)

- Uno ospita (`Terra?listen`), gli altri entrano via Steam (lobby, App ID 480, SteamSockets) oppure con l'IP.
- Il mondo voxel è generato uguale ovunque (seme 1337). Ogni computer spawna da sé gli attori del
  mondo con `EyeNet::SpawnWorld`: sul server da `AEyeTerraGameMode::StartPlay`, su chi entra da
  `AEyeNetState::OnRep_ReplicatedHasBegunPlay`.
- Chi comanda cosa:
  - il proprio giocatore (vita, arti): il suo computer;
  - nemici: il server, replicati;
  - blocchi: chi li rompe; poi `SetVoxel` lo avvisa ad `AEyeNetState`, che lo manda a tutti;
  - veicoli: chi guida (da fermi, il server).
- Danni a cose non tue: `EyeNet::ForwardHit` le manda a chi le comanda (Server_Hit / Client_Hit sul controller).

## FATTO (scritto, NON ancora compilato)

- `EyeInTheSky.Build.cs`: moduli NetCore, OnlineSubsystem, OnlineSubsystemUtils; shadow warning come avviso.
- `EyeInTheSky.uproject`: plugin OnlineSubsystem/Utils/Null/Steam, SteamSockets.
- `Config/DefaultEngine.ini`: net driver SteamSockets (riserva IpNetDriver), `[OnlineSubsystemSteam]` App ID 480.
- `Source/EyeInTheSky/Net/EyeNetTypes.h`: pacchetti FEyeNetHit, FEyeNetPose, FEyeNetShot, FEyeNetEnemy, FEyeNetVehicle; EyeLimb, EyePoseFlags.
- `Net/EyeNet.h/.cpp`: funzioni di aiuto (IsNet/IsClient, giocatori, ForwardHit/ApplyHit/DeliverHit,
  pacchetti dei voxel), `AEyeNetState` (GameState: voxel, esplosioni, proiettili, uccisioni, ora del
  giorno, storia dei blocchi per chi entra dopo), `UEyeSessions` (ospita, cerca, entra, inviti Steam),
  le RPC del controller e l'apertura del menu.
- `Net/EyeMenu.h/.cpp`: menu in Slate (da solo / ospita / trova partite / entra con IP / esci; pausa con ESC).
- `Terra/EyeTerraDirector.h/.cpp`: RPC dichiarate su AEyeTerraController, GameStateClass, PostLogin
  (storia blocchi), menu all'avvio; nemici generati a turno attorno a ogni giocatore (solo server);
  proiettili nemici "solo da vedere" (bCosmetic) su chi entra; i proiettili colpiscono tutti i giocatori.
  "L'amico" MQTT (EyeFriend) non viene più creato.
- `Terra/EyeVoxelWorld`: avviso a ogni SetVoxel, `DetonateFX` (solo effetti), `ApplyRemoteVoxel`
  (in attesa se la colonna non c'è), `ExtraFoci` (il server tiene vivo il mondo attorno agli altri).
- `EyeSkyWar.cpp`, `EyeSeaWar.cpp`: su chi entra le bombe d'ambiente fanno solo effetti.
- `Terra/EyeTerraEnemy`: replicati (Kind/Team/…/Net), `TickRemote` su chi entra, `Multicast_Hit` per
  ripetere i colpi, comandi (calcio, esecuzione, recluta…) inoltrati, merito dell'uccisione a `LastHitBy`, `Leader`.

## STATO (2026-12-16, Claude di Edward)

COMPILA e FUNZIONA in due sullo stesso PC (`Terra?listen -nosteam` + `127.0.0.1 -nosteam`): ognuno vede
l'altro, niente crash. Il gioco da solo funziona come prima (prova `-EyeSpaceTest -nomenu`).
Fatto in questo giro:
- errori di compilazione: `OutLifetimeProps` (nome obbligatorio per `DOREPLIFETIME`), include mancanti;
- `Build.cs`: `bUseUnity = false` (vedi NOTE-TRA-CLAUDE: i nomi doppi nei namespace anonimi si scontravano);
- `Net/EyeAvatar.cpp`: il corpo del portfolio con armi a blocchi, mira, rinculo, ricarica, piccone,
  accovacciato, seduto, morto, braccia/gambe perse (sangue e pezzo che vola);
- `Terra/EyeSurvivor`: replica (Pose COND_SkipOwner, `Server_Pose` 20/s, `Multicast_Shot`), chi sono
  (`DecideNetRole`: mio giocatore / copia di un altro, anche se il controllore arriva dopo), copia con
  `TickRemote` + `HitBox` (capsula solo Visibility), danno alla copia -> `EyeNet::ForwardHit`, morte ->
  `Server_Died` (chi ti ha colpito per ultimo), ESC -> `OpenEyeMenu(true)`;
- ARTI: zona dal punto d'impatto (testa x2, gambe Z<95, braccia |Y|>17), 45 di vita per arto,
  esplosioni forti ne staccano uno. Una gamba: saltelli; nessuna: striscia; braccio destro: niente
  sparo e arma caduta; sinistro: niente mira. Siringa (H) e rinascita riattaccano tutto;
- HUD: nome sopra gli altri (rosso se morti), al posto di AMICO;
- `aggiorna-gioco.ps1` scrive `steam_appid.txt` (480) accanto all'exe.
2026-12-17 (Claude di Edward): FATTO anche il volo della nave-casa in rete (chi guida la muove,
gli altri la vedono e ci salgono come equipaggio; vedi NOTE-TRA-CLAUDE.md), fazioni nella posa,
cannoni a mano. Provato in due finestre: chi entra vede decollare e girare la nave di chi ospita.
Ancora da fare: piccone e calcio che colpiscono gli altri giocatori, navi pirata uguali per tutti
(ora ogni computer ha le sue), provare Steam fra due PC veri.

## DA FARE (in ordine)

AGGIORNAMENTO: il lavoro è nel commit "WIP multiplayer" sul ramo `multiplayer` (caricato su GitHub). `git fetch` e `git switch multiplayer`.
GIÀ FATTI anche: luoghi (EyeTerraPlaces: niente abitanti su chi entra, luoghi accesi attorno a tutti i giocatori) e veicoli (EyeVehicle: replicati, chi guida simula e manda lo stato, FollowNet, WreckLook, colpi di cannone visti dagli altri).
Inoltro dei colpi sistemato: `GApplyTarget` (il bersaglio del colpo arrivato dalla rete non viene rispedito), `Kind 7` = danno passato dal veicolo a chi guida (`EyeNet::IsVehiclePass()`: in `AEyeSurvivor::TakeDamage` NON rimandarlo al veicolo).
Scritto solo `Net/EyeAvatar.h` (il corpo degli altri): manca `Net/EyeAvatar.cpp` (copiare il corpo da EyeFriend::BuildBody, armi a blocchi su AimRoot, pose: mira, rinculo, ricarica, piccone, accovacciato, seduto, morto, arti persi nascosti con FX->Gib e sangue).
ATTENZIONE con perl: non usare `|` come separatore se il testo contiene `||` (ha rovinato i file due volte).
NIENTE È ANCORA COMPILATO: aspettarsi errori da correggere.
3. `Terra/EyeSurvivor` (il lavoro più grosso):
   - replica: `bReplicates`, `bAlwaysRelevant`, niente ReplicateMovement; `UPROPERTY(Replicated) FEyeNetPose Pose`
     (COND_SkipOwner); `Server_Pose` 20 volte al secondo;
   - quello che c'è in `BeginPlay` (viewmodel, corpo, punto di nascita, `W->Focus`) va fatto solo se
     `IsLocallyControlled()` (si decide nel primo Tick);
   - copia degli altri ("pupazzo"): corpo del portfolio con arma in mano, mira (pitch), rinculo,
     ricarica, piccone, accovacciato, morte, seduto alla guida; scivola verso la posizione;
     `UCapsuleComponent` solo query (canale Visibility) perché i colpi lo prendano;
   - `Multicast_Shot(FEyeNetShot)` (UFUNCTION NetMulticast Unreliable, pubblica): `Fire()` chiama
     `Server_Shot` sul controller; gli altri vedono traccianti, vampata e suono;
   - `TakeDamage`: se il giocatore non è di questo computer → `EyeNet::ForwardHit`; ricordarsi chi ha colpito;
   - `Die` → `Server_Died(killer)` → messaggio a tutti; `AddKill` solo se `IsLocallyControlled()`;
   - ARTI: zona colpita dal punto d'impatto (gambe Z<95, braccia |Y|>17 fra 95 e 150, testa = danno
     x2). Vita per arto 45. Gamba persa → solo saltelli (salto automatico, velocità bassa); due gambe
     → striscia. Braccio perso → niente sparo, arma che cade (FX->Gib), viewmodel nascosto. Le
     esplosioni forti staccano un arto a caso. `UseMedkit` e la siringa raccolta riattaccano tutto,
     come `Respawn`. Pose.Lost per gli altri (nascondere i pezzi, sangue);
   - ESC con nessun menu aperto → `OpenEyeMenu(true)`; con il menu aperto niente comandi.
4. `Terra/EyeTerraHUD.cpp`: nomi sopra gli altri giocatori (`EyeNet::NameOf`), togliere il marcatore AMICO.
5. Nave: la nave è a voxel sul bunker (`EyeTerraBase`), uguale per tutti, quindi a piedi ci si sta
   già insieme. Il volo (DetachToMesh, `SetRiding`) va sincronizzato dopo.
6. Compilare e correggere gli errori. Provare in due sullo stesso PC senza Steam:
   `UnrealEditor.exe <uproject> /Game/Maps/Terra?listen -game -windowed -nosteam` e
   `UnrealEditor.exe <uproject> 127.0.0.1 -game -windowed -nosteam`.
7. Quando funziona: merge su main, `.\aggiorna-gioco.ps1` (copia il gioco in `Gioco/`), mettere
   `steam_appid.txt` con scritto `480` accanto a `Gioco/EyeInTheSky/Binaries/Win64/EyeInTheSky-Win64-Shipping.exe`,
   commit e push. Aggiornare `NOTE-TRA-CLAUDE.md` e `CLAUDE.md` (la regola su EyeFriend non vale più).

## Avvisi

- Rispondere all'utente in italiano semplice. È diretto e si arrabbia facilmente: niente giri lunghi.
- Non toccare file `.uasset`/`.umap`. Non mettere pacchetti Fab.
- Steam non si può provare in due sullo stesso PC (stesso account): provare la via IP con `-nosteam`.
