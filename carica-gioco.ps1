# Mette il gioco pronto (Gioco/) nella cartella Drive: UN SOLO zip, sempre lo stesso, sostituito ogni volta.
# Uso:   .\carica-gioco.ps1 "che cosa e' cambiato"      (dopo aver provato l'exe e fatto il push del codice)
param(
    [string]$Novita = "",
    [string]$Cartella = "",   # al posto della cartella Drive (per le prove)
    [switch]$Forza            # sostituisce anche se nel Drive c'e' un gioco fatto con codice che qui manca
)
$ErrorActionPreference = "Stop"
$Repo = $PSScriptRoot
if (-not (Test-Path "$Repo\Gioco\EyeInTheSky.exe")) { throw "Gioco/ non c'e': prima .\aggiorna-gioco.ps1" }
if (-not $Cartella) { $Cartella = & "$Repo\cartella-drive.ps1" }
$Codice = (git -C $Repo rev-parse --short=10 HEAD).Trim()

# come un push: non si passa sopra a un gioco fatto con codice che non si ha
if ($Cartella -and (Test-Path -LiteralPath "$Cartella\VERSIONE.txt") -and -not $Forza) {
    $La = Get-Content -LiteralPath "$Cartella\VERSIONE.txt" | Where-Object { $_ -match '^codice=(\w+)' } | ForEach-Object { $Matches[1] } | Select-Object -First 1
    if ($La) {
        $Prima = $ErrorActionPreference; $ErrorActionPreference = "SilentlyContinue"
        git -C $Repo merge-base --is-ancestor $La HEAD 2>$null | Out-Null
        $Ok = $LASTEXITCODE -eq 0
        $ErrorActionPreference = $Prima
        if (-not $Ok) { throw "Nel Drive c'e' un gioco fatto col codice $La, che qui manca. Prima git pull e .\aggiorna-gioco.ps1, poi riprova." }
    }
}

$Dove = Join-Path (Split-Path $Repo -Qualifier) "\gioco-per-drive"
New-Item -ItemType Directory -Force $Dove | Out-Null
$Zip = "$Dove\EyeInTheSky.zip"
Remove-Item -LiteralPath $Zip -Force -ErrorAction SilentlyContinue
& "$env:SystemRoot\System32\tar.exe" -a -c -f $Zip -C $Repo --exclude "Gioco/EyeInTheSky/Saved" --exclude "Gioco/versione-drive.txt" Gioco
if ($LASTEXITCODE -ne 0) { throw "Zip non riuscito." }
$Righe = @("codice=$Codice", "data=$(Get-Date -Format 'yyyy-MM-dd HH:mm')", "peso=$((Get-Item -LiteralPath $Zip).Length)",
    "sha256=$((Get-FileHash -LiteralPath $Zip -Algorithm SHA256).Hash)", "novita=$Novita")
[IO.File]::WriteAllLines("$Dove\VERSIONE.txt", $Righe)

if (-not $Cartella) {
    Write-Host "Su questo PC non trovo la cartella Drive. I due file da metterci (sostituendo quelli vecchi) sono in ${Dove}: EyeInTheSky.zip e VERSIONE.txt"
    exit 2
}
Copy-Item -LiteralPath $Zip "$Cartella\EyeInTheSky.zip" -Force
Copy-Item -LiteralPath "$Dove\VERSIONE.txt" "$Cartella\VERSIONE.txt" -Force
Remove-Item -LiteralPath $Dove -Recurse -Force
[IO.File]::WriteAllLines("$Repo\Gioco\versione-drive.txt", @(($Righe | Where-Object { $_ -like "sha256=*" }).Substring(7)))
Write-Host "Gioco ($Codice) messo nel Drive: $Cartella. Google Drive lo carica da solo: non spegnere il PC finche' non ha finito."
exit 0
