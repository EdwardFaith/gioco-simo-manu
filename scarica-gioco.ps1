# Prende dalla cartella Drive l'ultimo gioco pronto e aggiorna Gioco/ (gioco chiuso). Se c'e' gia', non fa niente.
param([string]$Cartella = "", [string]$Dentro = "")   # per le prove: altra cartella Drive, altra Gioco/
$ErrorActionPreference = "Stop"
$Repo = $PSScriptRoot
if (-not $Dentro) { $Dentro = "$Repo\Gioco" }
if (-not $Cartella) { $Cartella = & "$Repo\cartella-drive.ps1" }
if (-not $Cartella) { throw "Su questo PC non trovo la cartella Drive 'gioco simo manu'. Serve Google Drive per computer con la cartella nel proprio Drive." }
if (-not (Test-Path -LiteralPath "$Cartella\VERSIONE.txt")) { throw "Nella cartella Drive non c'e' ancora nessun gioco." }
$V = @{}
Get-Content -LiteralPath "$Cartella\VERSIONE.txt" | ForEach-Object { $K, $W = $_ -split '=', 2; if ($W) { $V[$K] = $W } }
$Segno = "$Dentro\versione-drive.txt"
$Intero = (Test-Path -LiteralPath "$Dentro\EyeInTheSky.exe") -and (Test-Path -LiteralPath "$Dentro\EyeInTheSky\Content\Paks\EyeInTheSky-Windows.ucas")
if ($Intero -and (Test-Path -LiteralPath $Segno) -and (Get-Content -LiteralPath $Segno -TotalCount 1) -eq $V.sha256) { Write-Host "Gioco/ e' gia' l'ultimo ($($V.codice), $($V.data))."; exit 0 }
if (Get-Process "EyeInTheSky-Win64-Shipping" -ErrorAction SilentlyContinue) { throw "Il gioco e' aperto: chiudilo e riprova." }

$Tmp = Join-Path (Split-Path $Dentro -Qualifier) "\gioco-dal-drive"
if (Test-Path -LiteralPath $Tmp) { Remove-Item -LiteralPath $Tmp -Recurse -Force }
New-Item -ItemType Directory $Tmp | Out-Null
try {
    Copy-Item -LiteralPath "$Cartella\EyeInTheSky.zip" "$Tmp\gioco.zip"
    if ((Get-FileHash -LiteralPath "$Tmp\gioco.zip" -Algorithm SHA256).Hash -ne $V.sha256) { throw "Lo zip nel Drive non e' ancora completo (l'altro lo sta caricando). Riprova fra qualche minuto: Gioco/ non e' stata toccata." }
    & "$env:SystemRoot\System32\tar.exe" -x -f "$Tmp\gioco.zip" -C $Tmp
    if ($LASTEXITCODE -ne 0 -or -not (Test-Path "$Tmp\Gioco\EyeInTheSky.exe")) { throw "Zip rovinato: Gioco/ non e' stata toccata." }
    robocopy "$Tmp\Gioco" $Dentro /MIR /XF amico.txt /XD Saved /NFL /NDL /NJH /NJS /NP | Out-Null
    if ($LASTEXITCODE -ge 8) { throw "Copia fallita (il gioco e' ancora aperto?)." }
    [IO.File]::WriteAllLines($Segno, @($V.sha256))
} finally { Remove-Item -LiteralPath $Tmp -Recurse -Force -ErrorAction SilentlyContinue }
Write-Host "Gioco/ aggiornata: $($V.codice), $($V.data). $($V.novita)"
exit 0
