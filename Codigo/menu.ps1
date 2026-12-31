param([string]$Datos = 'CSVs del grupo', [switch]$Compilar, [switch]$SoloCompilar,
      [string]$Compilador = '')

$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'herramientas.ps1')
$ubicacionAnterior = Get-Location
$rutaAnterior = $env:PATH
try {
    $compiladorReal = Buscar-Herramienta 'clang++' $Compilador
    $carpetaCpp = Join-Path $PSScriptRoot 'cpp'
    if (!$SoloCompilar) {
        $carpetaDatos = (Resolve-Path -LiteralPath $Datos).Path
        $datosRelativos = [IO.Path]::GetRelativePath($carpetaCpp,$carpetaDatos)
    }
    $env:PATH = (Split-Path -Parent $compiladorReal) + ';' + $env:PATH
    Set-Location $carpetaCpp
    if ($Compilar -or $SoloCompilar -or !(Test-Path -LiteralPath 'build/menu_mantenimiento.exe')) {
        New-Item -ItemType Directory -Path build -Force | Out-Null
        & $compiladorReal -std=c++11 -Wall -Wextra -Wpedantic -Werror 'Adicional - Mantenimiento.cpp' 'Adicional - Menu de mantenimiento.cpp' -o build/menu_mantenimiento.exe
        if ($LASTEXITCODE -ne 0) { throw 'No se pudo compilar el menu.' }
        Write-Output 'Menu compilado sin advertencias.'
    }
    if (!$SoloCompilar) {
        & .\build\menu_mantenimiento.exe $datosRelativos
        if ($LASTEXITCODE -ne 0) { throw 'No se pudo abrir el menu con la carpeta indicada.' }
    }
} finally {
    Set-Location $ubicacionAnterior
    $env:PATH = $rutaAnterior
}
