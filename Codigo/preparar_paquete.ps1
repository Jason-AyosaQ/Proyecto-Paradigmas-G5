param([string]$Destino = '')
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'herramientas.ps1')
$raiz = Split-Path $PSScriptRoot
if (!$Destino) { $Destino = 'build/Programa_G5_' + (Get-Date -Format 'yyyyMMdd_HHmmss') + '.zip' }
$zipDestino = [IO.Path]::GetFullPath((Join-Path $raiz $Destino))
if (!$zipDestino.StartsWith($raiz + '\',[StringComparison]::OrdinalIgnoreCase)) { throw 'El paquete debe quedar dentro del proyecto.' }
if (Test-Path -LiteralPath $zipDestino) { throw 'Ese ZIP ya existe. Use otro nombre para conservarlo.' }
$trabajo = Join-Path $raiz ('build/pkg_' + [guid]::NewGuid().ToString('N').Substring(0,6))
$paquete = Join-Path $trabajo 'Proyecto Paradigmas G5'
$null = New-Item -ItemType Directory -Force -Path $paquete
$clang = Buscar-Herramienta 'clang++'
$ghc = Buscar-Herramienta 'ghc'
$swipl = Buscar-Herramienta 'swipl'
$objdump = Join-Path (Split-Path $clang) 'llvm-objdump.exe'
$ubicacion = Get-Location
$rutaAnterior = $env:PATH
try {
    # La compilación usa las fuentes del repositorio y los siete datos de ejemplo.
    foreach ($archivo in Get-ChildItem -LiteralPath $PSScriptRoot -Recurse -File) {
        $relativa = $archivo.FullName.Substring($PSScriptRoot.Length+1)
        if ($relativa -match '(^|\\)(build|pruebas)(\\|$)' -or $archivo.Extension -notin '.cpp','.h','.hs','.pl','.rc','.manifest','.ico') { continue }
        if ($archivo.Name -in 'Main.hs','PruebasMantenimiento.hs','PruebasDecimalesMantenimiento.hs') { continue }
        $salida = Join-Path $paquete ('Codigo/' + $relativa)
        $null = New-Item -ItemType Directory -Force -Path (Split-Path $salida)
        Copy-Item -LiteralPath $archivo.FullName -Destination $salida
    }
    $csv = Join-Path $paquete 'CSVs del grupo'
    $null = New-Item -ItemType Directory -Force -Path $csv
    foreach ($nombre in @('puntos','conexiones','unidades','pedidos','mantenimiento','historial_mantenimiento','combustible')) {
        Copy-Item -LiteralPath (Join-Path $raiz "CSVs del grupo/$nombre.csv") -Destination $csv
    }
    foreach ($nombre in @('Iniciar.cmd','LEEME_PRIMERO.md')) {
        Copy-Item -LiteralPath (Join-Path $raiz $nombre) -Destination $paquete
    }
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'AUTORES.md') -Destination $paquete

    $env:PATH = (Split-Path $clang) + ';' + $rutaAnterior
    & (Join-Path $PSScriptRoot 'interfaz.ps1') -SoloCompilar -Compilador $clang
    $salidaCpp = Join-Path $paquete 'Codigo/cpp/build'
    $null = New-Item -ItemType Directory -Force -Path $salidaCpp
    foreach ($nombre in @('ProgramaG5.exe','programa_grupo.exe','interfaz.res')) {
        Copy-Item -LiteralPath (Join-Path $PSScriptRoot ('cpp/build/'+$nombre)) -Destination $salidaCpp
    }
    Set-Location $paquete

    # La copia de compilacion permite enlazar los calculos sin cambiar el modulo recibido.
    $hs = Join-Path $paquete 'Codigo/haskell'
    $fuentes = Join-Path $trabajo 'fuentes_haskell'
    $null = New-Item -ItemType Directory -Force -Path $fuentes,(Join-Path $hs 'build')
    $texto = [IO.File]::ReadAllText((Join-Path $hs '4.2.1-4.2.2, 4.2.6-4.2.7 y Adicionales - Analisis del grupo.hs'))
    if ([regex]::Matches($texto,[regex]::Escape('module Main (main) where')).Count -ne 1) { throw 'Revise la cabecera del programa Haskell.' }
    [IO.File]::WriteAllText((Join-Path $fuentes 'ProgramaGrupoEnlace.hs'),$texto.Replace('module Main (main) where','module ProgramaGrupoEnlace where'),[Text.UTF8Encoding]::new($false))
    # Las rutas relativas evitan incluir la carpeta personal en los mensajes de GHC.
    Set-Location $hs
    $enlace = [IO.Path]::GetRelativePath($hs,$fuentes)
    & $ghc --make @(Fuentes-Haskell -Carpeta '.') -O0 -Wall -Werror -static -optl-static -fno-gen-manifest -fno-embed-manifest '-i.' ('-i'+$enlace) -outputdir $enlace -main-is PaqueteHaskell.main 'PaqueteHaskell.hs' -o 'build/programa_haskell.exe'
    Set-Location $paquete
    if ($LASTEXITCODE -ne 0) { throw 'No compilo Haskell para el paquete.' }

    # Los dos accesos visibles preparan el mismo programa interno y sus rutas.
    $arranque = Join-Path $paquete 'Codigo/cpp/arranque_paquete.cpp'
    $recurso = Join-Path $paquete 'Codigo/cpp/build/interfaz.res'
    & $clang -std=c++17 -Wall -Wextra -Wpedantic -Werror -static -municode -mwindows $arranque $recurso -luser32 -o (Join-Path $paquete 'ProgramaG5.exe')
    if ($LASTEXITCODE -ne 0) { throw 'No compilo el acceso a la interfaz.' }
    & $clang -std=c++17 -Wall -Wextra -Wpedantic -Werror -static -municode -DARRANQUE_CONSOLA $arranque $recurso -luser32 -o (Join-Path $paquete 'ConsolaG5.exe')
    if ($LASTEXITCODE -ne 0) { throw 'No compilo el acceso a la consola.' }

    # Conserva el interprete y las bibliotecas necesarias para las consultas del grupo.
    $swiOrigen = Split-Path (Split-Path $swipl)
    $swi = Join-Path $paquete 'Herramientas/SWI-Prolog'
    $null = New-Item -ItemType Directory -Force -Path (Join-Path $swi 'bin')
    foreach ($nombre in @('boot','library')) { Copy-Item -LiteralPath (Join-Path $swiOrigen $nombre) -Destination $swi -Recurse }
    foreach ($nombre in @('boot.prc','LICENSE','ABI','swipl.home')) { Copy-Item -LiteralPath (Join-Path $swiOrigen $nombre) -Destination $swi }
    Copy-Item -LiteralPath (Join-Path $swiOrigen 'bin/swipl.home') -Destination (Join-Path $swi 'bin')
    $pendientes = [Collections.Generic.Queue[string]]::new()
    foreach ($nombre in @('swipl.exe','readutil.dll','libedit4pl.dll','files.dll','process.dll','memfile.dll','prolog_stream.dll','streaminfo.dll','time.dll','plregtry.dll')) { $pendientes.Enqueue($nombre) }
    $copiados = @{}
    while ($pendientes.Count) {
        $nombre = $pendientes.Dequeue()
        if ($copiados.ContainsKey($nombre)) { continue }
        $origen = Join-Path (Split-Path $swipl) $nombre
        if (!(Test-Path -LiteralPath $origen)) { throw "Falta un componente Prolog: $nombre" }
        Copy-Item -LiteralPath $origen -Destination (Join-Path $swi 'bin')
        $copiados[$nombre] = $true
        foreach ($linea in (& $objdump -p $origen)) {
            if ($linea -match 'DLL Name:\s*(\S+)') {
                $dependencia = $Matches[1]
                if (Test-Path -LiteralPath (Join-Path (Split-Path $swipl) $dependencia)) { $pendientes.Enqueue($dependencia) }
            }
        }
    }

    $licencias = Join-Path $paquete 'Licencias'
    $null = New-Item -ItemType Directory -Force -Path $licencias
    Copy-Item -LiteralPath (Join-Path $swiOrigen 'LICENSE') -Destination (Join-Path $licencias 'SWI-Prolog.txt')
    $libdir = (& $ghc --print-libdir).Trim()
    $doc = Join-Path $libdir 'doc'
    foreach ($archivo in Get-ChildItem -LiteralPath $doc -Recurse -File -Filter 'LICENSE') {
        $nombre = (Split-Path (Split-Path $archivo.FullName) -Leaf) + '.txt'
        Copy-Item -LiteralPath $archivo.FullName -Destination (Join-Path $licencias $nombre)
    }
    $avisos = Join-Path (Split-Path (Split-Path $clang)) 'share/licenses'
    foreach ($nombre in @('llvm','crt','headers','libwinpthread','zlib')) { Copy-Item -LiteralPath (Join-Path $avisos $nombre) -Destination $licencias -Recurse }
    if (Test-Path -LiteralPath (Join-Path $raiz 'Codigo/licencias')) { Copy-Item -Path (Join-Path $raiz 'Codigo/licencias/*') -Destination $licencias }

    # El ZIP solo contiene fuentes, datos y los ejecutables necesarios.
    $null = New-Item -ItemType Directory -Force -Path (Split-Path $zipDestino)
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $zip = [IO.Compression.ZipFile]::Open($zipDestino,[IO.Compression.ZipArchiveMode]::Create)
    try {
        foreach ($archivo in Get-ChildItem -LiteralPath $paquete -Recurse -File) {
            $relativa = $archivo.FullName.Substring($paquete.Length+1).Replace('\','/')
            if ($relativa -match '(^|/)build(/|$)' -and $relativa -notin @('Codigo/cpp/build/ProgramaG5.exe','Codigo/cpp/build/programa_grupo.exe','Codigo/haskell/build/programa_haskell.exe')) { continue }
            $null = [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip,$archivo.FullName,$relativa,[IO.Compression.CompressionLevel]::Optimal)
        }
    } finally { $zip.Dispose() }
    Write-Output "PAQUETE=$paquete"
    Write-Output "ZIP=$zipDestino"
    Write-Output ('TAMANO_MB='+[Math]::Round((Get-Item -LiteralPath $zipDestino).Length/1MB,2))
} finally {
    Set-Location $ubicacion
    $env:PATH = $rutaAnterior
}
