@echo off
setlocal
pushd "%~dp0"
if "%~1"=="" goto interfaz
if /i "%~1"=="cpp" goto consola
if /i "%~1"=="haskell" goto consola
if /i "%~1"=="prolog" goto consola
goto uso
:interfaz
if not exist "ProgramaG5.exe" goto falta
start "" "ProgramaG5.exe"
goto fin
:consola
if not exist "ConsolaG5.exe" goto falta
"ConsolaG5.exe" "%~1"
goto fin
:falta
echo Falta el ejecutable de entrada. Extraiga el ZIP completo.
popd
exit /b 1
:uso
echo Use Iniciar.cmd o Iniciar.cmd cpp, haskell o prolog.
popd
exit /b 1
:fin
set "resultado=%errorlevel%"
popd
exit /b %resultado%
