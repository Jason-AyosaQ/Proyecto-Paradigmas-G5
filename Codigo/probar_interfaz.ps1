param([string]$Compilador = '')
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'herramientas.ps1')
$ubicacionAnterior = Get-Location
$rutaAnterior = $env:PATH
try {
    $compiladorReal = Buscar-Herramienta 'clang++' $Compilador
    $env:PATH = (Split-Path $compiladorReal) + ';' + $env:PATH
    Set-Location (Join-Path $PSScriptRoot 'cpp')
    $carpeta = 'build/interfaz_' + (Get-Date -Format 'yyyyMMdd_HHmmss_fff') + '_prueba_ñ'
    New-Item -ItemType Directory -Path $carpeta -Force | Out-Null
    & $compiladorReal -std=c++11 -Wall -Wextra -Wpedantic -Werror -static -municode 'Adicional - Mantenimiento.cpp' pruebas/pruebas_interfaz.cpp -lcomctl32 -lshell32 -lgdi32 -luser32 -o build/pruebas_interfaz.exe
    if ($LASTEXITCODE -ne 0) { throw 'No se pudieron compilar las pruebas de interfaz.' }
    # Solo quedan las bibliotecas de Windows disponibles al ejecutar la prueba.
    $env:PATH = "$env:WINDIR/System32;$env:WINDIR"
    & .\build\pruebas_interfaz.exe $carpeta
    if ($LASTEXITCODE -ne 0) { throw 'Fallo de las pruebas de interfaz.' }
    Write-Output "Datos de esta prueba: Codigo/cpp/$carpeta"
} finally {
    Set-Location $ubicacionAnterior
    $env:PATH = $rutaAnterior
}
