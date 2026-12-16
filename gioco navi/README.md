# Corsari delle Stelle

Videogioco di pirati nello spazio fatto con **Unreal Engine 5.8** (C++).
Guidi la *Cometa Errante*, un veliero con vele solari, in un sistema stellare
pieno di pianeti, asteroidi e navi pirata.

**Obiettivo:** recupera i 5 frammenti della **Carta Astrale**. Quando la carta
è completa compare **Aurelia**, il pianeta perduto dei corsari. Raggiungilo
superando l'ammiraglia pirata che lo sorveglia.

**Arrembaggio:** avvicinati a una nave pirata e premi **F**. Le navi si agganciano
e salti sul ponte nemico **in prima persona** insieme alla tua ciurma. Elimina
l'equipaggio con la sciabola o la pistola a plasma. Se vinci, il bottino finisce
nella **stiva**, la nave si ripara, ricevi munizioni e un medikit, e un
prigioniero si unisce alla ciurma. Più la nave nemica è danneggiata, meno pirati
trovi a bordo.

## Comandi

**Alla guida della nave** (terza persona; **V** per la prima persona al timone)

| Azione | Tastiera / mouse | Gamepad |
|---|---|---|
| Vele (più/meno spinta) | W / S oppure ↑ / ↓ | grilletti R / L |
| Timone | A / D oppure ← / → | levetta sinistra |
| Cannone di prua | Spazio o click sinistro | A |
| Bordata sinistra / destra | Q / E | dorsali L / R |
| Vento solare (turbo) | Shift sinistro | B |
| Visuale esterna / timone | V (al timone il mouse guarda intorno, C ricentra) | levetta destra (click) |
| Arrembaggio | F vicino a una nave pirata | Y |

**A piedi durante l'arrembaggio** (prima persona)

| Azione | Tastiera / mouse | Gamepad |
|---|---|---|
| Muoversi / guardare | WASD + mouse | levette |
| Correre / saltare | Shift / Spazio | levetta sx (click) / A |
| Attacco | click sinistro (sciabola: un colpo; pistola: tieni premuto) | grilletto R |
| Cambia arma | 1 sciabola, 2 pistola, rotellina | X |
| Medikit | H | croce su |
| Torna sulla nave (bottino o ritirata) | F | Y |

**Sempre:** I o Tab per inventario e stiva, Esc per la pausa (in pausa R ricomincia, X esce).

Consigli: i pianeti hanno gravità e ti attirano. Toccarli o urtare gli asteroidi
danneggia lo scafo. Ogni frammento ripara la nave e ricarica il vento solare.
Se cadi dal ponte durante un arrembaggio la ciurma ti ripesca, ma perdi vita.

## Giocare

Scarica lo zip dalla pagina **Releases** del repository, estrailo e avvia
`CorsariStellari.exe`.

## Sviluppare

Requisiti: Unreal Engine 5.8, Visual Studio 2022 (workload "Sviluppo di giochi con C++").

```powershell
git clone https://github.com/EdwardFaith/gioco-simo-manu.git
cd gioco-simo-manu
.\Scripts\build.ps1                     # compila e crea Build\Windows\CorsariStellari.exe
.\Scripts\build.ps1 -Config Development # versione con log, per fare debug
```

Per aprirlo nell'editor: doppio click su `CorsariStellari.uproject`.

Opzioni di test per l'eseguibile: `-testboard` (parte subito un arrembaggio),
`-testhelm` (visuale dal timone), `-testshot` (salva screenshot della finestra di
gioco in `Saved/Screenshots`).

### Com'è fatto

Tutta la grafica viene costruita dal codice usando le forme base del motore
(cubi, sfere, cilindri, coni) e 3 materiali luminosi. Così il repository resta
leggero e si può modificare quasi tutto in C++.

| File (`Source/CorsariStellari/`) | Cosa fa |
|---|---|
| `CSGameMode` | Regole della partita, sistema stellare, arrembaggi, bottino, vittoria/sconfitta |
| `CSShip` | Base comune delle navi: modello 3D, ponte calpestabile, movimento, cannoni, danni |
| `CSPlayerShip` | Nave del giocatore: comandi, telecamera esterna e visuale dal timone |
| `CSPirateShip` | IA dei pirati (pattuglia, inseguimento, bordate) e ammiraglia |
| `CSBoarding` | Arrembaggio: capitano in prima persona, pirati a piedi (nemici e ciurma), colpi |
| `CSInventory` | Inventario del capitano e stiva con il bottino |
| `CSCannonball` | Palle di cannone |
| `CSWorldObjects` | Pianeti, sole, asteroidi, frammenti, cielo stellato e luci |
| `CSEffects` | Lampi, esplosioni, rottami |
| `CSHUD` | Interfaccia: barre, radar, indicatori, inventario, menu |
| `CSVisuals` | Funzioni di aiuto per creare i pezzi 3D colorati |

`Scripts/setup_content.py` rigenera i materiali (`Content/Materials`) e la mappa
vuota `Content/Maps/Spazio`.

## Come lavoriamo in due

Vedi [CLAUDE.md](CLAUDE.md): le regole valgono sia per le persone sia per gli
agenti Claude.
