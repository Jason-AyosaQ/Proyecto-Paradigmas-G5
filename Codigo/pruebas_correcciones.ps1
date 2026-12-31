param()
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'herramientas.ps1')
$raiz = Split-Path $PSScriptRoot
$trabajo = Join-Path $raiz ('build/csv_' + [guid]::NewGuid().ToString('N').Substring(0,8))
New-Item -ItemType Directory -Force $trabajo | Out-Null
$script:aprobadas = 0
$script:ejecuciones = 0
$clang = Buscar-Herramienta 'clang++'
$ghc = Buscar-Herramienta 'ghc'
$swipl = Buscar-Herramienta 'swipl'
$cpp = Join-Path $trabajo 'programa.exe'
$guardado = Join-Path $trabajo 'guardado.exe'
$programaHs = Join-Path $PSScriptRoot 'haskell/4.2.1-4.2.2, 4.2.6-4.2.7 y Adicionales - Analisis del grupo.hs'
$programaPl = Join-Path $PSScriptRoot 'prolog/4.3.1-4.3.2, 4.3.4-4.3.5 y Adicionales - Consultas del grupo.pl'
$rutaAnterior = $env:PATH
$env:PATH = (Split-Path $clang) + ';' + $env:PATH
function Comprobar([bool]$Condicion, [string]$Nombre) {
    if (!$Condicion) { throw "FALLO: $Nombre. Registros en $trabajo" }
    $script:aprobadas++
    Write-Output "OK: $Nombre"
}

function Copiar-Datos([string]$Nombre) {
    $carpeta = Join-Path $trabajo $Nombre
    New-Item -ItemType Directory -Path $carpeta | Out-Null
    Copy-Item -Path (Join-Path $raiz 'CSVs del grupo/*.csv') -Destination $carpeta
    return $carpeta
}

function Huellas([string]$Carpeta) {
    return (@(Get-ChildItem -LiteralPath $Carpeta -File -Filter '*.csv' | Sort-Object Name | ForEach-Object {
        $_.Name + ':' + (Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash
    }) -join '|')
}

# Cada proceso tiene entrada completa, un tiempo limite y su propia copia de datos.
function Ejecutar([string]$Archivo, [string[]]$Argumentos, [string]$Entrada, [string]$Carpeta) {
    if ([IO.Path]::GetFileName($Archivo) -eq 'runghc.exe') { $Argumentos = @(Fuentes-Haskell -Runghc) + $Argumentos }
    elseif ([IO.Path]::GetFileName($Archivo) -eq 'ghc.exe') { $Argumentos = $Argumentos + @(Fuentes-Haskell) }
    $inicio = [Diagnostics.ProcessStartInfo]::new()
    $inicio.FileName = $Archivo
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
    $salida = $proceso.StandardOutput.ReadToEndAsync()
    $errores = $proceso.StandardError.ReadToEndAsync()
    $proceso.StandardInput.Write($Entrada)
    $proceso.StandardInput.Close()
    if (!$proceso.WaitForExit(30000)) {
        $proceso.Kill($true)
        throw "El proceso de prueba no termino: $Archivo"
    }
    $texto = $salida.GetAwaiter().GetResult() + $errores.GetAwaiter().GetResult()
    $script:ejecuciones++
    $texto | Set-Content -LiteralPath (Join-Path $trabajo ('proceso_' + $script:ejecuciones + '.log')) -Encoding utf8 -NoNewline
    $codigo = $proceso.ExitCode
    $proceso.Dispose()
    if ($codigo -ne 0) { throw "El proceso termino con codigo ${codigo}: $texto" }
    return $texto
}

function Consultar([string]$Consulta, [string]$Carpeta) {
    return Ejecutar $swipl @('-q','-s',$programaPl,'-g',("cargar_csv,($Consulta),halt(0)"),'-t','halt(1)') '' $Carpeta
}

# Cada fallo se provoca en una copia; los CSV de trabajo quedan intactos.
try {
    $originales = Huellas (Join-Path $raiz 'CSVs del grupo')
    $fuentes = @((Join-Path $PSScriptRoot 'cpp/Adicional - Mantenimiento.cpp'),(Join-Path $PSScriptRoot 'cpp/Adicional - Menu de mantenimiento.cpp'))
    & $clang -std=c++17 -Wall -Wextra -Wpedantic -Werror -static -DSIN_MAIN_MANTENIMIENTO (Join-Path $PSScriptRoot 'cpp/4.1.1-4.1.7 y Adicionales - Gestion del grupo.cpp') @fuentes -o $cpp
    if ($LASTEXITCODE -ne 0) { throw 'No compilo el programa del grupo.' }
    & $clang -std=c++17 -Wall -Wextra -Wpedantic -Werror -static -DSIN_MAIN_MANTENIMIENTO (Join-Path $PSScriptRoot 'cpp/pruebas/pruebas_guardado_csv.cpp') @fuentes -o $guardado
    if ($LASTEXITCODE -ne 0) { throw 'No compilaron las pruebas del guardado.' }
    $archivos = @(Get-ChildItem (Join-Path $raiz 'CSVs del grupo') -Filter '*.csv' -File)
    foreach ($archivo in $archivos) {
        $datos = Copiar-Datos ('bloqueo_' + $archivo.BaseName)
        $antes = Huellas $datos
        $bloqueado = Join-Path $datos $archivo.Name
        (Get-Item $bloqueado).IsReadOnly = $true
        try { $salida = Ejecutar $cpp @() "2`n2`nR02`nU02`n4`n0`n" $datos }
        finally { (Get-Item $bloqueado).IsReadOnly = $false }
        Comprobar ((Huellas $datos) -eq $antes) ('siete CSV iguales al bloquear ' + $archivo.Name)
        Comprobar ($salida.Contains('Operacion cancelada') -and !$salida.Contains('Pedido asignado correctamente') -and !$salida.Contains('Los siete archivos CSV fueron guardados')) ('sin exito falso con ' + $archivo.Name)
        Comprobar ($salida.Contains('Unidades disponibles: 2 de 3') -and $salida.Contains('Pedidos pendientes: 3 | Asignados: 1 | Entregados: 2')) ('memoria recuperada con ' + $archivo.Name)
    }
    foreach ($caso in @(@{Nombre='clasificacion';Entrada="5`n9`n2`nU02`n1`n4`n0`n"},@{Nombre='riesgo';Entrada="5`n3`nsi`n4`n0`n"})) {
        $datos = Copiar-Datos ('bloqueo_' + $caso.Nombre)
        $antes = Huellas $datos
        $bloqueado = Join-Path $datos 'pedidos.csv'
        (Get-Item $bloqueado).IsReadOnly = $true
        try { $salida = Ejecutar $cpp @() $caso.Entrada $datos }
        finally { (Get-Item $bloqueado).IsReadOnly = $false }
        Comprobar ((Huellas $datos) -eq $antes) ('rechazo conserva CSV en ' + $caso.Nombre)
        Comprobar ($salida.Contains('PENDIENTE DE GUARDAR') -and $salida.Contains('Operacion cancelada') -and !($salida -match '\[OK\] (Especialidad|Tipo de residuo|Pedido|Unidad|R02)') -and !$salida.Contains('Los siete archivos CSV fueron guardados') -and !$salida.Contains('Cambios guardados')) ('sin confirmacion anticipada en ' + $caso.Nombre)
        Comprobar ($salida.Contains('Unidades disponibles: 2 de 3') -and $salida.Contains('Pedidos pendientes: 3 | Asignados: 1 | Entregados: 2')) ('memoria recuperada en ' + $caso.Nombre)
    }
    foreach ($i in 0..6) {
        $datos = Copiar-Datos ('reemplazo_' + $i)
        $antes = Huellas $datos
        $salida = Ejecutar $guardado @([string]$i) '' $datos
        Comprobar ($salida.Contains('siete originales recuperados') -and (Huellas $datos) -eq $antes) ('recuperacion si falla el reemplazo ' + $i)
    }
    foreach ($extension in @('tmp','bak')) {
        $datos = Copiar-Datos ('reserva_' + $extension)
        $reserva = Join-Path $datos ('pedidos.csv.' + $extension)
        Set-Content -LiteralPath $reserva -Value 'Conservar este archivo' -Encoding utf8 -NoNewline
        $hash = (Get-FileHash $reserva).Hash
        $antes = Huellas $datos
        $salida = Ejecutar $cpp @() "2`n2`nR02`nU02`n0`n" $datos
        Comprobar ((Huellas $datos) -eq $antes -and (Get-FileHash $reserva).Hash -eq $hash -and $salida.Contains('Operacion cancelada')) ('conserva un archivo ' + $extension + ' anterior')
    }
    $datos = Copiar-Datos 'precision'
    $texto = "unidad,km_actual,km_ultimo_mantenimiento,intervalo_km`nU01,214000.12345,209000.12346,5000`nU02,86500,80000,5000`nU03,214000,210000,5000`n"
    Set-Content (Join-Path $datos 'mantenimiento.csv') $texto -Encoding utf8 -NoNewline
    Set-Content (Join-Path $datos 'historial_mantenimiento.csv') "codigo_servicio,unidad,fecha,kilometraje,descripcion`nS-01,U01,2026-11-12,209000.12346,Servicio con descripción y ñ`n" -Encoding utf8 -NoNewline
    $antes = Import-Csv (Join-Path $datos 'mantenimiento.csv')
    foreach ($vuelta in 1..2) {
        $salida = Ejecutar $cpp @() "5`n5`nU01`n1`n0`n0`n" $datos
        $despues = Import-Csv (Join-Path $datos 'mantenimiento.csv')
        Comprobar (([double]$antes[0].km_actual -eq [double]$despues[0].km_actual) -and ([double]$antes[0].km_ultimo_mantenimiento -eq [double]$despues[0].km_ultimo_mantenimiento)) ('precision conservada tras guardado ' + $vuelta)
        $historial = Import-Csv (Join-Path $datos 'historial_mantenimiento.csv')
        Comprobar ([double]$historial.kilometraje -eq 209000.12346 -and $historial.descripcion -eq 'Servicio con descripción y ñ') ('historial y caracteres conservados ' + $vuelta)
        $salida = Consultar '\+requiere_mantenimiento(u01,_),writeln(ok)' $datos
        Comprobar ($salida.Contains('ok')) ('Prolog conserva clasificacion ' + $vuelta)
        $salida = Ejecutar $ghc @('-v0',('-i'+(Join-Path $PSScriptRoot 'haskell')),$programaHs,'-e','buscarDirectorioData >>= cargarDatos >>= print . map mKmActual . dMantenimientos') '' $datos
        Comprobar ($salida.Contains('214000.12345')) ('Haskell conserva valores ' + $vuelta)
    }
    foreach ($caso in @(@{Nombre='punto'; Entrada="1`n1`np01`n0`n0`n"},@{Nombre='unidad'; Entrada="1`n3`nu02`n0`n0`n"},@{Nombre='pedido'; Entrada="1`n4`nr02`n0`n0`n"})) {
        $datos = Copiar-Datos $caso.Nombre
        $antes = Huellas $datos
        $salida = Ejecutar $cpp @() $caso.Entrada $datos
        Comprobar ((Huellas $datos) -eq $antes -and $salida.Contains('Ya existe')) ('rechaza variante de mayusculas de ' + $caso.Nombre)
        $salida = Consultar 'findall(P,punto(P),Ps),length(Ps,8),findall(U,unidad(U,_,_,_,_,_),Us),length(Us,3),findall(R,pedido(R,_,_,_,_,_,_,_),Rs),length(Rs,6),writeln(ok)' $datos
        Comprobar ($salida.Contains('ok')) ('Prolog no pierde datos tras rechazar ' + $caso.Nombre)
    }
    foreach ($valor in @('inf','-inf','nan','1e999')) {
        $datos = Copiar-Datos ('numero_' + $valor.Replace('-','menos'))
        $salida = Ejecutar $cpp @() "1`n2`nP01`nP03`n$valor`n1.25`n3`nhabilitada`n0`n0`n" $datos
        $conexion = Import-Csv (Join-Path $datos 'conexiones.csv') | Where-Object { $_.origen -eq 'P01' -and $_.destino -eq 'P03' }
        Comprobar ($salida.Contains('[ERROR]') -and @($conexion).Count -eq 1 -and [double]$conexion.distancia_km -eq 1.25) ('rechaza ' + $valor + ' y acepta la correccion')
    }
    $datos = Copiar-Datos 'numeros'
    $expr = 'print ([leerDecimal "NaN",leerDecimal "Infinity",leerDecimal "1e999"]==[Nothing,Nothing,Nothing])'
    $salida = Ejecutar $ghc @('-v0',('-i'+(Join-Path $PSScriptRoot 'haskell')),$programaHs,'-e',$expr) '' $datos
    Comprobar ($salida.Trim() -eq 'True') 'lector Haskell rechaza numeros no finitos'
    $salida = Ejecutar $cpp @() "5`n9`n1`nU04`n1`ninf`n3000`nnan`n3.55`ndisponible`n2`n0`n0`n0`n" $datos
    $unidad = Import-Csv (Join-Path $datos 'unidades.csv') | Where-Object codigo -eq U04
    Comprobar (@($unidad).Count -eq 1 -and [double]$unidad.capacidad_kg -eq 3000 -and [double]$unidad.costo_km -eq 3.55) 'registro especializado rechaza infinito y NaN'
    foreach ($caso in @(@{Nombre='justo'; Litros='0.3'; Distancia='3'; Alcanza=$true},@{Nombre='sobra'; Litros='0.30000001'; Distancia='3'; Alcanza=$true},@{Nombre='falta'; Litros='0.29999999'; Distancia='3'; Alcanza=$false},@{Nombre='vacio'; Litros='0'; Distancia='3'; Alcanza=$false})) {
        $datos = Copiar-Datos $caso.Nombre
        Set-Content (Join-Path $datos 'combustible.csv') "unidad,capacidad_tanque_l,combustible_actual_l,consumo_l_km`nU02,150,$($caso.Litros),0.1`n" -Encoding utf8 -NoNewline
        $antes = Huellas $datos
        $expr = 'print (let c=Combustible "U02" 150 ' + $caso.Litros + ' 0.1 in (null (unidadesInsuficientes 3 [c]),litrosFaltantes 3 c==0))'
        $esperado = if ($caso.Alcanza) { '(True,True)' } else { '(False,False)' }
        $salida = Ejecutar $ghc @('-v0',('-i'+(Join-Path $PSScriptRoot 'haskell')),$programaHs,'-e',$expr) '' $datos
        Comprobar ($salida.Trim() -eq $esperado) ('combustible Haskell ' + $caso.Nombre)
        $consulta = if ($caso.Alcanza) { 'combustible_suficiente(u02,3),litros_faltantes(u02,3,F),F=:=0' } else { '\+combustible_suficiente(u02,3),litros_faltantes(u02,3,F),F>0' }
        $salida = Consultar ($consulta + ',writeln(ok)') $datos
        Comprobar ($salida.Contains('ok')) ('combustible Prolog ' + $caso.Nombre)
        $salida = Ejecutar $cpp @() "5`n6`nU02`n3`n0`n0`n" $datos
        if ($caso.Alcanza) {
            $actual = [double](Import-Csv (Join-Path $datos 'combustible.csv')).combustible_actual_l
            $esperado = [Math]::Max(0.0,([double]$caso.Litros - 0.3))
            Comprobar ($salida.Contains('Consumo registrado') -and $actual -ge 0 -and [Math]::Abs($actual - $esperado) -lt 1e-15) ('combustible C++ ' + $caso.Nombre)
        } else { Comprobar ($salida.Contains('Combustible insuficiente') -and (Huellas $datos) -eq $antes) ('combustible C++ ' + $caso.Nombre) }
    }
    $datos = Copiar-Datos 'tanque'
    Set-Content (Join-Path $datos 'combustible.csv') "unidad,capacidad_tanque_l,combustible_actual_l,consumo_l_km`nU02,0.3,0.1,0.1`n" -Encoding utf8 -NoNewline
    $salida = Ejecutar $cpp @() "5`n5`nU02`n0.2`n0`n0`n" $datos
    Comprobar ($salida.Contains('Abastecimiento registrado') -and [double](Import-Csv (Join-Path $datos 'combustible.csv')).combustible_actual_l -eq 0.3) 'abastecimiento justo sin superar el tanque'
    $antes = Huellas $datos
    $salida = Ejecutar $cpp @() "5`n5`nU02`n0.00000001`n0`n0`n" $datos
    Comprobar ($salida.Contains('supera la capacidad') -and (Huellas $datos) -eq $antes) 'exceso real de combustible rechazado'
    $salida = Consultar 'combustible_suficiente(u02,0),\+combustible_suficiente(u02,-1),writeln(ok)' $datos
    Comprobar ($salida.Contains('ok')) 'Prolog acepta distancia cero y rechaza negativa'
    Set-Content (Join-Path $datos 'combustible.csv') "unidad,capacidad_tanque_l,combustible_actual_l,consumo_l_km`nU02,1e308,1e308,1e308`n" -Encoding utf8 -NoNewline
    $antes = Huellas $datos
    $salida = Ejecutar $cpp @() "5`n6`nU02`n1e308`n0`n0`n" $datos
    Comprobar ($salida.Contains('Combustible insuficiente') -and (Huellas $datos) -eq $antes) 'C++ rechaza desbordamiento sin guardar'
    $salida = Consultar '\+combustible_suficiente(u02,1.0e308),writeln(ok)' $datos
    Comprobar ($salida.Contains('ok')) 'Prolog no acepta un consumo desbordado'
    Comprobar ((Huellas (Join-Path $raiz 'CSVs del grupo')) -eq $originales) 'CSV originales intactos'
    Write-Output "RESULTADO: $script:aprobadas comprobaciones de correcciones aprobadas."
    Write-Output "Registros: $trabajo"
} finally { $env:PATH = $rutaAnterior }





