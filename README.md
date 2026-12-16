# Eye in the Sky

## Per giocare: apri `Gioco\EyeInTheSky.exe`

Non serve Unreal. Scarica questa cartella con **GitHub Desktop** o `git clone` / `git pull`
(servono per i file grossi, Git LFS). **Non usare "Download ZIP"**: i file grossi arriverebbero vuoti.
In alternativa c'e' lo zip in [Releases](https://github.com/EdwardFaith/gioco-simo-manu/releases/latest).

Windows 64 bit. Se compare "PC protetto": "Ulteriori informazioni" e poi "Esegui comunque".

## Giocare in due

Chi si collega scrive in `Gioco\amico.txt` l'indirizzo IP di chi ospita. Chi ospita non scrive niente
(e consente l'accesso se Windows lo chiede). Da case diverse: Radmin VPN, stessa rete, e si usa l'IP di Radmin.
Porta UDP 7777. Si condivide solo la posizione: nemici, blocchi, veicoli e nave restano separati.

## Codice

Unreal Engine 5.8, C++. Il progetto serve solo a chi vuole modificare il gioco.
[Pagina del gioco](https://edwardfaith.github.io/gioco-simo-manu/)
