$ErrorActionPreference = 'Stop'
$carpetaCpp = Split-Path -Parent $PSScriptRoot
$carpetaPruebas = Join-Path $carpetaCpp 'build/mantenimiento_prueba'
$menu = Join-Path $carpetaCpp 'build/menu_mantenimiento.exe'
$aviso = 'Puede escribir V, v o /volver en cualquier pregunta para volver al menu sin guardar.'
$cancelacion = 'Operacion cancelada. No se cambiaron datos ni archivos.'
$comprobaciones = 0
$carpetaEjecucion = 'build/mantenimiento_prueba/cancelacion/' + [DateTime]::UtcNow.ToString('yyyyMMddHHmmssfffffff')

function Ejecutar-Menu([string]$Carpeta, [string[]]$Respuestas) {
    $inicio = [Diagnostics.ProcessStartInfo]::new()
    $inicio.FileName = $menu
    $inicio.WorkingDirectory = $carpetaCpp
    $inicio.UseShellExecute = $false
    $inicio.CreateNoWindow = $true
    $inicio.RedirectStandardInput = $true
    $inicio.RedirectStandardOutput = $true
    $inicio.RedirectStandardError = $true
    $inicio.StandardInputEncoding = [Text.UTF8Encoding]::new($false)
    $inicio.StandardOutputEncoding = [Text.UTF8Encoding]::new($false)
    $inicio.StandardErrorEncoding = [Text.UTF8Encoding]::new($false)
    $inicio.ArgumentList.Add($Carpeta)
    $proceso = [Diagnostics.Process]::new()
    $proceso.StartInfo = $inicio
    try {
        $null = $proceso.Start()
        $salida = $proceso.StandardOutput.ReadToEndAsync()
        $errores = $proceso.StandardError.ReadToEndAsync()
        $proceso.StandardInput.WriteLine(($Respuestas -join "`n"))
        $proceso.StandardInput.Close()
        if (!$proceso.WaitForExit(10000)) {
            $proceso.Kill($true)
            $proceso.WaitForExit()
            throw 'El menu no termino en diez segundos.'
        }
        $texto = $salida.GetAwaiter().GetResult()
        $diagnostico = $errores.GetAwaiter().GetResult()
        if ($proceso.ExitCode -ne 0 -or $diagnostico.Trim()) { throw "Fallo del menu: $diagnostico" }
        return $texto
    } finally { $proceso.Dispose() }
}

# Incluye las fechas para detectar incluso un guardado del mismo contenido.
function Estado-Archivos([string]$Carpeta) {
    $estado = foreach ($archivo in (Get-ChildItem -LiteralPath $Carpeta -Force | Sort-Object Name)) {
        if ($archivo.PSIsContainer) {
            "$($archivo.Name)|carpeta"
        } else {
            $hash = (Get-FileHash -LiteralPath $archivo.FullName).Hash
            "$($archivo.Name)|$hash|$($archivo.Length)|$($archivo.LastWriteTimeUtc.Ticks)"
        }
    }
    return $estado -join "`n"
}

# Los datos libres pueden tener tildes; los textos que agrega el menu deben ser ASCII.
function Comprobar-MensajesASCII([string]$Salida, [string[]]$Datos = @()) {
    $texto = $Salida
    foreach ($dato in $Datos) { $texto = $texto.Replace($dato,'') }
    if ($texto -match '[^\x00-\x7F]') { throw 'El menu agrego un mensaje con caracteres fuera de ASCII.' }
}

if (!(Test-Path -LiteralPath $menu)) { throw 'Primero compile menu_mantenimiento.exe.' }

$campos = @(
    'Codigo del camion - ejemplo: U2'
    'Kilometraje actual del camion, en km - ejemplo: 45300'
    'Kilometraje del ultimo mantenimiento, en km - ejemplo: 40000'
    'Intervalo entre mantenimientos, en km - ejemplo: 5000'
    'Codigo del servicio (identificador unico de este mantenimiento) - ejemplo: S2'
    'Codigo del camion que recibio el mantenimiento - ejemplo: U2'
    'Fecha del mantenimiento (ano-mes-dia: AAAA-MM-DD) - ejemplo: 2026-11-13'
    'Kilometraje del camion al realizar el mantenimiento, en km - ejemplo: 45300'
    'Descripcion del mantenimiento realizado - ejemplo: Cambio de aceite y filtro'
)

function Comprobar-Preguntas([string]$Salida, [string[]]$Esperadas) {
    $texto = $Salida.Replace("`r`n","`n")
    $posicion = 0
    foreach ($pregunta in $Esperadas) {
        $bloque = "$pregunta`n[V] Volver al menu`nRespuesta: "
        $encontrada = $texto.IndexOf($bloque,$posicion)
        if ($encontrada -lt 0) { throw "Falta pregunta, ejemplo o control de vuelta: $pregunta" }
        $posicion = $encontrada + $bloque.Length
    }
    if ([regex]::Matches($texto,'\[V\] Volver al menu').Count -ne $Esperadas.Count -or
        [regex]::Matches($texto,'Respuesta: ').Count -ne $Esperadas.Count) { throw 'No se mostro un control de vuelta por pregunta.' }
}

function Comprobar-MenuPrincipal([string]$Salida) {
    $opciones = @('1. Registrar o actualizar kilometraje de un camion',
        '2. Registrar un mantenimiento realizado', '3. Ver kilometrajes y ultimo mantenimiento',
        '4. Ver historial de mantenimientos', '0. Salir') -join "`n"
    if (!$Salida.Replace("`r`n","`n").Contains($opciones)) { throw 'El menu no muestra las cinco opciones en lineas separadas.' }
}

$preguntas = @(
    @{ Nombre='opcion 1 nueva: unidad'; Respuestas=@('1','/volver'); Campos=@($campos[0]) }
    @{ Nombre='opcion 1 nueva: km actuales'; Respuestas=@('1','U4','/volver'); Campos=$campos[0..1] }
    @{ Nombre='opcion 1 nueva: ultimo mantenimiento'; Respuestas=@('1','U4','0','/volver'); Campos=$campos[0..2] }
    @{ Nombre='opcion 1 nueva: intervalo'; Respuestas=@('1','U4','0','0','/volver'); Campos=$campos[0..3] }
    @{ Nombre='opcion 2: codigo'; Respuestas=@('2','/volver'); Campos=@($campos[4]) }
    @{ Nombre='opcion 2: unidad'; Respuestas=@('2','S2','/volver'); Campos=$campos[4..5] }
    @{ Nombre='opcion 2: fecha'; Respuestas=@('2','S2','U2','/volver'); Campos=$campos[4..6] }
    @{ Nombre='opcion 2: kilometraje'; Respuestas=@('2','S2','U2','2026-11-13','/volver'); Campos=$campos[4..7] }
    @{ Nombre='opcion 2: descripcion'; Respuestas=@('2','S2','U2','2026-11-13','45200','/volver'); Campos=$campos[4..8] }
)
$preguntasActualizacion = @(
    @{ Nombre='opcion 1 existente: unidad'; Respuestas=@('1','/volver'); Campos=@($campos[0]) }
    @{ Nombre='opcion 1 existente: km actuales'; Respuestas=@('1','U2','/volver'); Campos=$campos[0..1] }
)

# Cada caso usa su propia carpeta; la consulta posterior comprueba la memoria del mismo proceso.
foreach ($escenario in @('cargados','sin_csv')) {
    $casos = $preguntas
    if ($escenario -eq 'cargados') { $casos += $preguntasActualizacion }
    $indice = 0
    foreach ($caso in $casos) {
        $indice++
        $indiceControl = 0
        foreach ($control in @('V','v','/volver')) {
            $indiceControl++
            $carpetaRelativa = "$carpetaEjecucion/$escenario/$indice/$indiceControl"
            $carpeta = Join-Path $carpetaCpp $carpetaRelativa
            New-Item -ItemType Directory -Path $carpeta -Force | Out-Null
            Copy-Item -LiteralPath (Join-Path $carpetaPruebas 'unidades.csv') -Destination $carpeta -Force
            if ($escenario -eq 'cargados') {
                foreach ($nombre in @('mantenimiento.csv','historial_mantenimiento.csv')) {
                    Copy-Item -LiteralPath (Join-Path $carpetaPruebas "despues/$nombre") -Destination $carpeta -Force
                }
            }
            $archivosAntes = Estado-Archivos $carpeta
            $memoriaAntes = Ejecutar-Menu $carpetaRelativa @('3','4','0')
            Comprobar-MenuPrincipal $memoriaAntes
            $respuestas = @($caso.Respuestas)
            $respuestas[-1] = $control
            $salida = Ejecutar-Menu $carpetaRelativa ($respuestas + @('3','4','0'))
            Comprobar-MensajesASCII $salida
            Comprobar-Preguntas $salida $caso.Campos
            $posicion = $salida.IndexOf($cancelacion)
            $posicionAviso = $salida.IndexOf($aviso)
            $primeraPregunta = $caso.Campos[0]
            if ($posicion -lt 0 -or $salida.LastIndexOf($cancelacion) -ne $posicion -or
                $posicionAviso -lt 0 -or $posicionAviso -gt $salida.IndexOf($primeraPregunta) -or
                $salida.Contains('Kilometraje guardado') -or $salida.Contains('Mantenimiento registrado:') -or
                $salida.Contains('No se registro la operacion')) { throw "Cancelacion incorrecta: $escenario / $($caso.Nombre)" }
            $memoriaDespues = $salida.Substring($posicion + $cancelacion.Length)
            if ($memoriaAntes.Trim() -cne $memoriaDespues.Trim()) { throw "Cambio de memoria o retorno incorrecto: $($caso.Nombre)" }
            if ($archivosAntes -cne (Estado-Archivos $carpeta)) { throw "Se escribieron archivos al cancelar: $($caso.Nombre)" }
            $comprobaciones++
            Write-Output "OK: $control $escenario / $($caso.Nombre): textos, memoria y archivos intactos."
        }
    }
}

# Cero sigue siendo un kilometraje: se registra la unidad y luego su servicio a los cero km.
$carpetaCeroRelativa = "$carpetaEjecucion/cero"
$carpetaCero = Join-Path $carpetaCpp $carpetaCeroRelativa
New-Item -ItemType Directory -Path $carpetaCero -Force | Out-Null
Copy-Item -LiteralPath (Join-Path $carpetaPruebas 'unidades.csv') -Destination $carpetaCero -Force
$sinDatos = Ejecutar-Menu $carpetaCeroRelativa @('3','4','0')
Comprobar-MensajesASCII $sinDatos
Comprobar-MenuPrincipal $sinDatos
if (!$sinDatos.Contains('No hay kilometrajes registrados.') -or
    !$sinDatos.Contains('No hay mantenimientos en el historial.')) { throw 'No se explico la ausencia de datos.' }
$comprobaciones++
Write-Output 'OK: menu en lineas separadas y mensajes para registros e historial vacios.'
$descripcionUsuario = 'Revisión de piñón, aceite y filtro'
$salidaCero = Ejecutar-Menu $carpetaCeroRelativa @('1','U4','0','0','5000','2','S0','U4','2026-11-13','0',$descripcionUsuario,'3','4','0')
Comprobar-MensajesASCII $salidaCero @($descripcionUsuario)
Comprobar-Preguntas $salidaCero $campos
if ([regex]::Matches($salidaCero,'Kilometraje guardado para el camion U4\.').Count -ne 1 -or
    [regex]::Matches($salidaCero,'Mantenimiento registrado: servicio S0 para el camion U4\.').Count -ne 1 -or
    $salidaCero.Contains($cancelacion) -or $salidaCero.Contains('No se registro la operacion') -or
    $salidaCero -notmatch 'Codigo del camion: U4\r?\nKilometraje actual: 0 km\r?\nKilometraje del ultimo mantenimiento: 0 km\r?\nIntervalo entre mantenimientos: 5000 km' -or
    $salidaCero -notmatch 'Codigo del servicio: S0\r?\nCodigo del camion: U4\r?\nFecha del mantenimiento \(ano-mes-dia\): 2026-11-13\r?\nKilometraje al realizar el mantenimiento: 0 km' -or
    !$salidaCero.Contains("Descripcion: $descripcionUsuario")) { throw 'El cero no se conservo como kilometraje valido o falta el detalle del guardado.' }
$comprobaciones++
Write-Output 'OK: cero valido en kilometraje actual, ultimo mantenimiento y servicio.'
$estadoCero = Estado-Archivos $carpetaCero
$salidaSalir = Ejecutar-Menu $carpetaCeroRelativa @('0')
if ($salidaSalir.Contains($aviso) -or $estadoCero -cne (Estado-Archivos $carpetaCero)) { throw 'Salir con cero cambio archivos o inicio una operacion.' }
$comprobaciones++
Write-Output 'OK: cero sale desde el menu principal sin escribir archivos.'
$csvUsuario = [IO.File]::ReadAllText((Join-Path $carpetaCero 'historial_mantenimiento.csv'),[Text.Encoding]::UTF8)
$recargaUsuario = Ejecutar-Menu $carpetaCeroRelativa @('4','0')
Comprobar-MensajesASCII $recargaUsuario @($descripcionUsuario)
if (!$csvUsuario.Contains($descripcionUsuario) -or !$recargaUsuario.Contains("Descripcion: $descripcionUsuario") -or
    $estadoCero -cne (Estado-Archivos $carpetaCero)) { throw 'Se cambiaron caracteres del dato ingresado o del CSV al recargar.' }
$comprobaciones++
Write-Output 'OK: descripcion con tildes y letra enie intacta en memoria, CSV y recarga.'

# Un dato rechazado debe explicar el problema y conservar registros y archivos.
$carpetaErroresRelativa = "$carpetaEjecucion/mensajes"
$carpetaErrores = Join-Path $carpetaCpp $carpetaErroresRelativa
New-Item -ItemType Directory -Path $carpetaErrores -Force | Out-Null
Copy-Item -LiteralPath (Join-Path $carpetaPruebas 'unidades.csv') -Destination $carpetaErrores -Force
foreach ($nombre in @('mantenimiento.csv','historial_mantenimiento.csv')) {
    Copy-Item -LiteralPath (Join-Path $carpetaPruebas "despues/$nombre") -Destination $carpetaErrores -Force
}
$archivosErrores = Estado-Archivos $carpetaErrores
$memoriaErrores = Ejecutar-Menu $carpetaErroresRelativa @('3','4','0')
$rechazos = @(
    @{ Nombre='kilometraje con texto'; Respuestas=@('1','U2','abc'); Motivo='escriba un numero mayor o igual que 0, sin la palabra km' }
    @{ Nombre='camion inexistente'; Respuestas=@('1','U9','10','0','5000'); Motivo='El codigo del camion no esta en el catalogo de unidades' }
    @{ Nombre='odometro menor al registrado'; Respuestas=@('1','U1','11000'); Motivo='El kilometraje actual no puede ser menor que el ya registrado' }
    @{ Nombre='ultimo mayor al actual'; Respuestas=@('1','U4','10','20','5000'); Motivo='el ultimo mantenimiento no puede superar el kilometraje actual' }
    @{ Nombre='intervalo cero'; Respuestas=@('1','U4','0','0','0'); Motivo='el intervalo debe ser mayor que 0 km' }
    @{ Nombre='codigo del servicio vacio'; Respuestas=@('2','','U2','2026-11-13','45200','Revisión'); Motivo='El codigo del servicio no puede estar vacio' }
    @{ Nombre='fecha con otro formato'; Respuestas=@('2','S2','U2','13/11/2026','45200','Revisión'); Motivo='La fecha debe existir en el calendario y escribirse como ano-mes-dia (AAAA-MM-DD)' }
    @{ Nombre='fecha imposible'; Respuestas=@('2','S2','U2','2026-02-30','45200','Revisión'); Motivo='La fecha debe existir en el calendario' }
    @{ Nombre='descripcion en blanco'; Respuestas=@('2','S2','U2','2026-11-13','45200',' '); Motivo='La descripcion debe explicar el mantenimiento en una sola linea; no puede quedar vacia' }
    @{ Nombre='camion sin kilometrajes'; Respuestas=@('2','S2','U4','2026-11-13','0','Revisión'); Motivo='El camion no tiene un registro de kilometraje' }
    @{ Nombre='codigo del servicio repetido'; Respuestas=@('2','S1','U2','2026-11-13','45200','Revisión'); Motivo='Ese codigo del servicio ya esta en el historial' }
    @{ Nombre='servicio supera kilometraje actual'; Respuestas=@('2','S2','U2','2026-11-13','45201','Revisión'); Motivo='El kilometraje del mantenimiento no puede ser menor que el del ultimo mantenimiento ni mayor que el kilometraje actual' }
    @{ Nombre='fecha anterior al historial'; Respuestas=@('2','S2','U2','2026-11-11','45200','Revisión'); Motivo='La fecha y el kilometraje no pueden ser anteriores a los de un mantenimiento ya registrado' }
    @{ Nombre='opcion de menu inexistente'; Respuestas=@('9'); Motivo='Opcion no reconocida. Escriba 1, 2, 3, 4 o 0 para salir.' }
)
foreach ($rechazo in $rechazos) {
    $salida = Ejecutar-Menu $carpetaErroresRelativa ($rechazo.Respuestas + @('3','4','0'))
    Comprobar-MensajesASCII $salida
    if (!$salida.Contains($rechazo.Motivo) -or $salida.Contains('Kilometraje guardado para el camion') -or
        $salida.Contains('Mantenimiento registrado: servicio')) { throw "Falta motivo concreto: $($rechazo.Nombre)" }
    if (!$salida.TrimEnd().EndsWith($memoriaErrores.TrimEnd()) -or
        $archivosErrores -cne (Estado-Archivos $carpetaErrores)) { throw "El rechazo altero los datos: $($rechazo.Nombre)" }
    $comprobaciones++
    Write-Output "OK: $($rechazo.Nombre): motivo concreto, memoria y archivos intactos."
}
Write-Output "TOTAL interfaz y cancelacion del menu: $comprobaciones/$comprobaciones comprobaciones aprobadas."
