# UNA VOLTA SOLA PER PC: da qui in poi git pull e git push usano la cartella Drive "gioco simo manu" al posto di GitHub.
# GitHub non si cancella: resta come "github", solo da leggere.
param([string]$Cartella = "", [string]$Progetto = $PSScriptRoot)   # per le prove: altra cartella Drive, altra copia del progetto
$ErrorActionPreference = "Stop"
function Vai { & git -C $Progetto @args; if ($LASTEXITCODE -ne 0) { throw "git $($args -join ' '): non riuscito." } }
if (-not $Cartella) { $Cartella = & "$PSScriptRoot\cartella-drive.ps1" }
if (-not $Cartella) { throw "Su questo PC non trovo la cartella Drive 'gioco simo manu'. Serve Google Drive per computer, con la cartella nel proprio Drive." }
$Archivio = ("$Cartella\codice.git") -replace '\\', '/'
$Main = (Test-Path -LiteralPath "$Archivio/refs/heads/main") -or (Test-Path -LiteralPath "$Archivio/packed-refs")
if (-not (Test-Path -LiteralPath "$Archivio/HEAD") -or -not $Main) { throw "Nella cartella non c'e' ancora l'archivio codice.git, oppure Drive lo sta ancora scaricando. Riprova fra poco." }

# git non si fida da solo di una cartella che sta su Drive: glielo si dice solo per questa
if (@(git config --global --get-all safe.directory) -notcontains $Archivio) { git config --global --add safe.directory $Archivio }

$Ora = "$(git -C $Progetto config --get remote.origin.url)"
if ($Ora -ne $Archivio) {
    if ($Ora) {
        if (git -C $Progetto config --get remote.github.url) { Vai remote remove origin } else { Vai remote rename origin github }
    }
    Vai remote add origin $Archivio
}
Vai fetch -q origin
Vai branch -q --set-upstream-to=origin/main main
Write-Host "Fatto: il codice adesso passa dalla cartella Drive. Ora: git pull, poi .\scarica-gioco.ps1"
exit 0
