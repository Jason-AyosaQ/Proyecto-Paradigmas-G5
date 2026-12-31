# Ejecuta cada consulta y comprueba si su respuesta coincide con la esperada.
param([string]$Swipl = '')

$ErrorActionPreference = 'Stop'
. (Join-Path (Split-Path -Parent (Split-Path -Parent $PSScriptRoot)) 'herramientas.ps1')
$Swipl = Buscar-Herramienta 'swipl' $Swipl

$prologDirectory = Split-Path -Parent $PSScriptRoot
$cases = @(
    @{ Nombre = 'conectividad directa'; Consulta = 'alcanzable(p01,p02)'; Esperado = $true }
    @{ Nombre = 'conectividad indirecta'; Consulta = 'alcanzable(p01,p05)'; Esperado = $true }
    @{ Nombre = 'recorrido indirecto inverso'; Consulta = 'alcanzable(p05,p01)'; Esperado = $true }
    @{ Nombre = 'conexion directa inversa'; Consulta = 'alcanzable(p07,p06)'; Esperado = $true }
    @{ Nombre = 'enumeracion completa con ciclos'; Consulta = 'findall(D,alcanzable(p01,D),Ds),sort(Ds,[p01,p02,p03,p05])'; Esperado = $true }
    @{ Nombre = 'destino en otro componente'; Consulta = 'alcanzable(p01,p06)'; Esperado = $false }
    @{ Nombre = 'unico tramo hacia el destino cerrado'; Consulta = 'alcanzable(p03,p04)'; Esperado = $false }
    @{ Nombre = 'tramo cerrado en sentido inverso'; Consulta = 'alcanzable(p04,p03)'; Esperado = $false }
    @{ Nombre = 'sustituto excluye el tramo directo cerrado'; Consulta = 'conectado(p02,p05,_)'; Esperado = $false }
    @{ Nombre = 'camino alternativo habilitado'; Consulta = 'alcanzable(p02,p05)'; Esperado = $true }
    @{ Nombre = 'agotamiento de ciclos sin solucion'; Consulta = 'findall(ok,alcanzable(p01,p04),[])'; Esperado = $true }
    @{ Nombre = 'origen igual al destino'; Consulta = 'alcanzable(p04,p04)'; Esperado = $true }
    @{ Nombre = 'lista exacta y unica de inaccesibles'; Consulta = 'findall(P,pedidos_inaccesibles(P),[[d02,d05]])'; Esperado = $true }
    @{ Nombre = 'excluye pendiente accesible'; Consulta = 'pedidos_inaccesibles(P),member(d01,P)'; Esperado = $false }
    @{ Nombre = 'excluye accesible por camino alternativo'; Consulta = 'pedidos_inaccesibles(P),member(d03,P)'; Esperado = $false }
    @{ Nombre = 'excluye pedido asignado'; Consulta = 'pedidos_inaccesibles(P),member(d04,P)'; Esperado = $false }
    @{ Nombre = 'excluye pedido entregado'; Consulta = 'pedidos_inaccesibles(P),member(d06,P)'; Esperado = $false }
    @{ Nombre = 'excluye accesible en sentido inverso'; Consulta = 'pedidos_inaccesibles(P),member(d07,P)'; Esperado = $false }
    @{ Nombre = 'excluye pedido sin desplazamiento'; Consulta = 'pedidos_inaccesibles(P),member(d08,P)'; Esperado = $false }
)

foreach ($case in $cases) {
    # Obtener todas las respuestas comprueba que la busqueda termine.
    $resultPattern = if ($case.Esperado) { '[_|_]' } else { '[]' }
    $goal = 'findall(ok,(' + $case.Consulta + '),' + $resultPattern + ')'
    $startInfo = [Diagnostics.ProcessStartInfo]::new()
    $startInfo.FileName = $Swipl
    $startInfo.WorkingDirectory = $prologDirectory
    $startInfo.UseShellExecute = $false
    $startInfo.CreateNoWindow = $true
    $startInfo.RedirectStandardOutput = $true
    $startInfo.RedirectStandardError = $true
    foreach ($argument in @('-q', '-f', 'none', '-s', 'pruebas/hechos_prueba.pl',
                            '-s', 'pruebas/conectado_provisional.pl',
                            '-s', '4.3.3 y 4.3.6 - Alcanzabilidad y pedidos.pl', '-g', $goal, '-t', 'halt')) {
        $startInfo.ArgumentList.Add($argument)
    }
    $process = [Diagnostics.Process]::new()
    $process.StartInfo = $startInfo
    try {
        $null = $process.Start()
        $stdoutTask = $process.StandardOutput.ReadToEndAsync()
        $stderrTask = $process.StandardError.ReadToEndAsync()
        # Si la consulta tarda mas de diez segundos, la prueba falla.
        if (!$process.WaitForExit(10000)) {
            $process.Kill($true)
            $process.WaitForExit()
            throw ('Tiempo agotado: ' + $case.Nombre)
        }
        $stdout = $stdoutTask.GetAwaiter().GetResult()
        $stderr = $stderrTask.GetAwaiter().GetResult()
        if ($process.ExitCode -ne 0 -or $stderr.Trim()) {
            throw ('FALLO: ' + $case.Nombre + "`nConsulta: " + $case.Consulta +
                   "`nSalida: " + $stdout + "`nDiagnostico: " + $stderr)
        }
        $expectedText = $case.Esperado.ToString().ToLowerInvariant()
        Write-Output ('OK: ' + $case.Nombre + ' | esperado = obtenido = ' + $expectedText)
    } finally {
        $process.Dispose()
    }
}

Write-Output ('TOTAL: ' + $cases.Count + '/' + $cases.Count + ' comprobaciones aprobadas.')
