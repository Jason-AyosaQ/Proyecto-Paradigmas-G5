param([string]$Compilador = '', [string]$Runghc = '', [string]$Swipl = '')
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'herramientas.ps1')
$raiz = Split-Path $PSScriptRoot
$trabajo = Join-Path $raiz ('build/decimales_' + [guid]::NewGuid().ToString('N'))
$null = New-Item -ItemType Directory -Path $trabajo
$rutaAnterior = $env:PATH
$script:comprobaciones = 0

function Comprobar([bool]$Condicion, [string]$Nombre) {
    if (!$Condicion) { throw "FALLO: $Nombre. Datos: $trabajo" }
    $script:comprobaciones++
    Write-Output "OK: $Nombre"
}
function Huellas([string]$Carpeta) {
    return (@(Get-ChildItem -LiteralPath $Carpeta -Filter '*.csv' -File | Sort-Object Name | ForEach-Object {
        $_.Name + ':' + (Get-FileHash -LiteralPath $_.FullName).Hash
    }) -join '|')
}

# Usa procesos reales y carpetas separadas; una prueba bloqueada tiene tiempo limite.
function Ejecutar([string]$Programa, [string[]]$Argumentos, [string]$Entrada, [string]$Carpeta) {
    if ([IO.Path]::GetFileName($Programa) -eq 'runghc.exe') { $Argumentos = @(Fuentes-Haskell -Runghc) + $Argumentos }
    elseif ([IO.Path]::GetFileName($Programa) -eq 'ghc.exe') { $Argumentos = $Argumentos + @(Fuentes-Haskell) }
    $inicio = [Diagnostics.ProcessStartInfo]::new()
    $inicio.FileName = $Programa
    $inicio.WorkingDirectory = $Carpeta
    $inicio.UseShellExecute = $false
    $inicio.CreateNoWindow = $true
    $inicio.RedirectStandardInput = $true
    $inicio.RedirectStandardOutput = $true
    $inicio.RedirectStandardError = $true
    $inicio.StandardInputEncoding = [Text.UTF8Encoding]::new($false)
    $inicio.StandardOutputEncoding = [Text.UTF8Encoding]::new($false)
    $inicio.StandardErrorEncoding = [Text.UTF8Encoding]::new($false)
    foreach ($argumento in $Argumentos) { $inicio.ArgumentList.Add($argumento) }
    $inicio.Environment['PP_DATOS'] = $Carpeta.Replace('\','/')
    $proceso = [Diagnostics.Process]::Start($inicio)
    try {
        $salida = $proceso.StandardOutput.ReadToEndAsync()
        $errores = $proceso.StandardError.ReadToEndAsync()
        $proceso.StandardInput.Write($Entrada)
        $proceso.StandardInput.Close()
        if (!$proceso.WaitForExit(30000)) {
            $proceso.Kill($true)
            $proceso.WaitForExit()
            throw "Tiempo agotado: $Programa"
        }
        $texto = $salida.GetAwaiter().GetResult()
        $errorProceso = $errores.GetAwaiter().GetResult()
        if ($proceso.ExitCode -ne 0 -or $errorProceso.Trim()) { throw "FALLO: $Programa`n$texto`n$errorProceso" }
        return $texto
    } finally { $proceso.Dispose() }
}

try {
    $huellasIniciales = Huellas (Join-Path $raiz 'CSVs del grupo')
    $Compilador = Buscar-Herramienta 'clang++' $Compilador
    $Runghc = Buscar-Herramienta 'runghc' $Runghc
    $Swipl = Buscar-Herramienta 'swipl' $Swipl
    $env:PATH = (Split-Path $Compilador) + ';' + $env:PATH
    $casos = @(
        @{Nombre='exacto'; Pendiente=$true; Excedidos=0; Texto='llego a su intervalo'},
        @{Nombre='antes'; Pendiente=$false; Texto='le faltan'},
        @{Nombre='despues'; Pendiente=$true; Excedidos=0.0001; Texto='excedio su intervalo'},
        @{Nombre='corto'; Pendiente=$true; Excedidos=0; Texto='llego a su intervalo'},
        @{Nombre='exceso_redondeo'; Pendiente=$true; Excedidos=0; Texto='llego a su intervalo'},
        @{Nombre='odometro_grande'; Pendiente=$true; Excedidos=0; Texto='llego a su intervalo'},
        @{Nombre='sin_recorrido'; Pendiente=$false; Texto='le faltan'},
        @{Nombre='intervalo_pequeno'; Pendiente=$true; Excedidos=0; Texto='llego a su intervalo'},
        @{Nombre='antes_cercano'; Pendiente=$false; Texto='le faltan'},
        @{Nombre='despues_cercano'; Pendiente=$true; Excedidos=0.00000001; Texto='excedio su intervalo'},
        @{Nombre='legado'; Pendiente=$true; Excedidos=0; Texto='llego a su intervalo'},
        @{Nombre='anexo'; Pendiente=$true; Excedidos=200; Texto='excedio su intervalo'},
        @{Nombre='servicio'; Pendiente=$false; Texto='le faltan'}
    )
    foreach ($caso in $casos) {
        $carpeta = Join-Path $trabajo $caso.Nombre
        $null = New-Item -ItemType Directory -Path $carpeta
        Copy-Item -Path (Join-Path $raiz 'CSVs del grupo/*.csv') -Destination $carpeta
    }
    $pruebaCpp = Join-Path $trabajo 'pruebas_decimales.exe'
    & $Compilador -std=c++17 -Wall -Wextra -Wpedantic -Werror -static -DSIN_MAIN_MANTENIMIENTO `
        (Join-Path $PSScriptRoot 'cpp/Adicional - Mantenimiento.cpp') (Join-Path $PSScriptRoot 'cpp/Adicional - Menu de mantenimiento.cpp') `
        (Join-Path $PSScriptRoot 'cpp/pruebas/pruebas_decimales_mantenimiento.cpp') `
        -lcomctl32 -lshell32 -lgdi32 -luser32 -o $pruebaCpp
    if ($LASTEXITCODE -ne 0) { throw 'Fallo al compilar las pruebas de decimales.' }
    $salidaCpp = Ejecutar $pruebaCpp @('.') '' $trabajo
    $salidaCpp | Set-Content -LiteralPath (Join-Path $trabajo 'cpp.log') -Encoding utf8
    Write-Output $salidaCpp.TrimEnd()
    $salidaHs = Ejecutar $Runghc @('-Wall','-Werror',('-i'+(Join-Path $PSScriptRoot 'haskell')),
        (Join-Path $PSScriptRoot 'haskell/PruebasDecimalesMantenimiento.hs'), '.') '' $trabajo
    $salidaHs | Set-Content -LiteralPath (Join-Path $trabajo 'haskell.log') -Encoding utf8
    Write-Output $salidaHs.TrimEnd()
    foreach ($caso in $casos) {
        $carpeta = Join-Path $trabajo $caso.Nombre
        $antes = Huellas $carpeta
        $salida = Ejecutar $Runghc @('-Wall','-Werror',('-i'+(Join-Path $PSScriptRoot 'haskell')),
            (Join-Path $PSScriptRoot 'haskell/4.2.1-4.2.2, 4.2.6-4.2.7 y Adicionales - Analisis del grupo.hs')) "5`n1`n0`n0`n" $carpeta
        $salida | Set-Content -LiteralPath (Join-Path $carpeta 'reporte_haskell.log') -Encoding utf8
        Comprobar ($salida.Contains('U01: ' + $caso.Texto)) ($caso.Nombre + ': reporte Haskell integrado')
        if (!$caso.Pendiente) { $esperado = 'findall(K,requiere_mantenimiento(u01,K),[])' }
        elseif ($caso.Excedidos -eq 0) { $esperado = 'findall(K,requiere_mantenimiento(u01,K),[K]),K=:=0' }
        else {
            $numero = $caso.Excedidos.ToString('R',[Globalization.CultureInfo]::InvariantCulture)
            $esperado = "findall(K,requiere_mantenimiento(u01,K),[K]),K>0,K>$numero-0.0000000001,K<$numero+0.0000000001"
        }
        foreach ($programa in @('Adicional - Mantenimiento.pl','4.3.1-4.3.2, 4.3.4-4.3.5 y Adicionales - Consultas del grupo.pl')) {
            $carga = if ($programa -eq 'Adicional - Mantenimiento.pl') {
                "cargar_mantenimiento('unidades.csv','mantenimiento.csv')"
            } else { 'cargar_csv' }
            $salida = Ejecutar $Swipl @('-q','-f','none','-s',(Join-Path $PSScriptRoot "prolog/$programa"),
                '-g',"$carga,($esperado),writeln(ok),halt(0)",'-t','halt(1)') '' $carpeta
            Comprobar ($salida.Trim() -eq 'ok') ($caso.Nombre + ': Prolog ' + $programa)
        }
        Comprobar ((Huellas $carpeta) -eq $antes) ($caso.Nombre + ': consultar no cambia ninguno de los CSV')
        Comprobar ((Get-FileHash -LiteralPath (Join-Path $carpeta 'unidades.csv')).Hash -eq
            (Get-FileHash -LiteralPath (Join-Path $raiz 'CSVs del grupo/unidades.csv')).Hash) ($caso.Nombre + ': disponibilidad intacta')
    }
    Comprobar ((Huellas (Join-Path $raiz 'CSVs del grupo')) -eq $huellasIniciales) 'Datos del proyecto permanece intacto'
    Write-Output "Decimales integracion: $script:comprobaciones comprobaciones aprobadas."
    Write-Output "Registros y datos separados: $trabajo"
} finally { $env:PATH = $rutaAnterior }
