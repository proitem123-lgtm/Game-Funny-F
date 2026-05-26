@echo off
setlocal enabledelayedexpansion

:: Create folder
set "folder=champion_png"
mkdir "%folder%" 2>nul

:: Riot Data Dragon version
set "version=14.24.1"

:: Champion list
set champions=Ashe Garen Irelia Caitlyn Sett Diana Lux Annie Leona Jinx Vayne Zed Yasuo Sona Morgana Riven Katarina Ezreal Thresh Draven

echo Downloading champion PNG files...
echo.

for %%C in (%champions%) do (
set "url=https://ddragon.leagueoflegends.com/cdn/%version%/img/champion/%%C.png"

```
powershell -Command ^
"Invoke-WebRequest '!url!' -OutFile '%folder%\%%C.png'"

echo Downloaded %%C.png
```

)

echo.
echo Creating ZIP file...

powershell -Command ^
"Compress-Archive -Path '%folder%*' -DestinationPath 'champions_png.zip' -Force"

echo.
echo Done!
echo ZIP created: champions_png.zip
pause
