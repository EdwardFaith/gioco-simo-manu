# Compila il gioco e crea l'eseguibile in Build\Windows\CorsariStellari.exe
#
#   .\Scripts\build.ps1                  # versione Shipping (quella da distribuire)
#   .\Scripts\build.ps1 -Config Development
#   .\Scripts\build.ps1 -SkipContent     # non rigenera materiali e mappa
#
# Se Unreal e' installato altrove: $env:UE_ROOT = "D:\Epic\UE_5.8"
param(
    [ValidateSet("Shipping", "Development")]
    [string]$Config = "Shipping",
    [switch]$SkipContent
)

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
$Project = Join-Path $Root "CorsariStellari.uproject"
$UE = if ($env:UE_ROOT) { $env:UE_ROOT } else { "C:\Program Files\Epic Games\UE_5.8" }
$Build = Join-Path $UE "Engine\Build\BatchFiles\Build.bat"
$Editor = Join-Path $UE "Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$UAT = Join-Path $UE "Engine\Build\BatchFiles\RunUAT.bat"

Write-Host "== 1/3 Compilo l'editor del progetto" -ForegroundColor Cyan
& $Build CorsariStellariEditor Win64 Development "-Project=$Project" -WaitMutex
if ($LASTEXITCODE -ne 0) { throw "Compilazione editor fallita" }

if (-not $SkipContent) {
    Write-Host "== 2/3 Creo materiali e mappa" -ForegroundColor Cyan
    & $Editor $Project -run=pythonscript "-script=$(Join-Path $PSScriptRoot 'setup_content.py')" -unattended -nop4 -nosplash -stdout
    if ($LASTEXITCODE -ne 0) { throw "Creazione contenuti fallita" }
}

Write-Host "== 3/3 Impacchetto il gioco ($Config)" -ForegroundColor Cyan
& $UAT BuildCookRun "-project=$Project" -noP4 -platform=Win64 "-clientconfig=$Config" `
    -build -cook -stage -pak -iostore -archive "-archivedirectory=$(Join-Path $Root 'Build')" -utf8output
if ($LASTEXITCODE -ne 0) { throw "Impacchettamento fallito" }

Write-Host "Fatto! Eseguibile: $(Join-Path $Root 'Build\Windows\CorsariStellari.exe')" -ForegroundColor Green
