# Eye in the Sky

## Avvio del restyling su Windows 64 bit

1. Scarica il ramo `codex/eye-restyling` con GitHub Desktop o Git con LFS. Aspetta che finisca il download dei file grandi. Lo ZIP di GitHub e le vecchie release non contengono tutto il necessario.
2. Apri **`Gioco\Avvia-Restyling.cmd`**. La prima volta tieni almeno 500 MB liberi. Il programma usa Git per applicare la patch a una copia del gioco e verifica il risultato con SHA-256. Non servono Unreal o privilegi di amministratore.
3. Per giocare ancora, usa lo stesso comando. La copia aggiornata rimane accanto al programma originale. Puoi avviare la versione precedente da `Gioco\EyeInTheSky.exe`.

Usate entrambi lo stesso ramo e lo stesso comando di avvio. Il multiplayer e la compatibilità con i vecchi salvataggi non sono stati verificati con questo aggiornamento.

## Giocare in due

Aprite il gioco tutti e due: si collega da solo via internet, anche da case diverse, senza programmi e senza
indirizzi IP. Vi vedete se in `Gioco\amico.txt` avete la stessa `stanza=`. Si passa solo la posizione, tramite il
server pubblico di messaggi broker.hivemq.com. Nemici, blocchi, veicoli e nave restano separati.

## Codice

Unreal Engine 5.8, C++. Il progetto serve solo a chi vuole modificare il gioco.
[Pagina del gioco](https://edwardfaith.github.io/gioco-simo-manu/)
