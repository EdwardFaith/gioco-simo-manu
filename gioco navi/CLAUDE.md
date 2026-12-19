# Regole del progetto (per persone e agenti Claude)

Su questo repository lavorano due persone, ognuna con il suo agente Claude.
Queste regole servono a non pestarsi i piedi.

## Flusso di lavoro

- **Mai push diretto su `main`.** Ogni modifica va su un branch e arriva in `main` con una pull request.
- Nome dei branch: `<nome>/<argomento>`, per esempio `manu/nuove-armi` o `simo/menu-iniziale`.
- Prima di iniziare: `git pull` su `main` e crea il branch da lì.
- Una PR = una cosa sola (una funzione, un bug). PR piccole si controllano meglio.
- La PR la unisce **l'altra persona** dopo averla provata. L'agente non unisce PR da solo.
- Scrivi nella descrizione della PR cosa cambia e come provarlo nel gioco.
- Se due PR toccano lo stesso file, la seconda fa `git pull origin main` e risolve i conflitti prima di chiedere la revisione.

## Regole tecniche

- Motore: **Unreal Engine 5.8**, solo C++ (niente Blueprint, così le modifiche si leggono nelle PR).
- Codice in `Source/CorsariStellari/`, prefisso classi `CS` (es. `ACSPlanet`).
- La grafica si costruisce nel codice con `CSVis::AddPart` (forme base + materiali `M_GlowSolid`, `M_GlowAdd`, `M_Halo`).
  Se aggiungete asset veri (modelli, suoni), metteteli in `Content/` in cartelle con nomi chiari e teneteli piccoli.
- Prima di aprire una PR il progetto deve compilare: `.\Scripts\build.ps1 -Config Development`.
- Testi del gioco in italiano. Niente accenti nelle stringhe C++ (usare l'apostrofo: `e'`, `piu'`) perché i font del motore non li mostrano sempre bene.
- Per provare velocemente: avvia l'eseguibile con `-testboard` (arrembaggio subito), `-testhelm` (visuale timone)
  e `-testshot` (screenshot della sola finestra di gioco in `Saved/Screenshots`). Non fare screenshot dell'intero
  desktop: possono finirci dentro finestre private.
- Windows PowerShell 5.1 legge i file UTF-8 senza BOM come ANSI: per modificare file con lettere accentate
  usa gli strumenti di modifica dei file, non `Get-Content`/`Set-Content`.
- Non committare `Binaries/`, `Intermediate/`, `Saved/`, `Build/`, `DerivedDataCache/` (già nel `.gitignore`).
- Il gioco è *ispirato* alle storie di pirati dello spazio ma è originale: niente nomi, personaggi o grafica presi da film o giochi esistenti.

## Rilasci

L'eseguibile non va nel repository: si crea con `.\Scripts\build.ps1`, si comprime `Build\Windows`
in uno zip e lo si carica nelle **Releases** di GitHub con un numero di versione (`v0.1.0`, `v0.2.0`...).
