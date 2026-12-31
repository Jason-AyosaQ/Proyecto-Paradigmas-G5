param(
    [string]$Compilador = '',
    [string]$Runghc = '',
    [string]$Swipl = ''
)

$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'herramientas.ps1')
$ubicacionAnterior = Get-Location
$rutaAnterior = $env:PATH

function Ejecutar-Nativo([string]$Programa, [string[]]$Argumentos) {
    if ([IO.Path]::GetFileName($Programa) -eq 'runghc.exe') { $Argumentos = @(Fuentes-Haskell -Runghc) + $Argumentos }
    elseif ([IO.Path]::GetFileName($Programa) -eq 'ghc.exe') { $Argumentos = $Argumentos + @(Fuentes-Haskell) }
    & $Programa @Argumentos
    if ($LASTEXITCODE -ne 0) { throw "Fallo ($LASTEXITCODE): $Programa $Argumentos" }
}

# Cada consulta tiene un limite de tiempo y debe producir exactamente la respuesta esperada.
function Comprobar-Prolog([string]$Nombre, [string]$Consulta) {
    $inicio = [Diagnostics.ProcessStartInfo]::new()
    $inicio.FileName = $Swipl
    $inicio.WorkingDirectory = Join-Path $PSScriptRoot 'prolog'
    $inicio.UseShellExecute = $false
    $inicio.CreateNoWindow = $true
    $inicio.RedirectStandardOutput = $true
    $inicio.RedirectStandardError = $true
    foreach ($argumento in @('-q','-f','none','-s','Adicional - Mantenimiento.pl','-g',$Consulta,'-t','halt')) {
        $inicio.ArgumentList.Add($argumento)
    }
    $proceso = [Diagnostics.Process]::new()
    $proceso.StartInfo = $inicio
    try {
        $null = $proceso.Start()
        $salida = $proceso.StandardOutput.ReadToEndAsync()
        $diagnostico = $proceso.StandardError.ReadToEndAsync()
        if (!$proceso.WaitForExit(10000)) {
            $proceso.Kill($true)
            $proceso.WaitForExit()
            throw "Tiempo agotado: $Nombre"
        }
        $texto = $salida.GetAwaiter().GetResult()
        $errorConsulta = $diagnostico.GetAwaiter().GetResult()
        if ($proceso.ExitCode -ne 0 -or $errorConsulta.Trim()) { throw "FALLO: $Nombre`n$texto`n$errorConsulta" }
        Write-Output "OK: Prolog $Nombre"
    } finally { $proceso.Dispose() }
}

try {
    $Compilador = Buscar-Herramienta 'clang++' $Compilador
    $Runghc = Buscar-Herramienta 'runghc' $Runghc
    $Swipl = Buscar-Herramienta 'swipl' $Swipl
    foreach ($programa in @($Compilador,$Runghc,$Swipl)) {
        if (!(Test-Path -LiteralPath $programa)) { throw "Falta herramienta: $programa" }
    }
    $env:PATH = (Split-Path -Parent $Compilador) + ';' + (Split-Path -Parent $Runghc) + ';' + $env:PATH
    Set-Location (Join-Path $PSScriptRoot 'cpp')
    $carpeta = 'build/mantenimiento_prueba'
    foreach ($subcarpeta in @('antes','despues','limite','historial','errores','menu',
                              'fallo_guardado/historial_mantenimiento.csv.tmp')) {
        New-Item -ItemType Directory -Path "$carpeta/$subcarpeta" -Force | Out-Null
    }
    $opciones = @('-std=c++11','-Wall','-Wextra','-Wpedantic','-Werror')
    Ejecutar-Nativo $Compilador ($opciones + @('Adicional - Mantenimiento.cpp','pruebas/pruebas_mantenimiento.cpp','-o','build/pruebas_mantenimiento.exe'))
    Ejecutar-Nativo '.\build\pruebas_mantenimiento.exe' @($carpeta)
    Ejecutar-Nativo $Compilador ($opciones + @('Adicional - Mantenimiento.cpp','Adicional - Menu de mantenimiento.cpp','-o','build/menu_mantenimiento.exe'))

    # El menu trabaja con una copia del catalogo de pruebas, fuera de Datos.
    Copy-Item -LiteralPath "$carpeta/unidades.csv" -Destination "$carpeta/menu/unidades.csv" -Force
    foreach ($nombre in @('mantenimiento.csv','historial_mantenimiento.csv')) {
        $archivoMenu = Join-Path "$carpeta/menu" $nombre
        if (Test-Path -LiteralPath $archivoMenu) { Remove-Item -LiteralPath $archivoMenu }
    }
    $entrada = @('1','U1','12000','10000','5000','1','U2','45200','40000','5000',
                 '1','U3','68000','60000','5000','2','S1','U2','2026-11-12','45200','Aceite y filtro',
                 '1','U2','45000','2','S1','U2','2026-11-12','45200','Repetido','3','4','0') -join "`n"
    $salidaMenu = $entrada | & '.\build\menu_mantenimiento.exe' "$carpeta/menu"
    if ($LASTEXITCODE -ne 0) { throw 'Fallo al ejecutar el menu.' }
    $textoMenu = $salidaMenu -join "`n"
    if ([regex]::Matches($textoMenu,'Kilometraje guardado para el camion').Count -ne 3 -or
        [regex]::Matches($textoMenu,'Mantenimiento registrado: servicio').Count -ne 1 -or
        [regex]::Matches($textoMenu,'No se registro la operacion:').Count -ne 2 -or
        $textoMenu -notmatch 'Codigo del camion: U2\nKilometraje actual: 45200 km\nKilometraje del ultimo mantenimiento: 45200 km\nIntervalo entre mantenimientos: 5000 km') { throw 'Resultados incorrectos del menu.' }
    Write-Output 'OK: menu registra tres camiones, guarda un servicio y rechaza dos cambios invalidos.'
    $recargaMenu = "3`n4`n0" | & '.\build\menu_mantenimiento.exe' "$carpeta/menu"
    if ($LASTEXITCODE -ne 0 -or ($recargaMenu -join "`n") -notmatch 'Codigo del servicio: S1\nCodigo del camion: U2\nFecha del mantenimiento \(ano-mes-dia\): 2026-11-12\nKilometraje al realizar el mantenimiento: 45200 km\nDescripcion: Aceite y filtro') { throw 'El menu no recupero el historial.' }
    if ((Get-FileHash -LiteralPath "$carpeta/unidades.csv").Hash -ne
        (Get-FileHash -LiteralPath "$carpeta/menu/unidades.csv").Hash) { throw 'El menu cambio unidades.csv.' }
    Write-Output 'OK: menu recarga el historial y conserva unidades.csv.'

    & .\pruebas\pruebas_cancelacion_menu.ps1

    Set-Location (Join-Path $PSScriptRoot 'haskell')
    Ejecutar-Nativo $Runghc @('-Wall','-Werror','-i.','PruebasMantenimiento.hs','../cpp/build/mantenimiento_prueba')

    Set-Location (Join-Path $PSScriptRoot 'prolog')
    $catalogo = '../cpp/build/mantenimiento_prueba/unidades.csv'
    $base = '../cpp/build/mantenimiento_prueba'
    $carga = "cargar_mantenimiento('$catalogo','$base/antes/mantenimiento.csv')"
    Comprobar-Prolog 'anexo: lista exacta' "$carga,findall(U-K,requiere_mantenimiento(U,K),[u2-200,u3-3000])"
    Comprobar-Prolog 'consulta individual y exclusion de U1' "$carga,requiere_mantenimiento(u2,200),findall(K,requiere_mantenimiento(u1,K),[])"
    Comprobar-Prolog 'servicio U2 y recarga sin hechos duplicados' "$carga,cargar_mantenimiento('$catalogo','$base/despues/mantenimiento.csv'),cargar_mantenimiento('$catalogo','$base/despues/mantenimiento.csv'),findall(U-K,requiere_mantenimiento(U,K),[u3-3000]),findall(U,registro_mantenimiento(U,_,_,_),[u1,u2,u3])"
    Comprobar-Prolog 'intervalo exacto con cero excedidos' "cargar_mantenimiento('$catalogo','$base/limite/mantenimiento.csv'),findall(U-K,requiere_mantenimiento(U,K),[u3-3000,u4-0])"
    Comprobar-Prolog 'CSV guardado por el menu' "cargar_mantenimiento('$catalogo','$base/menu/mantenimiento.csv'),findall(U-K,requiere_mantenimiento(U,K),[u3-3000])"
    $cabecera = "unidad,km_actual,km_ultimo_mantenimiento,intervalo_km`n"
    $invalidos = @(
        @{Nombre='numero'; Texto=$cabecera + "U1,abc,0,5000`n"}
        @{Nombre='negativo'; Texto=$cabecera + "U1,-1,0,5000`n"}
        @{Nombre='intervalo_cero'; Texto=$cabecera + "U1,10,0,0`n"}
        @{Nombre='intervalo_negativo'; Texto=$cabecera + "U1,10,0,-1`n"}
        @{Nombre='orden'; Texto=$cabecera + "U1,10,20,5000`n"}
        @{Nombre='duplicado'; Texto=$cabecera + "U1,10,0,5000`nU1,20,0,5000`n"}
        @{Nombre='unidad_ajena'; Texto=$cabecera + "U9,10,0,5000`n"}
        @{Nombre='cabecera'; Texto="codigo,km`nU1,10`n"}
        @{Nombre='infinito'; Texto=$cabecera + "U1,1.0Inf,0,5000`n"}
        @{Nombre='vacio'; Texto=''}
    )
    foreach ($caso in $invalidos) {
        $ruta = "$base/errores/$($caso.Nombre).csv"
        [IO.File]::WriteAllText((Join-Path (Get-Location) $ruta),$caso.Texto,[Text.UTF8Encoding]::new($false))
        Comprobar-Prolog "rechaza $($caso.Nombre) y conserva hechos" "$carga,findall(ok,cargar_mantenimiento('$catalogo','$ruta'),[]),findall(U-K,requiere_mantenimiento(U,K),[u2-200,u3-3000])"
    }
    Comprobar-Prolog 'archivo ausente conserva hechos' "$carga,findall(ok,cargar_mantenimiento('$catalogo','$base/ausente.csv'),[]),findall(U-K,requiere_mantenimiento(U,K),[u2-200,u3-3000])"
    [IO.File]::WriteAllText((Join-Path (Get-Location) "$base/errores/flota_vacia.csv"),$cabecera,[Text.UTF8Encoding]::new($false))
    Comprobar-Prolog 'flota vacia elimina hechos anteriores' "$carga,cargar_mantenimiento('$catalogo','$base/errores/flota_vacia.csv'),findall(U-K,requiere_mantenimiento(U,K),[])"
    [IO.File]::WriteAllText((Join-Path (Get-Location) "$base/errores/decimales.csv"),$cabecera + "U1,4999,0,5000`nU2,5000.5,0,5000`n",[Text.UTF8Encoding]::new($false))
    Comprobar-Prolog 'justo antes y kilometraje decimal' "cargar_mantenimiento('$catalogo','$base/errores/decimales.csv'),findall(U-K,requiere_mantenimiento(U,K),[u2-0.5])"
    $catalogoSeis = "$base/errores/unidades_seis.csv"
    $textoSeis = "codigo,tipo,capacidad_kg,costo_km,estado,especialidad`nU1,camion,5000,2,disponible,domiciliario`nU2,camion,3000,3,ocupada,reciclable`nU3,camion,6000,4,disponible,desmonte`n"
    [IO.File]::WriteAllText((Join-Path (Get-Location) $catalogoSeis),$textoSeis,[Text.UTF8Encoding]::new($false))
    Comprobar-Prolog 'acepta seis columnas y conserva los resultados' "cargar_mantenimiento('$catalogoSeis','$base/antes/mantenimiento.csv'),findall(U-K,requiere_mantenimiento(U,K),[u2-200,u3-3000])"
    Comprobar-Prolog 'recarga catalogos de seis y cinco columnas sin duplicar' "cargar_mantenimiento('$catalogoSeis','$base/antes/mantenimiento.csv'),$carga,findall(U,registro_mantenimiento(U,_,_,_),[u1,u2,u3])"
    $catalogosInvalidos = @(
        @{Nombre='codigo_repetido'; Texto=$textoSeis + "u1,camion,5000,2,disponible,domiciliario`n"}
        @{Nombre='columnas_distintas'; Texto=$textoSeis + "U4,camion,5000,2,disponible`n"}
        @{Nombre='cabecera_sin_codigo'; Texto=$textoSeis.Replace('codigo,tipo','identificador,tipo')}
    )
    foreach ($caso in $catalogosInvalidos) {
        $ruta = "$base/errores/catalogo_$($caso.Nombre).csv"
        [IO.File]::WriteAllText((Join-Path (Get-Location) $ruta),$caso.Texto,[Text.UTF8Encoding]::new($false))
        Comprobar-Prolog "rechaza catalogo $($caso.Nombre) y conserva hechos" "$carga,findall(ok,cargar_mantenimiento('$ruta','$base/antes/mantenimiento.csv'),[]),findall(U-K,requiere_mantenimiento(U,K),[u2-200,u3-3000])"
    }
    Comprobar-Prolog 'catalogo ausente conserva los hechos' "$carga,findall(ok,cargar_mantenimiento('$base/catalogo_ausente.csv','$base/antes/mantenimiento.csv'),[]),findall(U-K,requiere_mantenimiento(U,K),[u2-200,u3-3000])"
    Write-Output 'TOTAL Prolog mantenimiento: 24/24 comprobaciones aprobadas.'
    Write-Output 'Pruebas del menu: 2/2 comprobaciones aprobadas.'
} finally {
    Set-Location $ubicacionAnterior
    $env:PATH = $rutaAnterior
}
