# Eye in the Sky

## Per giocare: apri `Gioco\EyeInTheSky.exe`

Non serve Unreal. Scarica questa cartella con **GitHub Desktop** o `git clone` / `git pull`
(servono per i file grossi, Git LFS). **Non usare "Download ZIP"**: i file grossi arriverebbero vuoti.
In alternativa c'e' lo zip in [Releases](https://github.com/EdwardFaith/gioco-simo-manu/releases/latest).

Windows 64 bit. Se compare "PC protetto": "Ulteriori informazioni" e poi "Esegui comunque".

## Giocare in due

Aprite il gioco tutti e due: si collega da solo via internet, anche da case diverse, senza programmi e senza
indirizzi IP. Vi vedete se in `Gioco\amico.txt` avete la stessa `stanza=`. Si passa solo la posizione, tramite il
server pubblico di messaggi broker.hivemq.com. Nemici, blocchi, veicoli e nave restano separati.

## Codice

Unreal Engine 5.8, C++. Il progetto serve solo a chi vuole modificare il gioco.
[Pagina del gioco](https://edwardfaith.github.io/gioco-simo-manu/)
