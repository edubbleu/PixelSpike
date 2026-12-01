@echo off
setlocal
rem Builds PixelSpike.exe with g++ (WinLibs GCC).
rem Only PixelSpike.cpp is compiled: it pulls in the .h files itself.
cd /d "%~dp0"

rem If g++ / windres aren't on PATH, check a few common WinLibs folders.
where g++ >nul 2>&1
if errorlevel 1 (
    for %%D in (
        "C:\winlibs\mingw64\bin"
        "C:\winlibs\mingw32\bin"
        "C:\mingw64\bin"
        "C:\mingw32\bin"
        "%USERPROFILE%\winlibs\mingw64\bin"
        "%USERPROFILE%\winlibs\mingw32\bin"
        "%LOCALAPPDATA%\winlibs\mingw64\bin"
        "%LOCALAPPDATA%\winlibs\mingw32\bin"
    ) do (
        if exist "%%~D\g++.exe" (
            set "PATH=%%~D;%PATH%"
            goto found_gcc
        )
    )
)
:found_gcc

where windres >nul 2>&1
if errorlevel 1 goto no_gcc
where g++ >nul 2>&1
if errorlevel 1 goto no_gcc

rem g++ always adds a file called default-manifest.o to programs, and the linker allows only one
rem manifest. So we build our own default-manifest.o from PixelSpike.rc (which holds our manifest,
rem the icon and the icon picture for the title bar), and -B tells g++ to look in this folder first, so ours is
rem used instead of the built-in one.
rem ("%~dp0." is this folder's full path. It must be the full path and end in "\.".)
echo Building resources...
windres PixelSpike.rc -O coff -o default-manifest.o
if errorlevel 1 goto failed

echo Compiling PixelSpike.exe...
g++ -B"%~dp0." -O2 -std=c++17 -static -mwindows -Wall -o PixelSpike.exe PixelSpike.cpp -lgdi32 -lwinmm -lcomctl32 -lcomdlg32 -lshell32 -lole32 -lgdiplus -lpsapi -lshlwapi -lmsimg32 -luxtheme -luuid
if errorlevel 1 goto failed

del default-manifest.o
echo.
echo Built PixelSpike.exe
pause
exit /b 0

:no_gcc
echo.
echo Could not find WinLibs GCC (g++.exe / windres.exe).
echo Extract WinLibs to C:\winlibs (so C:\winlibs\mingw64\bin\g++.exe exists)
echo or add your WinLibs bin folder to the Windows PATH, then run build.bat again.
echo.
pause
exit /b 1

:failed
if exist default-manifest.o del default-manifest.o
echo.
echo Build failed. See the error message above.
pause
exit /b 1
