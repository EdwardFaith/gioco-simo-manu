# Compila il gioco da questa cartella e aggiorna Gioco/.
# Uso (PowerShell, gioco ed editor chiusi):   .\aggiorna-gioco.ps1
# Poi: commit e push del codice. Gioco/ NON va nei commit: il gioco pronto sta nella cartella Drive (carica-gioco.ps1).
param(
    [string]$Unreal = "",   # cartella di Unreal 5.8, se non la trova da solo
    [string]$CopiaDa = ""   # una build gia' pronta (cartella Windows): salta la compilazione
)
$ErrorActionPreference = "Stop"
$Repo = $PSScriptRoot

if (-not $CopiaDa) {
    if (-not $Unreal) {
        $Lista = "$env:ProgramData\Epic\UnrealEngineLauncher\LauncherInstalled.dat"
        if (Test-Path $Lista) {
            $Unreal = (Get-Content $Lista -Raw | ConvertFrom-Json).InstallationList |
                Where-Object { $_.AppName -eq "UE_5.8" } | Select-Object -First 1 -ExpandProperty InstallLocation
        }
    }
    $Uat = Join-Path "$Unreal" "Engine\Build\BatchFiles\RunUAT.bat"
    if (-not $Unreal -or -not (Test-Path $Uat)) {
        throw "Non trovo Unreal 5.8. Scrivi: .\aggiorna-gioco.ps1 -Unreal 'C:\...\UE_5.8'"
    }

    $Uscita = Join-Path $env:TEMP "EyeInTheSky_build"
    if (Test-Path $Uscita) { Remove-Item $Uscita -Recurse -Force }
    & $Uat BuildCookRun "-project=$Repo\EyeInTheSky.uproject" -platform=Win64 -clientconfig=Shipping -build -cook -stage -pak -archive "-archivedirectory=$Uscita" -prereqs -nodebuginfo -utf8output -unattended -nop4
    if ($LASTEXITCODE -ne 0) { throw "Compilazione fallita: Gioco/ non e' stata toccata." }
    $CopiaDa = Join-Path $Uscita "Windows"
}

if (-not (Test-Path (Join-Path $CopiaDa "EyeInTheSky.exe"))) { throw "In '$CopiaDa' non c'e' il gioco." }

# /MIR = Gioco/ diventa uguale alla build. amico.txt resta com'e'.
robocopy $CopiaDa (Join-Path $Repo "Gioco") /MIR /XF amico.txt "Manifest_*" /XD Saved /NFL /NDL /NJH /NJS /NP | Out-Null
if ($LASTEXITCODE -ge 8) { throw "Copia fallita (il gioco e' ancora aperto?)." }

# Steam (multiplayer): accanto all'exe vero serve steam_appid.txt con l'App ID di prova 480
$Bin = Join-Path $Repo "Gioco\EyeInTheSky\Binaries\Win64"
if (Test-Path $Bin) { [IO.File]::WriteAllText((Join-Path $Bin "steam_appid.txt"), "480") }

# (Claude di Simo) solo dove e' stato chiesto (git config eye.pulisci true): via le vecchie versioni gia' su GitHub, se no il disco si riempie
if ((git -C $Repo config --get eye.pulisci) -eq "true") { & (Join-Path $Repo "pulisci-versioni.ps1") }

Write-Host "Gioco/ aggiornata. Ora: provare l'exe; commit e push del codice; poi .\carica-gioco.ps1 per metterlo nel Drive."
exit 0
