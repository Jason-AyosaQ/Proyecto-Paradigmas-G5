param([ValidateSet('cpp','haskell','prolog','mantenimiento','interfaz')]
      [string]$Lenguaje = 'cpp', [string]$Datos = 'CSVs del grupo',
      [switch]$Compilar, [switch]$SoloCompilar, [switch]$Consola)

$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'herramientas.ps1')
$ubicacionAnterior = Get-Location
$rutaAnterior = $env:PATH
$datosAnteriores = $env:PP_DATOS
$raiz = Split-Path -Parent $PSScriptRoot
try {
    $carpetaDatos = (Resolve-Path -LiteralPath $Datos).Path
    foreach ($archivo in @('puntos.csv','conexiones.csv','unidades.csv','pedidos.csv')) {
        if (!(Test-Path -LiteralPath (Join-Path $carpetaDatos $archivo) -PathType Leaf)) {
            throw "Falta el archivo $archivo en la carpeta indicada."
        }
    }
    # Cada proceso recibe la carpeta elegida; el cambio termina al cerrar el programa.
    $env:PP_DATOS = $carpetaDatos.Replace('\','/')
    Set-Location $raiz
    if ($Lenguaje -eq 'cpp') {
        $compiladorReal = Buscar-Herramienta 'clang++'
        $env:PATH = (Split-Path -Parent $compiladorReal) + ';' + $env:PATH
        $ejecutable = Join-Path $PSScriptRoot 'cpp/build/programa_grupo.exe'
        if ($Compilar -or $SoloCompilar -or !(Test-Path -LiteralPath $ejecutable)) {
            New-Item -ItemType Directory -Path (Split-Path -Parent $ejecutable) -Force | Out-Null
            & $compiladorReal -std=c++17 -Wall -Wextra -Wpedantic -Werror -static -DSIN_MAIN_MANTENIMIENTO (Join-Path $PSScriptRoot 'cpp/4.1.1-4.1.7 y Adicionales - Gestion del grupo.cpp') (Join-Path $PSScriptRoot 'cpp/Adicional - Mantenimiento.cpp') (Join-Path $PSScriptRoot 'cpp/Adicional - Menu de mantenimiento.cpp') -o $ejecutable
            if ($LASTEXITCODE -ne 0) { throw 'No se pudo compilar el programa del grupo.' }
        }
        if (!$SoloCompilar) { & $ejecutable }
    } elseif ($Lenguaje -eq 'haskell') {
        $runghc = Buscar-Herramienta 'runghc'
        & $runghc @(Fuentes-Haskell -Runghc) -Wall -Werror ('-i' + (Join-Path $PSScriptRoot 'haskell')) (Join-Path $PSScriptRoot 'haskell/4.2.1-4.2.2, 4.2.6-4.2.7 y Adicionales - Analisis del grupo.hs')
    } elseif ($Lenguaje -eq 'prolog') {
        $swipl = Buscar-Herramienta 'swipl'
        if ($Consola) {
            & $swipl -q -s (Join-Path $PSScriptRoot 'prolog/4.3.1-4.3.2, 4.3.4-4.3.5 y Adicionales - Consultas del grupo.pl') -g cargar_csv
        } else {
            & $swipl -q -s (Join-Path $PSScriptRoot 'prolog/4.3.1-4.3.2, 4.3.4-4.3.5 y Adicionales - Consultas del grupo.pl') -g main -t halt
        }
    } elseif ($Lenguaje -eq 'mantenimiento') {
        & (Join-Path $PSScriptRoot 'menu.ps1') -Datos $carpetaDatos -Compilar:$Compilar -SoloCompilar:$SoloCompilar
    } else {
        & (Join-Path $PSScriptRoot 'interfaz.ps1') -Datos $carpetaDatos
    }
    if ($Lenguaje -ne 'interfaz' -and $LASTEXITCODE -ne 0) {
        throw 'El programa termino con un error. Revise el mensaje anterior.'
    }
} finally {
    Set-Location $ubicacionAnterior
    $env:PATH = $rutaAnterior
    $env:PP_DATOS = $datosAnteriores
}
