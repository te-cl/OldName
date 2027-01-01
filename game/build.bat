@echo off
setlocal enabledelayedexpansion

rem Build OldName.exe: 32-bit MinGW static Win32/GDI executable, Windows XP SP3 compatible.
set "ROOT=%~dp0"
set "SRC=%ROOT%src"
set "OBJ=%ROOT%build\obj"
set "OUT=%ROOT%OldName.exe"

set "MINGW="
if exist "%ROOT%..\..\.tools\mingw32\mingw32\bin\g++.exe" set "MINGW=%ROOT%..\..\.tools\mingw32\mingw32\bin"
if not defined MINGW if exist "%ROOT%..\.tools\mingw32\mingw32\bin\g++.exe" set "MINGW=%ROOT%..\.tools\mingw32\mingw32\bin"
if defined MINGW_BIN set "MINGW=%MINGW_BIN%"
if defined MINGW set "PATH=%MINGW%;%PATH%"

where g++ >nul 2>nul
if errorlevel 1 (
    echo MinGW g++ not found. Put its bin directory on PATH or set MINGW_BIN.
    exit /b 1
)
where windres >nul 2>nul
if errorlevel 1 (
    echo MinGW windres not found.
    exit /b 1
)

if not exist "%OBJ%" mkdir "%OBJ%"
set "TMP=%ROOT%work\tmp"
if not exist "%TMP%" mkdir "%TMP%"
set "TEMP=%TMP%"

set "CXXFLAGS=-std=c++17 -m32 -O2 -D_WIN32_WINNT=0x0501 -DWINVER=0x0501 -DUNICODE -D_UNICODE -finput-charset=UTF-8 -fexec-charset=UTF-8 -I"%SRC%""
set "LDFLAGS=-m32 -mwindows -static -static-libgcc -static-libstdc++ -s"

echo [1/4] Compiling resources
windres -I "%SRC%" -i "%SRC%\app.rc" -o "%OBJ%\app_res.o"
if errorlevel 1 exit /b 1

set "ART=on_art_fallback"
if exist "%SRC%\art_oldname.cpp" set "ART=art_oldname"
echo [2/4] Compiling sources (art=%ART%)
for %%F in (util art audio on_story on_codex on_game on_render on_update on_main) do (
    g++ %CXXFLAGS% -w -c "%SRC%\%%F.cpp" -o "%OBJ%\%%F.o"
    if errorlevel 1 (
        echo Compile failed: %%F.cpp
        exit /b 1
    )
)
g++ %CXXFLAGS% -w -c "%SRC%\%ART%.cpp" -o "%OBJ%\%ART%.o"
if errorlevel 1 (
    echo Compile failed: %ART%.cpp
    exit /b 1
)

echo [3/4] Linking
if exist "%OUT%" del /F /Q "%OUT%" >nul 2>nul
g++ %LDFLAGS% -o "%OUT%" ^
    "%OBJ%\util.o" "%OBJ%\art.o" "%OBJ%\audio.o" "%OBJ%\on_story.o" "%OBJ%\on_codex.o" ^
    "%OBJ%\on_game.o" "%OBJ%\on_render.o" "%OBJ%\on_update.o" "%OBJ%\on_main.o" "%OBJ%\%ART%.o" "%OBJ%\app_res.o" ^
    -lgdi32 -luser32 -lshell32 -lole32 -lwinmm
if errorlevel 1 (
    echo Link failed.
    exit /b 1
)

echo [4/4] Done
for %%A in ("%OUT%") do echo Output: %%A  (%%~zA bytes)
echo Data is not copied by this script: game\data is the runtime data directory.
exit /b 0
