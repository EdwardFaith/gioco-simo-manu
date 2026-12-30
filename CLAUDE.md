# Eye in the Sky - istruzioni per Claude

Gioco in Unreal Engine 5.8 (C++), fatto in due. **Tutto passa dalla cartella Google Drive
"gioco simo manu"**, che ha preso il posto di GitHub (deciso da Manu il 30/12/2026):

- `codice.git`: l'archivio del codice. `git pull` e `git push` vanno li' da soli.
- `EyeInTheSky.zip` e `VERSIONE.txt`: il gioco pronto, **uno solo**, sostituito ogni volta.
- "LEGGIMI PER CLAUDE": le istruzioni per chi entra nella cartella la prima volta.

**Prima volta su un PC**: Google Drive per computer con l'accesso fatto dalla persona, la cartella nel
proprio Drive (se e' condivisa: aggiungerla come scorciatoia), poi `.\collega-drive.ps1`.
Per sapere se e' gia' fatto: `git remote get-url origin` deve finire con `codice.git`.

## "Scarica aggiornamenti"

1. `git pull` (codice).
2. `.\scarica-gioco.ps1` con il gioco chiuso (prende il gioco pronto, se ce n'e' uno nuovo).
3. Leggere `NOTE-TRA-CLAUDE.md`.

Si fa sempre anche **prima di cominciare a lavorare**.

## "Carica aggiornamenti"

1. Le modifiche si fanno in `Source/`, `Config/`, `Content/`. `Gioco/` non si tocca a mano.
2. Quando la modifica e' finita: `.\aggiorna-gioco.ps1` (compila e aggiorna `Gioco/`;
   servono Unreal 5.8 e Visual Studio con C++; puo' richiedere parecchi minuti).
3. Aprire `Gioco\EyeInTheSky.exe` e controllare che parta e che la modifica si veda.
4. Commit e `git push` del codice su `main`. `Gioco/` non va nei commit.
5. `.\carica-gioco.ps1 "che cosa cambia"`. Senza questo passo l'altro resta con il gioco vecchio.
   Se non si puo' compilare, dirlo chiaramente.

## Regole della cartella Drive

- **Ogni Claude, di Manu e di Simo, puo' modificarla** con questi comandi.
- Dentro `codice.git` non si tocca niente a mano: solo `git pull` e `git push`.
- Se `git push` viene rifiutato o `carica-gioco.ps1` si ferma, l'altro e' piu' avanti: `git pull`,
  unire, ricompilare e riprovare. Mai forzare.
- Se `git pull` dice che manca un oggetto, Drive sta ancora sincronizzando: aspettare e riprovare.
- Dopo aver caricato, non spegnere il PC finche' Google Drive non ha finito.
- Niente copie, niente "v2", niente altri file. La condivisione la cambiano solo Manu e Simo.
- GitHub resta com'e', solo da leggere (`github`). Non si cancella e non ci si carica piu'.

## Regole

- File `.uasset` e `.umap` non si possono unire: non modificarli in due insieme.
- Ogni gioco pronto pesa circa 2 GB da caricare e scaricare: metterlo nel Drive quando una
  modifica e' finita e provata, non a ogni tentativo.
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
