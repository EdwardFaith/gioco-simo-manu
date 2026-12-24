# Toglie da questo PC le vecchie versioni del gioco (file LFS) gia' salvate su GitHub.
# Restano: la versione di adesso, quello che non e' ancora stato pubblicato, e quello che GitHub non conferma di avere.
# Uso:   .\pulisci-versioni.ps1            (una volta)
#        git config eye.pulisci true       (da li' in poi lo fa da solo aggiorna-gioco.ps1, su questo PC)
Push-Location $PSScriptRoot
git -c lfs.pruneoffsetdays=0 -c lfs.fetchrecentrefsdays=0 -c lfs.fetchrecentcommitsdays=0 lfs prune --verify-remote --verify-unreachable --when-unverified=continue
if ($LASTEXITCODE -ne 0) { Write-Host "Vecchie versioni non tolte (senza rete?): si riprova la prossima volta." }
Pop-Location
exit 0
