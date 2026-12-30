# Trova sul PC la cartella Drive "gioco simo manu" (serve il programma Google Drive per computer).
# Se sta in un posto strano:   git config eye.drive "X:\percorso\gioco simo manu"
$Nome = "gioco simo manu"
$Scelta = git -C $PSScriptRoot config --get eye.drive
if ($Scelta) { if (Test-Path -LiteralPath $Scelta) { return $Scelta } else { return $null } }
$Radici = @("$env:USERPROFILE") + @([IO.DriveInfo]::GetDrives() | Where-Object { $_.IsReady } | ForEach-Object { $_.Name.TrimEnd('\') })
foreach ($R in $Radici) {
    foreach ($D in "Il mio Drive", "My Drive") {
        $P = "$R\$D\$Nome"
        if (Test-Path -LiteralPath $P) { return $P }
    }
    # cartella condivisa da un altro, aggiunta al proprio Drive come scorciatoia
    $S = "$R\.shortcut-targets-by-id"
    if (Test-Path -LiteralPath $S) {
        $T = Get-ChildItem -LiteralPath $S -Force -Directory -ErrorAction SilentlyContinue |
            ForEach-Object { Join-Path $_.FullName $Nome } | Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1
        if ($T) { return $T }
    }
}
return $null
