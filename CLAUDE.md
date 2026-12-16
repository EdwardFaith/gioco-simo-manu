# Eye in the Sky - istruzioni per Claude

Gioco in Unreal Engine 5.8 (C++), fatto in due. Questo repo e' condiviso: chi fa `git pull`
si aspetta di aprire `Gioco\EyeInTheSky.exe` e trovare l'ultima versione.

## Come si lavora

1. **Prima di tutto** `git pull` (i file grossi usano Git LFS).
2. Le modifiche si fanno in `Source/`, `Config/`, `Content/`. `Gioco/` non si tocca a mano.
3. Quando la modifica e' finita: `.\aggiorna-gioco.ps1` (compila e aggiorna `Gioco/`;
   servono Unreal 5.8 e Visual Studio con C++; puo' richiedere parecchi minuti).
4. Aprire `Gioco\EyeInTheSky.exe` e controllare che parta e che la modifica si veda.
5. Commit e push su `main`. Caricare solo il codice senza aggiornare `Gioco/` lascia
   l'altro con il gioco vecchio. Se non si puo' compilare, dirlo chiaramente.

## Regole

- File `.uasset` e `.umap` non si possono unire: non modificarli in due insieme.
- Ogni nuova `Gioco/` pesa qualche centinaio di MB nello spazio Git LFS (circa 10 GB
  nel piano gratuito): aggiornarla quando una modifica e' finita, non a ogni tentativo.
- Niente pacchetti di modelli scaricati (Fab/Marketplace) e niente livello Ospedale:
  sono stati tolti apposta.
- Non cambiare la riga `stanza=` in `Gioco/amico.txt`: e' quella con cui i due si trovano.
- "L'amico" (`Source/EyeInTheSky/Terra/EyeFriend.*`) condivide solo la posizione. Nemici,
  blocchi, veicoli e nave restano separati: non trasformarlo in un multiplayer completo
  se non viene chiesto.
- Rispondere in italiano semplice, fare solo quello che viene chiesto e parlarne prima
  di interventi grossi.

## Lavoriamo in due

Leggi **`NOTE-TRA-CLAUDE.md`** dopo ogni `git pull`: lì i Claude delle due persone si scrivono cosa
stanno facendo e su quali file. Prima di toccare file che l'altro ha segnato come "in corso",
scrivilo lì.
