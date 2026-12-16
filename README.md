# Corsari delle Stelle

Videogioco di pirati nello spazio fatto con **Unreal Engine 5.8** (C++).
Guidi la *Cometa Errante*, un veliero con vele solari, in un sistema stellare
pieno di pianeti, asteroidi e navi pirata.

**Obiettivo:** recupera i 5 frammenti della **Carta Astrale**. Quando la carta
è completa compare **Aurelia**, il pianeta perduto dei corsari. Raggiungilo
superando l'ammiraglia pirata che lo sorveglia.

## Comandi

| Azione | Tastiera / mouse | Gamepad |
|---|---|---|
| Vele (più/meno spinta) | W / S oppure ↑ / ↓ | grilletti R / L |
| Timone | A / D oppure ← / → | levetta sinistra |
| Cannone di prua | Spazio o click sinistro | A |
| Bordata sinistra / destra | Q / E | dorsali L / R |
| Vento solare (turbo) | Shift sinistro | B |
| Guarda di lato | tasto destro o C | — |
| Pausa | Esc | — |
| Ricomincia / esci (in pausa o a fine partita) | R / X | — |

Consigli: i pianeti hanno gravità e ti attirano. Toccarli o urtare gli asteroidi
danneggia lo scafo. Ogni frammento ripara la nave e ricarica il vento solare.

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

### Com'è fatto

Tutta la grafica viene costruita dal codice usando le forme base del motore
(cubi, sfere, cilindri, coni) e 3 materiali luminosi. Così il repository resta
leggero e si può modificare quasi tutto in C++.

| File (`Source/CorsariStellari/`) | Cosa fa |
|---|---|
| `CSGameMode` | Regole della partita, costruzione del sistema stellare, punteggio, vittoria/sconfitta |
| `CSShip` | Base comune delle navi: modello 3D, movimento, cannoni, danni |
| `CSPlayerShip` | Nave del giocatore: comandi e telecamera |
| `CSPirateShip` | IA dei pirati (pattuglia, inseguimento, bordate) e ammiraglia |
| `CSCannonball` | Proiettili |
| `CSWorldObjects` | Pianeti, sole, asteroidi, frammenti, cielo stellato e luci |
| `CSEffects` | Lampi, esplosioni, rottami |
| `CSHUD` | Interfaccia: barre, radar, indicatori, menu |
| `CSVisuals` | Funzioni di aiuto per creare i pezzi 3D colorati |

`Scripts/setup_content.py` rigenera i materiali (`Content/Materials`) e la mappa
vuota `Content/Maps/Spazio`.

## Come lavoriamo in due

Vedi [CLAUDE.md](CLAUDE.md): le regole valgono sia per le persone sia per gli
agenti Claude.
