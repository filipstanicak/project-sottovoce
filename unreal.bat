@echo off
setlocal
REM ===========================================================================
REM  Project Sottovoce - the UNREAL build (ADR-0028): a match against five others.
REM
REM    unreal.bat            build what changed, then play in a window
REM    unreal.bat editor     build what changed, then open the editor
REM
REM  WASD walk, mouse look, Shift run (tap, then hold: sprint), Ctrl blend-walk,
REM  middle mouse scan the crowd. Left button kills, right button stuns, Q smoke, F another
REM  face, Tab the standings, Esc pause. The menus take mouse, arrows and pad.
REM  Walk into a company and let go of the keys: it takes you along until you walk out.
REM
REM  Space vaults, and run or walk at a wall it jumps up and takes hold. On a wall:
REM    W A S D            climbs, hand over hand; letting go of them hangs
REM    Space with W A D   LEAPS up, left or right, to the next window or ledge
REM    Space alone        pushes off backwards;  Space with S  lets go
REM    Space kept down    in a fall catches the next thing that goes by
REM  One machine only so far: docs/40_backlog/UNREAL_MIGRATION.md says what is missing.
REM
REM  Set UE_ROOT if the engine is somewhere else.
REM ===========================================================================

if "%UE_ROOT%"=="" set "UE_ROOT=%USERPROFILE%\Epic Games\UE_5.9"
set "PROJECT=%~dp0unreal\Sottovoce.uproject"
set "CONTENT=%~dp0unreal\Content"

if not exist "%UE_ROOT%\Engine\Build\BatchFiles\Build.bat" (
    echo.
    echo   Unreal 5.9 is not at %UE_ROOT%. Set UE_ROOT to its folder.
    echo.
    pause
    exit /b 1
)

REM THE ART IS IN A PRIVATE REPOSITORY. Without it the district is grey boxes, which still
REM works, so a refusal here is not the end.
if not exist "%CONTENT%\Maps" (
    echo   Fetching the district and the figures, about 500 MB, once...
    git clone https://github.com/filipstanicak/sottovoce-content.git "%CONTENT%"
) else (
    REM The code and the art move together. Without a network, what is here still plays.
    git -C "%CONTENT%" pull --ff-only --quiet
)

echo   Building what changed...
call "%UE_ROOT%\Engine\Build\BatchFiles\Build.bat" SottovoceEditor Win64 Development "-Project=%PROJECT%" -WaitMutex
if errorlevel 1 (
    echo.
    echo   It did not build. The first line with "error" above says why.
    echo.
    pause
    exit /b 1
)

if /i "%~1"=="editor" (
    start "" "%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" "%PROJECT%"
    exit /b 0
)
echo   Starting. The first start prepares the shaders and can take some minutes.
start "" "%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" "%PROJECT%" -game -windowed -ResX=1920 -ResY=1080 -nosplash
