param([string]$Compilador = '', [string]$Runghc = '', [string]$Swipl = '')
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'herramientas.ps1')
$ubicacionAnterior = Get-Location
$rutaAnterior = $env:PATH
try {
    $Compilador = Buscar-Herramienta 'clang++' $Compilador
    $Runghc = Buscar-Herramienta 'runghc' $Runghc
    $Swipl = Buscar-Herramienta 'swipl' $Swipl
    $env:PATH = (Split-Path -Parent $Compilador) + ';' + $env:PATH
    Set-Location (Join-Path $PSScriptRoot 'cpp')
    New-Item -ItemType Directory -Path build -Force | Out-Null
    & $Compilador -std=c++11 -Wall -Wextra -Wpedantic -Werror '4.1.4 - Gestion de estados.cpp' pruebas/pruebas_estados.cpp -o build/pruebas_estados.exe
    if ($LASTEXITCODE -ne 0) { throw 'Fallo de compilacion de estados.' }
    & .\build\pruebas_estados.exe
    if ($LASTEXITCODE -ne 0) { throw 'Fallo de las pruebas de estados.' }
    & $Compilador -std=c++11 -Wall -Wextra -Wpedantic -Werror pruebas/inclusion_repetida.cpp -o build/inclusion_repetida.exe
    if ($LASTEXITCODE -ne 0) { throw 'Fallo al comprobar la cabecera repetida.' }
    & .\build\inclusion_repetida.exe
    if ($LASTEXITCODE -ne 0) { throw 'Fallo de la cabecera repetida.' }
    Write-Output 'OK: cabecera incluida dos veces.'
    Set-Location (Join-Path $PSScriptRoot 'haskell')
    & $Runghc @(Fuentes-Haskell -Runghc) -Wall -Werror '-i.' Main.hs
    if ($LASTEXITCODE -ne 0) { throw 'Fallo de vecinos, rutas o costos.' }
    Set-Location (Join-Path $PSScriptRoot 'prolog')
    & .\pruebas\ejecutar_pruebas.ps1 -Swipl $Swipl
    & (Join-Path $PSScriptRoot 'pruebas_mantenimiento.ps1') -Compilador $Compilador -Runghc $Runghc -Swipl $Swipl
    & (Join-Path $PSScriptRoot 'pruebas_decimales_mantenimiento.ps1') -Compilador $Compilador -Runghc $Runghc -Swipl $Swipl
    & (Join-Path $PSScriptRoot 'probar_interfaz.ps1') -Compilador $Compilador
    & (Join-Path $PSScriptRoot 'pruebas_integracion.ps1')
    & (Join-Path $PSScriptRoot 'pruebas_correcciones.ps1')
    & (Join-Path $PSScriptRoot 'probar_interfaz_grupo.ps1')
    & (Join-Path $PSScriptRoot 'probar_vistas_B.ps1')
    Write-Output 'Todas las pruebas terminaron correctamente.'
} finally {
    Set-Location $ubicacionAnterior
    $env:PATH = $rutaAnterior
}
