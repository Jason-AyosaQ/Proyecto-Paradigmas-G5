param()
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot 'herramientas.ps1')
$raiz=Split-Path $PSScriptRoot
$datos=Join-Path $raiz ('build/vistaB_'+[guid]::NewGuid().ToString('N').Substring(0,8))
New-Item -ItemType Directory -Force $datos | Out-Null
Copy-Item (Join-Path $raiz 'CSVs del grupo/*.csv') $datos
$clang=Buscar-Herramienta 'clang++'
$runghc=Buscar-Herramienta 'runghc'
$swipl=Buscar-Herramienta 'swipl'
$rutaAnterior=$env:PATH
try {
    $env:PATH=(Split-Path $clang)+';'+$env:PATH
    & (Join-Path $PSScriptRoot 'programa.ps1') -SoloCompilar -Datos $datos
    $exe=Join-Path $datos 'pruebas_vistas_B.exe'
    & $clang -std=c++17 -Wall -Wextra -Wpedantic -Werror -static -municode -DSIN_MAIN_MANTENIMIENTO (Join-Path $PSScriptRoot 'cpp/Adicional - Mantenimiento.cpp') (Join-Path $PSScriptRoot 'cpp/Adicional - Menu de mantenimiento.cpp') (Join-Path $PSScriptRoot 'cpp/pruebas/pruebas_vistas_B.cpp') -lcomctl32 -lshell32 -lgdi32 -luser32 -o $exe
    if($LASTEXITCODE -ne 0){throw 'No compilaron las pruebas de las vistas B.'}
    & $exe $datos $PSScriptRoot $runghc $swipl
    if($LASTEXITCODE -ne 0){throw "Fallo de vistas B. Datos y capturas: $datos"}
    Write-Output "Datos y capturas de prueba: $datos"
} finally { $env:PATH=$rutaAnterior }
