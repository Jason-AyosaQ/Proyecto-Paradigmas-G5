param()
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'herramientas.ps1')
$raiz = Split-Path $PSScriptRoot
$datos = Join-Path $raiz ('build/interfaz_grupo_' + (Get-Date -Format 'yyyyMMdd_HHmmss_fff') + '_prueba ñ')
$null = New-Item -ItemType Directory -Path $datos
Copy-Item -Path (Join-Path $raiz 'CSVs del grupo/*.csv') -Destination $datos
$clang = Buscar-Herramienta 'clang++'
$runghc = Buscar-Herramienta 'runghc'
$swipl = Buscar-Herramienta 'swipl'
$rutaAnterior = $env:PATH
$ubicacionAnterior = Get-Location
try {
    $env:PATH = (Split-Path $clang) + ';' + $env:PATH
    & (Join-Path $PSScriptRoot 'programa.ps1') -Lenguaje cpp -SoloCompilar -Datos $datos
    Set-Location (Join-Path $PSScriptRoot 'cpp')
    & $clang -std=c++17 -Wall -Wextra -Wpedantic -Werror -static -municode -DSIN_MAIN_MANTENIMIENTO 'Adicional - Mantenimiento.cpp' 'Adicional - Menu de mantenimiento.cpp' pruebas/pruebas_interfaz_grupo.cpp -lcomctl32 -lshell32 -lgdi32 -luser32 -o build/pruebas_interfaz_grupo.exe
    if ($LASTEXITCODE -ne 0) { throw 'No se pudieron compilar las pruebas de la interfaz del grupo.' }
    & ./build/pruebas_interfaz_grupo.exe $datos $PSScriptRoot $runghc $swipl
    if ($LASTEXITCODE -ne 0) { throw "Fallo de interfaz del grupo. Datos: $datos" }
    Write-Output "Datos independientes: $datos"
} finally {
    Set-Location $ubicacionAnterior
    $env:PATH = $rutaAnterior
}
