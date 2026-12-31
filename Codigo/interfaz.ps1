param([string]$Datos = 'CSVs del grupo', [switch]$Compilar, [switch]$SoloCompilar,
      [string]$Compilador = '', [switch]$SoloMantenimiento)
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'herramientas.ps1')
$carpetaCpp = Join-Path $PSScriptRoot 'cpp'
$nombre = if ($SoloMantenimiento) { 'Mantenimiento.exe' } else { 'ProgramaG5.exe' }
$ejecutable = Join-Path $carpetaCpp ('build/' + $nombre)
$ubicacionAnterior = Get-Location
$rutaAnterior = $env:PATH
$runAnterior = $env:PP_RUNGHC
$plAnterior = $env:PP_SWIPL
try {
    if (!$SoloCompilar) { $carpetaDatos = (Resolve-Path -LiteralPath $Datos).Path }
    if ($Compilar -or $SoloCompilar -or !(Test-Path -LiteralPath $ejecutable)) {
        $compiladorReal = Buscar-Herramienta 'clang++' $Compilador
        $recursos = Join-Path (Split-Path $compiladorReal) 'llvm-rc.exe'
        if (!(Test-Path -LiteralPath $recursos)) { throw 'No se encontro llvm-rc junto al compilador.' }
        $env:PATH = (Split-Path $compiladorReal) + ';' + $env:PATH
        Set-Location $carpetaCpp
        New-Item -ItemType Directory -Path build -Force | Out-Null
        & $recursos /fo build/interfaz.res interfaz.rc
        if ($LASTEXITCODE -ne 0) { throw 'No se pudo compilar el recurso de Windows.' }
        if ($SoloMantenimiento) {
            & $compiladorReal -std=c++11 -Wall -Wextra -Wpedantic -Werror -static -municode -mwindows 'Adicional - Mantenimiento.cpp' interfaz_mantenimiento.cpp build/interfaz.res -lcomctl32 -lshell32 -lgdi32 -luser32 -o $ejecutable
        } else {
            & $compiladorReal -std=c++17 -Wall -Wextra -Wpedantic -Werror -static -municode -mwindows -DSIN_MAIN_MANTENIMIENTO 'Adicional - Mantenimiento.cpp' 'Adicional - Menu de mantenimiento.cpp' interfaz_grupo.cpp build/interfaz.res -lcomctl32 -lshell32 -lgdi32 -luser32 -o $ejecutable
            if ($LASTEXITCODE -ne 0) { throw 'No se pudo compilar la interfaz del grupo.' }
            & (Join-Path $PSScriptRoot 'programa.ps1') -Lenguaje cpp -SoloCompilar -Datos (Join-Path (Split-Path $PSScriptRoot) 'CSVs del grupo')
        }
        if ($LASTEXITCODE -ne 0) { throw 'No se pudo compilar la interfaz.' }
        Write-Output 'Interfaz compilada sin advertencias.'
    }
    if (!$SoloCompilar) {
        if (!$SoloMantenimiento) {
            try { $env:PP_RUNGHC = Buscar-Herramienta 'runghc' } catch { $env:PP_RUNGHC = '' }
            try { $env:PP_SWIPL = Buscar-Herramienta 'swipl' } catch { $env:PP_SWIPL = '' }
        }
        # Abrir el ejecutable ya compilado no necesita las herramientas de desarrollo.
        Start-Process -FilePath $ejecutable -ArgumentList ('"' + $carpetaDatos + '"') -WorkingDirectory $carpetaDatos
    }
} finally {
    Set-Location $ubicacionAnterior
    $env:PATH = $rutaAnterior
    $env:PP_RUNGHC = $runAnterior
    $env:PP_SWIPL = $plAnterior
}
