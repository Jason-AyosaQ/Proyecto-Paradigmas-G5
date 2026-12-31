param()
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'herramientas.ps1')
$raiz = Split-Path -Parent $PSScriptRoot
$trabajo = Join-Path $raiz ('build/integracion_diana_' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $trabajo | Out-Null
$script:aprobadas = 0
$script:ejecuciones = 0
$clang = Buscar-Herramienta 'clang++'
$ghc = Buscar-Herramienta 'ghc'
$runghc = Buscar-Herramienta 'runghc'
$swipl = Buscar-Herramienta 'swipl'
$cpp = Join-Path $PSScriptRoot 'cpp/build/programa_grupo.exe'
$programaHs = Join-Path $PSScriptRoot 'haskell/4.2.1-4.2.2, 4.2.6-4.2.7 y Adicionales - Analisis del grupo.hs'
$programaPl = Join-Path $PSScriptRoot 'prolog/4.3.1-4.3.2, 4.3.4-4.3.5 y Adicionales - Consultas del grupo.pl'
$rutaAnterior = $env:PATH
$env:PATH = (Split-Path -Parent $clang) + ';' + $env:PATH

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
    $inicio.WorkingDirectory = $raiz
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
    $texto | Set-Content -LiteralPath (Join-Path $trabajo ('proceso_' + $script:ejecuciones + '.log')) -Encoding utf8
    $codigo = $proceso.ExitCode
    $proceso.Dispose()
    if ($codigo -ne 0) { throw "El proceso termino con codigo ${codigo}: $texto" }
    return $texto
}

function Consultar([string]$Consulta, [string]$Carpeta) {
    return Ejecutar $swipl @('-q','-s',$programaPl,'-g',("cargar_csv,($Consulta),halt(0)"),'-t','halt(1)') '' $Carpeta
}

try {
    $huellasDatos = Huellas (Join-Path $raiz 'CSVs del grupo')
    & (Join-Path $PSScriptRoot 'programa.ps1') -SoloCompilar -Datos (Join-Path $raiz 'CSVs del grupo')
    $datos = Copiar-Datos 'lectura'
    $antes = Huellas $datos
    $salida = Ejecutar $cpp @() "4`n0`n" $datos
    Comprobar ($salida.Contains('Puntos registrados: 8')) 'C++ carga ocho puntos'
    Comprobar ($salida.Contains('Unidades disponibles: 2 de 3')) 'C++ conserva las tres unidades compartidas'
    Comprobar ($salida.Contains('Cerradas: 4')) 'C++ carga los cierres actuales'
    Comprobar ((Huellas $datos) -eq $antes) 'consultar C++ no cambia los CSV'
    $salida = Ejecutar $runghc @('-Wall','-Werror',('-i'+(Join-Path $PSScriptRoot 'haskell')),$programaHs) "1`n0`n" $datos
    Comprobar ($salida.Contains('Unidades: 3') -and $salida.Contains('Conexiones: 12') -and $salida.Contains('Pedidos: 6')) 'Haskell lee los mismos registros'
    $salida = Consultar "findall(P,punto(P),Ps),length(Ps,8),findall(U,unidad(U,_,_,_,_,_),[u01,u02,u03]),findall(R,pedido(R,_,_,_,_,_,_,_),Rs),length(Rs,6),writeln(ok)" $datos
    Comprobar ($salida.Contains('ok')) 'Prolog lee los mismos registros sin perder el residuo'
    Comprobar ((Huellas $datos) -eq $antes) 'Haskell y Prolog no escriben los CSV'

    $expresion = 'print (let cs=[Conexion "A" "B" 2.5 10 "habilitada",Conexion "B" "C" 2 8 "habilitada",Conexion "C" "A" 1 4 "habilitada",Conexion "A" "D" 3 5 "cerrada"] in [costoRuta cs ["A","B","C"]==Right(4.5,18),costoRuta cs ["C","B","A"]==Right(4.5,18),costoRuta cs ["A"]==Right(0,0),costoRuta cs []==Left "La ruta esta vacia.",costoRuta cs ["A","D"]==Left "El tramo A -> D esta cerrado.",costoRuta cs ["B","D"]==Left "El tramo B -> D no existe.",rutasPosibles cs "A" "C"==[["A","B","C"],["A","C"]],rutasPosibles cs "A" "A"==[["A"]],rutasPosibles cs "A" "D"==[],vecinos cs "A"==["B","C"]])'
    $salida = Ejecutar $ghc @('-v0',('-i'+(Join-Path $PSScriptRoot 'haskell')),$programaHs,'-e',$expresion) '' $datos
    Comprobar ($salida.Trim() -eq '[True,True,True,True,True,True,True,True,True,True]') 'diez resultados exactos de vecinos, rutas y costos conectados'
    $salida = Ejecutar $runghc @('-Wall','-Werror',('-i'+(Join-Path $PSScriptRoot 'haskell')),$programaHs) "2`n2`nP01`nP01`n0`n0`n" $datos
    Comprobar ($salida.Contains('Rutas posibles de P01 a P01: 1') -and $salida.Contains('0.00 km')) 'el menu Haskell acepta origen igual al destino'

    $asignacion = Copiar-Datos 'asignacion'
    $salida = Ejecutar $cpp @() "2`n2`nR02`nU02`n0`n0`n" $asignacion
    Comprobar ($salida.Contains('Pedido asignado correctamente')) 'el menu acepta una asignacion valida'
    $pedido = Import-Csv -LiteralPath (Join-Path $asignacion 'pedidos.csv') | Where-Object codigo -eq R02
    $unidad = Import-Csv -LiteralPath (Join-Path $asignacion 'unidades.csv') | Where-Object codigo -eq U02
    Comprobar ($pedido.estado -eq 'asignado' -and $pedido.unidad_asignada -eq 'U02' -and $unidad.estado -eq 'ocupada') 'la asignacion se guarda en los dos CSV'
    $salida = Consultar "pedido(r02,_,_,950,_,asignado,u02,reciclable),unidad(u02,_,_,_,ocupada,reciclable),writeln(ok)" $asignacion
    Comprobar ($salida.Contains('ok')) 'Prolog recupera la asignacion de C++'
    $salida = Ejecutar $cpp @() "2`n3`nR02`n0`n0`n" $asignacion
    $pedido = Import-Csv -LiteralPath (Join-Path $asignacion 'pedidos.csv') | Where-Object codigo -eq R02
    $unidad = Import-Csv -LiteralPath (Join-Path $asignacion 'unidades.csv') | Where-Object codigo -eq U02
    Comprobar ($pedido.estado -eq 'entregado' -and $unidad.estado -eq 'disponible') 'reiniciar y entregar libera la unidad y guarda el resultado'
    $antes = Huellas $asignacion
    $null = Ejecutar $cpp @() "2`n3`nR02`n0`n0`n" $asignacion
    Comprobar ((Huellas $asignacion) -eq $antes) 'una entrega repetida no cambia los archivos'

    foreach ($caso in @(@{Nombre='unidad ocupada';Pedido='R04';Unidad='U01'},@{Nombre='especialidad distinta';Pedido='R02';Unidad='U03'},@{Nombre='unidad inexistente';Pedido='R02';Unidad='U99'})) {
        $carpeta = Copiar-Datos ('rechazo_'+$caso.Unidad)
        $antes = Huellas $carpeta
        $salida = Ejecutar $cpp @() ("2`n2`n"+$caso.Pedido+"`n"+$caso.Unidad+"`n0`n0`n") $carpeta
        Comprobar ($salida.Contains('[ERROR]') -and (Huellas $carpeta) -eq $antes) ('rechazo sin cambios: '+$caso.Nombre)
    }

    $cierres = Copiar-Datos 'cierres'
    $null = Ejecutar $cpp @() "2`n1`nP02`nP01`ncerrar`n0`n0`n" $cierres
    $salida = Consultar "\+ conectado(p01,p02,_),\+ conectado(p02,p01,_),writeln(ok)" $cierres
    Comprobar ($salida.Contains('ok')) 'cerrar en sentido inverso se refleja en Prolog en ambos sentidos'
    $null = Ejecutar $cpp @() "2`n1`nP01`nP02`nhabilitar`n0`n0`n" $cierres
    $salida = Consultar "conectado(p01,p02,0.55),conectado(p02,p01,0.55),writeln(ok)" $cierres
    Comprobar ($salida.Contains('ok')) 'habilitar restaura los dos sentidos'

    $mantenimiento = Copiar-Datos 'servicio'
    $salida = Ejecutar $cpp @() "5`n8`n2`nS_INTEGRACION`nU02`n2026-11-15`n86500`nCambio de aceite, revision y filtro`n0`n0`n0`n" $mantenimiento
    Comprobar ($salida.Contains('Mantenimiento registrado: servicio S_INTEGRACION')) 'el menu del grupo abre y guarda el mantenimiento validado'
    $historial = @(Import-Csv -LiteralPath (Join-Path $mantenimiento 'historial_mantenimiento.csv'))
    Comprobar ($historial.Count -eq 1 -and $historial[0].descripcion -eq 'Cambio de aceite, revision y filtro') 'historial conserva el servicio y la coma de la descripcion'
    $unidad = Import-Csv -LiteralPath (Join-Path $mantenimiento 'unidades.csv') | Where-Object codigo -eq U02
    Comprobar ($unidad.estado -eq 'disponible') 'mantenimiento no cambia la disponibilidad'
    $salida = Consultar "\+ requiere_mantenimiento(u02,_),registro_mantenimiento(u03,214000,210000,5000),\+ requiere_mantenimiento(_,_),writeln(ok)" $mantenimiento
    Comprobar ($salida.Contains('ok')) 'Prolog vuelve a cargar el servicio y deja de marcar U02 pendiente'
    $salida = Ejecutar $runghc @('-Wall','-Werror',('-i'+(Join-Path $PSScriptRoot 'haskell')),$programaHs) "5`n1`n0`n0`n" $mantenimiento
    Comprobar ($salida.Contains('U02: le faltan 5000 km') -and $salida.Contains('U03: le faltan 1000 km')) 'Haskell vuelve a cargar el servicio y conserva el kilometraje de U03'
    $salida = Ejecutar $cpp @() "5`n8`n4`n0`n0`n0`n" $mantenimiento
    Comprobar ($salida.Contains('S_INTEGRACION')) 'el historial sigue presente al reiniciar el programa'
    $antes = Huellas $mantenimiento
    $salida = Ejecutar $cpp @() "5`n8`n2`nS_INVALIDO`nU02`n2026-02-30`n86500`nServicio invalido`n0`n0`n0`n" $mantenimiento
    Comprobar ((Huellas $mantenimiento) -eq $antes -and !$salida.Contains('Mantenimiento registrado: servicio S_INVALIDO')) 'fecha inexistente rechazada sin cambiar los siete CSV'
    foreach ($cancelacion in @('V','v','/volver')) {
        $antes = Huellas $mantenimiento
        $salida = Ejecutar $cpp @() ("5`n8`n2`n"+$cancelacion+"`n0`n0`n0`n") $mantenimiento
        Comprobar ((Huellas $mantenimiento) -eq $antes -and $salida.Contains('Operacion cancelada')) ('cancelacion desde el menu del grupo: '+$cancelacion)
    }
    foreach ($carga in @(3000,3001)) {
        $carpeta = Copiar-Datos ('capacidad_'+$carga)
        $pedidos = @(Import-Csv -LiteralPath (Join-Path $carpeta 'pedidos.csv'))
        ($pedidos | Where-Object codigo -eq R02).carga_kg = [string]$carga
        $pedidos | Export-Csv -LiteralPath (Join-Path $carpeta 'pedidos.csv') -NoTypeInformation -Encoding utf8
        $antes = Huellas $carpeta
        $salida = Ejecutar $cpp @() "2`n2`nR02`nU02`n0`n0`n" $carpeta
        $pedido = Import-Csv -LiteralPath (Join-Path $carpeta 'pedidos.csv') | Where-Object codigo -eq R02
        if ($carga -eq 3000) {
            Comprobar ($pedido.estado -eq 'asignado') 'el menu acepta capacidad exactamente suficiente'
        } else {
            Comprobar ($pedido.estado -eq 'pendiente' -and (Huellas $carpeta) -eq $antes) 'capacidad insuficiente conserva los siete CSV'
        }
    }
    foreach ($codigo in @('R99','R01')) {
        $carpeta = Copiar-Datos ('pedido_rechazado_'+$codigo)
        $antes = Huellas $carpeta
        $salida = Ejecutar $cpp @() ("2`n2`n"+$codigo+"`n0`n0`n") $carpeta
        Comprobar ($salida.Contains('[ERROR]') -and (Huellas $carpeta) -eq $antes) ('pedido inexistente o no pendiente: '+$codigo)
    }
    $consulta = "retractall(conexion(_,_,_,_,_)),retractall(pedido(_,_,_,_,_,_,_,_)),assertz(conexion(a,b,2.5,10,habilitada)),assertz(conexion(b,c,2,8,habilitada)),assertz(conexion(c,a,1,4,habilitada)),assertz(conexion(a,d,3,5,cerrada)),assertz(pedido(rbien,a,c,100,alta,pendiente,'',reciclable)),assertz(pedido(rmal,a,d,100,alta,pendiente,'',reciclable)),assertz(pedido(rasignado,a,d,100,alta,asignado,u02,reciclable)),assertz(pedido(rentregado,a,d,100,alta,entregado,u02,reciclable)),conectado(a,b,2.5),conectado(b,a,2.5),alcanzable(a,c),alcanzable(c,b),\+ conectado(a,d,_),\+ alcanzable(a,d),\+ alcanzable(a,z),ruta_evitando(a,c,b,[a,c]),pedidos_inaccesibles([rmal]),writeln(ok)"
    $salida = Consultar $consulta $datos
    Comprobar ($salida.Contains('ok')) 'Prolog termina con ciclos, usa alternativas y devuelve solo el pendiente inaccesible'
    $expresion = 'print (cargaPorUnidad [Unidad "U02" "Baranda" 3000 3.2 "disponible" "reciclable"] [Pedido "R03" "A" "B" 1800 "media" "entregado" "U02" "reciclable"] == [("U02",0,1800)])'
    $salida = Ejecutar $ghc @('-v0',('-i'+(Join-Path $PSScriptRoot 'haskell')),$programaHs,'-e',$expresion) '' $datos
    Comprobar ($salida.Trim() -eq 'True') 'el reporte separa carga asignada de carga entregada'
    $clasificacion = Copiar-Datos 'clasificacion'
    $null = Ejecutar $cpp @() "5`n9`n2`nu02`n1`n0`n0`n0`n" $clasificacion
    $unidad = Import-Csv -LiteralPath (Join-Path $clasificacion 'unidades.csv') | Where-Object codigo -eq U02
    Comprobar ($unidad.especialidad -eq 'domiciliario') 'clasificacion de Juan guarda la nueva especialidad'
    $salida = Consultar 'camion_compatible(r04,u02),writeln(ok)' $clasificacion
    Comprobar ($salida.Contains('ok')) 'Prolog recupera la especialidad registrada por Juan'
    $null = Ejecutar $cpp @() "5`n9`n4`nR02`n1`n0`n0`n0`n" $clasificacion
    $pedido = Import-Csv -LiteralPath (Join-Path $clasificacion 'pedidos.csv') | Where-Object codigo -eq R02
    Comprobar ($pedido.tipo_residuo -eq 'domiciliario') 'clasificacion de Juan guarda el tipo de residuo pendiente'
    $rutaHs = $clasificacion.Replace('\','/') + '/'
    $expresion = 'cargarDatos "'+$rutaHs+'" >>= print . map pTipoResiduo . filter ((== "R02") . pCodigo) . dPedidos'
    $salida = Ejecutar $ghc @('-v0',('-i'+(Join-Path $PSScriptRoot 'haskell')),$programaHs,'-e',$expresion) '' $clasificacion
    Comprobar ($salida.Trim() -eq '["domiciliario"]') 'Haskell recupera el tipo de residuo registrado por Juan'
    $null = Ejecutar $cpp @() "5`n9`n5`nR02`nU02`n0`n0`n0`n" $clasificacion
    $pedido = Import-Csv -LiteralPath (Join-Path $clasificacion 'pedidos.csv') | Where-Object codigo -eq R02
    $unidad = Import-Csv -LiteralPath (Join-Path $clasificacion 'unidades.csv') | Where-Object codigo -eq U02
    Comprobar ($pedido.estado -eq 'asignado' -and $pedido.unidad_asignada -eq 'U02' -and $unidad.estado -eq 'ocupada') 'asignacion especializada de Juan actualiza los dos registros'
    foreach ($entrada in @("5`n9`n2`nU02`n0`n0`n0`n","5`n9`n4`nR02`n0`n0`n0`n")) {
        $antes = Huellas $clasificacion
        $salida = Ejecutar $cpp @() $entrada $clasificacion
        Comprobar ($salida.Contains('[ERROR]') -and (Huellas $clasificacion) -eq $antes) 'clasificacion rechazada conserva la asignacion y los siete CSV'
    }
    foreach ($entrada in @("5`n9`n2`nU99`n0`n0`n0`n","5`n9`n4`nR99`n0`n0`n0`n","5`n9`n5`nR04`nU03`n0`n0`n0`n")) {
        $antes = Huellas $clasificacion
        $salida = Ejecutar $cpp @() $entrada $clasificacion
        Comprobar ($salida.Contains('[ERROR]') -or $salida.Contains('[RECHAZADO]')) 'clasificacion informa un codigo inexistente o una especialidad incompatible'
        Comprobar ((Huellas $clasificacion) -eq $antes) 'rechazo en el menu de Juan no escribe archivos'
    }
    $registro = Copiar-Datos 'registro_especializado'
    $null = Ejecutar $cpp @() "5`n9`n1`nU07`nCamion de prueba, clasificacion`n2500`n4.2`n2`n0`n0`n0`n" $registro
    $unidades = @(Import-Csv -LiteralPath (Join-Path $registro 'unidades.csv'))
    $unidad = $unidades | Where-Object codigo -eq U07
    Comprobar ($unidades.Count -eq 4 -and (($unidades.codigo | Sort-Object) -join ',') -eq 'U01,U02,U03,U07' -and $unidad.tipo -eq 'Camion de prueba, clasificacion' -and $unidad.especialidad -eq 'reciclable') 'registro especializado conserva las tres unidades y agrega otra con coma en su descripcion'
    $antes = Huellas $registro
    $null = Ejecutar $cpp @() "5`n9`n1`nu01`n0`n0`n0`n" $registro
    Comprobar ((Huellas $registro) -eq $antes) 'registro especializado rechaza el codigo duplicado en minusculas'
    $antes = Huellas $registro
    $null = Ejecutar $cpp @() "5`n9`n3`nR99`nP99`n0`n0`n0`n" $registro
    Comprobar ((Huellas $registro) -eq $antes) 'el registro de pedidos desde clasificacion conserva la validacion de puntos'
    $combustible = Copiar-Datos 'combustible_carlos'
    $rutaHs = $combustible.Replace('\','/') + '/'
    $expresion = 'do { d <- cargarDatos "'+$rutaHs+'"; print (map cbUnidad (dCombustibles d),map cbCapacidad (dCombustibles d),map cbActual (dCombustibles d),map cbConsumo (dCombustibles d),combustibleTotal (dCombustibles d)) }'
    $salida = Ejecutar $ghc @('-v0',('-i'+(Join-Path $PSScriptRoot 'haskell')),$programaHs,'-e',$expresion) '' $combustible
    Comprobar ($salida.Trim() -eq '(["U01","U02","U03"],[280.0,150.0,200.0],[180.0,50.0,100.0],[0.95,0.76,0.76],330.0)') 'Haskell lee los consumos de referencia y suma 330 litros'
    $salida = Consultar 'findall(U,combustible(U,_,_,_),Us),Us=[u01,u02,u03],autonomia_km(u02,A),abs(A-50/0.76)<0.000001,litros_necesarios(u02,120,L),abs(L-91.2)<0.000001,litros_faltantes(u02,120,F),abs(F-41.2)<0.000001,\+combustible_suficiente(u02,120),combustible_suficiente(u02,0),\+combustible_suficiente(u02,-1),\+litros_necesarios(u02,-1,_),\+autonomia_km(u99,_),writeln(ok)' $combustible
    Comprobar ($salida.Trim() -eq 'ok') 'Prolog: consumos, faltantes, cero, negativos y unidad inexistente'
    $salida = Consultar 'findall(P-D,evaluar_riesgo_sanitario(P,D),R),R=[p02-3,p04-4],nivel_riesgo_sanitario(p01,medio,2),nivel_riesgo_sanitario(p03,bajo,1),\+nivel_riesgo_sanitario(p07,_,_),findall(P-Z,pedido_prioritario_por_riesgo(P,Z),Ps),Ps=[r02-p04,r04-p02],findall(U,camion_sugerido_por_riesgo(r02,U),Us),Us=[u02],cargar_csv,findall(P-D,evaluar_riesgo_sanitario(P,D),R2),R2=R,writeln(ok)' $combustible
    Comprobar ($salida.Trim() -eq 'ok') 'Prolog: riesgo exacto, pedidos pendientes, compatibilidad y recarga sin duplicados'
    $salida = Consultar 'assertz(combustible(utest,100,50,0.5)),combustible_suficiente(utest,100),\+combustible_suficiente(utest,100.01),litros_faltantes(utest,100,Cero),Cero=:=0,\+insertar_combustible([utest2,0,0,0.5]),\+insertar_combustible([utest2,100,-1,0.5]),\+insertar_combustible([utest2,100,101,0.5]),\+insertar_combustible([utest2,100,10,0]),\+combustible(utest2,_,_,_),cargar_csv,\+combustible(utest,_,_,_),writeln(ok)' $combustible
    Comprobar ($salida.Trim() -eq 'ok') 'Prolog: autonomia exacta, exceso, registros invalidos y recarga limpia'
    $sinCombustible = Copiar-Datos 'sin_combustible'
    Move-Item -LiteralPath (Join-Path $sinCombustible 'combustible.csv') -Destination (Join-Path $sinCombustible 'combustible.recibido')
    $salida = Consultar '\+combustible(_,_,_,_),writeln(ok)' $sinCombustible
    Comprobar ($salida.Trim() -eq 'ok') 'Prolog no mezcla el combustible de otra carpeta cuando falta el archivo elegido'
    $null = Ejecutar $cpp @() "5`n5`nU01`n100`n0`n0`n" $combustible
    $control = Import-Csv -LiteralPath (Join-Path $combustible 'combustible.csv') | Where-Object unidad -eq U01
    Comprobar ($control.combustible_actual_l -eq '280') 'el abastecimiento usa la capacidad exacta del CSV de Carlos'
    $salida = Consultar 'combustible(u01,280,280,_),combustible_suficiente(u01,200),writeln(ok)' $combustible
    Comprobar ($salida.Trim() -eq 'ok') 'Prolog relee el abastecimiento registrado desde C++'
    $antes = Huellas $combustible
    $salida = Ejecutar $cpp @() "5`n5`nU01`n0.1`n0`n0`n" $combustible
    Comprobar ($salida.Contains('supera la capacidad') -and (Huellas $combustible) -eq $antes) 'superar el tanque de Carlos conserva los siete archivos'
    Comprobar ((Huellas (Join-Path $raiz 'CSVs del grupo')) -eq $huellasDatos) 'los siete CSV del proyecto permanecen intactos durante las pruebas'
    Write-Output "Integracion: $script:aprobadas comprobaciones aprobadas; diez resultados puros incluidos."
    Write-Output "Registros de prueba: $trabajo"
} finally { $env:PATH = $rutaAnterior }
