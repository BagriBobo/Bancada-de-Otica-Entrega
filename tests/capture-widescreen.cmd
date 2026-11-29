@echo off
setlocal
cd /d "%~dp0.."
set "output=obj\tests"
set "package=packages\Allegro.5.2.11.3\build\native"
set "PATH=%CD%\%package%\v145\x64\bin;%PATH%"
set "allegro_lib=%package%\v145\x64\lib"
if not exist "%output%" mkdir "%output%"
if not exist "experimentos\refinamento" mkdir "experimentos\refinamento"
if not "%VSCMD_ARG_TGT_ARCH%"=="x64" (
    echo Abra o x64 Native Tools Command Prompt do Visual Studio.
    exit /b 1
)
cl /nologo /W4 /WX /std:c11 /TC /I"%package%\include" /Fo%output%\ /Fe:%output%\capture-widescreen.exe optics.c phase.c game.c view.c debug_lab.c tests\capture-widescreen.c /link /LIBPATH:"%allegro_lib%" allegro.lib allegro_font.lib allegro_ttf.lib allegro_image.lib allegro_primitives.lib
if errorlevel 1 exit /b 1
"%output%\capture-widescreen.exe" %*
if errorlevel 1 exit /b 1
