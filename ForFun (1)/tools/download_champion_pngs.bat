@echo off
setlocal enabledelayedexpansion

:: Creates champion_png folder and downloads all 40 champion icons from Riot Data Dragon
:: Just run this from the game directory

set "folder=champion_png"
if not exist "%folder%" mkdir "%folder%"

:: Riot Data Dragon latest stable version
set "version=14.24.1"
set "base=https://ddragon.leagueoflegends.com/cdn/%version%/img/champion"

echo ============================================
echo Downloading 40 TFT Champion PNGs...
echo Using Data Dragon v%version%
echo ============================================

:: ALL 40 CHAMPIONS — downloads will skip if file already exists
set champs=Ashe Garen Annie Nidalee Olaf Warwick Maokai Kassadin TwistedFate Vi Tristana Ziggs Caitlyn Irelia Lux Leona Vayne Ezreal Sona KhaZix Gangplank Shyvana Sett Diana Jinx Morgana Riven Katarina Nocturne Veigar Zed Yasuo Draven Thresh Ahri Jax AurelionSol Kayle Lillia Samira

:loop
if "!champs!"=="" goto end
for /f "tokens=1*" %%a in ("!champs!") do (
    set "champ=%%a"
    set "champs=%%b"
    set "outfile=%folder%\%%a.png"
    if not exist "!outfile!" (
        echo Downloading %%a...
        powershell -Command "try { Invoke-WebRequest -Uri '%base%/%%a.png' -OutFile '!outfile!' -ErrorAction Stop; Write-Host '  OK' } catch { Write-Host '  FAILED - %%a' }"
    ) else (
        echo Skipping %%a (already exists)
    )
    goto loop
)
:end

echo.
echo ============================================
echo Download complete!
echo Files saved to: %folder%\
echo ============================================
dir /b %folder%\*.png 2>nul | find /c /v "" && echo champions downloaded
pause