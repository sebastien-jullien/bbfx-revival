@echo off
rem Compile theora_reverse.exe avec les bibliotheques deja installees par la configuration de BBFx.
setlocal
cd /d "%~dp0"
set "LIBS=%~dp0..\build\windows-release\vcpkg_installed\x64-windows"
if not exist "%LIBS%" set "LIBS=%~dp0..\build\windows-debug\vcpkg_installed\x64-windows"
if not exist "%LIBS%" echo Configurez BBFx une premiere fois : il y a ses bibliotheques. & exit /b 1
where cl.exe >nul 2>&1 || for /f "usebackq delims=" %%V in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do call "%%V\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
where cl.exe >nul 2>&1 || (echo Visual C++ est introuvable. & exit /b 1)
if "%~1"=="" (set "OUT=theora_reverse.exe") else (set "OUT=%~1")
cl.exe /nologo /EHsc /std:c++17 /I"%LIBS%\include" theora_reverse.cpp /Fe:"%OUT%" /Fo:"%TEMP%\\" /link /LIBPATH:"%LIBS%\lib" theora.lib theoradec.lib theoraenc.lib ogg.lib || exit /b 1
if "%~1"=="" for %%D in (ogg theora theoradec theoraenc) do if exist "%LIBS%\bin\%%D.dll" copy /y "%LIBS%\bin\%%D.dll" . >nul
