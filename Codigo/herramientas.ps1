# Busca las herramientas instaladas sin guardar sus rutas en el proyecto.
function Buscar-Herramienta([string]$Nombre, [string]$Ruta = '') {
    if ($Ruta) {
        $comando = Get-Command $Ruta -CommandType Application -ErrorAction SilentlyContinue
        if ($comando) { return $comando.Source }
        if (Test-Path -LiteralPath $Ruta -PathType Leaf) { return (Resolve-Path -LiteralPath $Ruta).Path }
        throw "No se encontro la herramienta indicada: $Ruta"
    }
    $comando = Get-Command $Nombre -CommandType Application -ErrorAction SilentlyContinue
    if ($comando) { return $comando.Source }
    $rutas = @([Environment]::GetEnvironmentVariable('PATH','User'),
               [Environment]::GetEnvironmentVariable('PATH','Machine')) -join ';'
    foreach ($carpeta in ($rutas -split ';')) {
        if ($carpeta) {
            $candidato = Join-Path $carpeta ($Nombre + '.exe')
            if (Test-Path -LiteralPath $candidato -PathType Leaf) { return (Resolve-Path -LiteralPath $candidato).Path }
        }
    }
    # GHC para Windows incluye el Clang usado por este proyecto.
    if ($Nombre -eq 'clang++') {
        $ghc = Buscar-Herramienta 'ghc'
        $bibliotecas = & $ghc --print-libdir
        if ($LASTEXITCODE -eq 0) {
            $candidato = Join-Path (Split-Path -Parent $bibliotecas.Trim()) 'mingw/bin/clang++.exe'
            if (Test-Path -LiteralPath $candidato -PathType Leaf) { return (Resolve-Path -LiteralPath $candidato).Path }
        }
    }
    if ($Nombre -eq 'swipl' -and $env:ProgramFiles) {
        $candidato = Join-Path $env:ProgramFiles 'swipl/bin/swipl.exe'
        if (Test-Path -LiteralPath $candidato -PathType Leaf) { return (Resolve-Path -LiteralPath $candidato).Path }
    }
    throw "No se encontro $Nombre. Agregue la herramienta instalada al PATH o indique su ruta."
}

# Indica las fuentes numeradas sin cambiar los nombres de sus modulos.
function Fuentes-Haskell([switch]$Runghc, [string]$Carpeta = (Join-Path $PSScriptRoot 'haskell')) {
    foreach ($nombre in @('4.2.2 - Tipos de red.hs', '4.2.3 - Vecinos.hs',
                           '4.2.4 - Rutas.hs', '4.2.5 - Costo de ruta.hs',
                           'Adicional - Mantenimiento.hs', 'Adicional - Lectura de mantenimiento.hs')) {
        $ruta = Join-Path $Carpeta $nombre
        if ($Runghc) { '--ghc-arg=' + $ruta } else { $ruta }
    }
}
