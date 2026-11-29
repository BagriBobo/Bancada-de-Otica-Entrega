@echo off
setlocal
cd /d "%~dp0.."
set "output=obj\tests"
set "package=packages\Allegro.5.2.11.3\build\native"
set "allegro_lib=%package%\v145\x64\lib"
set "PATH=%CD%\%package%\v145\x64\bin;%PATH%"
if not exist "%output%" mkdir "%output%"
if not "%VSCMD_ARG_TGT_ARCH%"=="x64" (
    echo Abra o x64 Native Tools Command Prompt do Visual Studio.
    exit /b 1
)
if not exist "%allegro_lib%\allegro.lib" (
    echo Restaure os pacotes NuGet da solucao.
    exit /b 1
)

for %%c in (Od O2) do (
    echo === /%%c ===
    cl /nologo /%%c /std:c11 /TC /W4 /WX /Fo%output%\ /Fe:%output%\optics_tests.exe optics.c tests\optics_tests.c
    if errorlevel 1 exit /b 1
    "%output%\optics_tests.exe"
    if errorlevel 1 exit /b 1
    cl /nologo /%%c /std:c11 /TC /W4 /WX /Fo%output%\ /Fe:%output%\game_tests.exe optics.c phase.c game.c record.c tests\game_tests.c
    if errorlevel 1 exit /b 1
    "%output%\game_tests.exe"
    if errorlevel 1 exit /b 1
    cl /nologo /%%c /std:c11 /TC /W4 /WX /I"%package%\include" /Fo%output%\ /Fe:%output%\input_tests.exe optics.c phase.c game.c input.c view.c debug_lab.c tests\input_tests.c /link /LIBPATH:"%allegro_lib%" allegro.lib allegro_font.lib allegro_image.lib allegro_primitives.lib
    if errorlevel 1 exit /b 1
    "%output%\input_tests.exe"
    if errorlevel 1 exit /b 1
    cl /nologo /%%c /std:c11 /TC /W4 /WX /I"%package%\include" /Fo%output%\ /Fe:%output%\lab_tests.exe optics.c phase.c game.c input.c view.c debug_lab.c tests\lab_tests.c /link /LIBPATH:"%allegro_lib%" allegro.lib allegro_font.lib allegro_primitives.lib
    if errorlevel 1 exit /b 1
    "%output%\lab_tests.exe"
    if errorlevel 1 exit /b 1
)
