@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "BIN=%~dp0EyeInTheSky\Binaries\Win64"
set "NAME=EyeInTheSky-Win64-Shipping.exe"
set "PARTS=%~dp0Aggiornamento"
set "GAME=%BIN%\EyeInTheSky-Restyling.exe"
set "TARGET=A1CF1FD62DD2C532C12860BA4584426D7AA0E4856B3D1B6612F51420D896C561"
if not exist "%~dp0EyeInTheSky\Content\Detail\O_Nucleo.eye" goto missing
if exist "%GAME%" (
    call :verify "%GAME%" %TARGET%
    if not errorlevel 1 goto play
)
call :verify "%BIN%\%NAME%" %TARGET%
if not errorlevel 1 (
    set "GAME=%BIN%\%NAME%"
    goto play
)
echo Preparazione del gioco al primo avvio...
call :verify "%BIN%\%NAME%" 340396F015360DA752A099323BBF3C53B591EC01B2E9F48F004EAE6CFF08C529
if errorlevel 1 goto missing
set "GIT="
for /f "delims=" %%G in ('where git.exe 2^>nul') do if not defined GIT set "GIT=%%G"
if not defined GIT for /d %%D in ("%LOCALAPPDATA%\GitHubDesktop\app-*") do if exist "%%~fD\resources\app\git\cmd\git.exe" set "GIT=%%~fD\resources\app\git\cmd\git.exe"
if not defined GIT goto missing
set "TMPGAME=%TEMP%\EyeRestyling-%RANDOM%-%RANDOM%"
mkdir "%TMPGAME%" || goto failed
set "PATCH=%TMPGAME%\Restyling.patch"
copy /b "%PARTS%\Restyling.part0"+"%PARTS%\Restyling.part1"+"%PARTS%\Restyling.part2"+"%PARTS%\Restyling.part3"+"%PARTS%\Restyling.part4"+"%PARTS%\Restyling.part5"+"%PARTS%\Restyling.part6"+"%PARTS%\Restyling.part7"+"%PARTS%\Restyling.part8"+"%PARTS%\Restyling.part9" "%PATCH%" >nul || goto failed
call :verify "%PATCH%" E73CD2F031741CFFE99B6BB0EE19F99D6CEC6C14CB61BE915ED8D4E8ABE68083
if errorlevel 1 goto missing
copy /b "%BIN%\%NAME%" "%TMPGAME%\%NAME%" >nul || goto failed
"%GIT%" -C "%TMPGAME%" apply --no-index -p2 "%PATCH%" || goto failed
call :verify "%TMPGAME%\%NAME%" %TARGET%
if errorlevel 1 goto failed
move /y "%TMPGAME%\%NAME%" "%GAME%" >nul || goto failed
del "%PATCH%"
rmdir "%TMPGAME%"
call :verify "%GAME%" %TARGET%
if errorlevel 1 goto failed
:play
if /I "%~1"=="--prepara" exit /b 0
start "" /D "%BIN%" "%GAME%"
exit /b 0

:verify
set "FILE_TO_CHECK=%~1"
powershell.exe -NoProfile -NonInteractive -Command "if ((Get-FileHash -LiteralPath $env:FILE_TO_CHECK -Algorithm SHA256 -ErrorAction Stop).Hash -ne '%~2') {exit 1}"
exit /b %errorlevel%

:missing
echo Scarica tutto il ramo codex/eye-restyling con GitHub Desktop o Git LFS.
echo Il download ZIP e le versioni di altri rami non sono compatibili.
goto end
:failed
echo Aggiornamento non riuscito. Chiudi il gioco e verifica lo spazio su disco.
:end
if /I not "%~1"=="--prepara" pause
exit /b 1
