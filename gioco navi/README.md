# Corsari delle Stelle

Videogioco di pirati nello spazio fatto con **Unreal Engine 5.8** (C++).
Guidi la *Cometa Errante*, un veliero con vele solari, in un sistema stellare
pieno di pianeti, asteroidi e navi pirata.

**Obiettivo:** recupera i 5 frammenti della **Carta Astrale**. Quando la carta
è completa compare **Aurelia**, il pianeta perduto dei corsari. Raggiungilo
superando l'ammiraglia pirata che lo sorveglia.

**La nave è tua:** la Cometa è lunga circa 120 metri. Premi **F** per lasciare il
timone e camminare in prima persona sul ponte, scendere dalla botola nella
**stiva** (forziere, casse del bottino, palle di cannone, munizioni) ed entrare
nella **cabina del capitano** a poppa, dove l'**armadio** ti fa cambiare armi e
vestiario. Mentre giri a piedi la nave continua con le vele che avevi impostato.

**Cannoni a mano:** prendi una palla di cannone in stiva (F), portala a un
cannone scarico e premi F per caricarlo. Con F lo usi: miri col mouse e spari col
click. La ciurma ricarica anche da sola, ma lentamente e consumando le palle.

**Arrembaggio:** vicino a una nave pirata premi **B**. Le navi si agganciano
e salti sul ponte nemico **in prima persona** insieme alla tua ciurma. Elimina
l'equipaggio con le armi bianche o da fuoco. Se vinci, il bottino finisce
nella **stiva** (lo vedi anche nelle casse), prendi palle di cannone, a volte
armi o vestiti nuovi, e un prigioniero si unisce alla ciurma. Più la nave
nemica è danneggiata, meno pirati trovi a bordo.

## Comandi

**Al timone** (terza persona; **V** per la prima persona al timone)

| Azione | Tastiera / mouse | Gamepad |
|---|---|---|
| Vele (più/meno spinta) | W / S oppure ↑ / ↓ | grilletti R / L |
| Timone | A / D oppure ← / → | levetta sinistra |
| Cannone di prua | Spazio o click sinistro | A |
| Bordata sinistra / destra | Q / E | dorsali L / R |
| Vento solare (turbo) | Shift sinistro | B |
| Visuale esterna / timone | V (al timone il mouse guarda intorno, C ricentra) | levetta destra (click) |
| Arrembaggio | B vicino a una nave pirata | croce giù |
| Lascia il timone (vai a piedi) | F | Y |

**A piedi** (prima persona, sulla tua nave o durante l'arrembaggio)

| Azione | Tastiera / mouse | Gamepad |
|---|---|---|
| Muoversi / guardare | WASD + mouse | levette |
| Correre / saltare | Shift / Spazio | levetta sx (click) / A |
| Usa (timone, cannone, palle, munizioni, forziere, armadio) | F | Y |
| Al cannone: spara / carica / lascia | click / R / F | grilletto R / X / Y |
| Posa la palla di cannone | G | |
| Attacco | click sinistro | grilletto R |
| Cambia arma | 1 arma bianca, 2 arma da fuoco, rotellina | X |
| Medikit | H | croce su |
| Arrembaggio / torna sulla Cometa | B | croce giù |
| Armadio: colonna / scelta / indossa | A-D / W-S / Spazio | croce / A |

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
cd "gioco-simo-manu\gioco navi"
.\Scripts\build.ps1                     # compila e crea Build\Windows\CorsariStellari.exe
.\Scripts\build.ps1 -Config Development # versione con log, per fare debug
```

Per aprirlo nell'editor: doppio click su `CorsariStellari.uproject`.

Opzioni di test per l'eseguibile: `-testboard` (parte subito un arrembaggio),
`-testhelm` (visuale dal timone), `-testfoot` / `-testdeck` (a piedi sul ponte),
`-testcannon` (a un cannone), `-testhold` (in stiva con del bottino),
`-testcabin` / `-testequip` (cabina e armadio), `-testshot` (salva screenshot della finestra di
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
