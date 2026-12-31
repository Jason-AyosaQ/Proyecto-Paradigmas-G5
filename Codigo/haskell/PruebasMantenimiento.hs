module Main (main) where

import Mantenimiento
import LecturaMantenimiento
import System.Environment (getArgs)
import System.Exit (exitFailure)

comprobar :: String -> Bool -> IO ()
comprobar caso condicion =
    if condicion then putStrLn ("OK: " ++ caso)
    else do
        putStrLn ("FALLO: " ++ caso)
        exitFailure

-- Los valores esperados se escriben completos, sin recalcularlos con las funciones probadas.
main :: IO ()
main = do
    argumentos <- getArgs
    case argumentos of
        [carpeta] -> probar carpeta
        _ -> do
            putStrLn "Indique la carpeta con los CSV de pruebas C++."
            exitFailure

probar :: String -> IO ()
probar carpeta = do
    let registros = [RegistroMantenimiento "U1" 12000 10000 5000,
                     RegistroMantenimiento "U2" 45200 40000 5000,
                     RegistroMantenimiento "U3" 68000 60000 5000]
    let esperados = [ResultadoMantenimiento "U1" 2000 3000 0 False,
                     ResultadoMantenimiento "U2" 5200 0 200 True,
                     ResultadoMantenimiento "U3" 8000 0 3000 True]
    let resultados = transformarRegistros registros
    comprobar "anexo: resultados exactos" (resultados == esperados)
    comprobar "anexo: pendientes exactos" (seleccionarPendientes resultados ==
        [ResultadoMantenimiento "U2" 5200 0 200 True, ResultadoMantenimiento "U3" 8000 0 3000 True])
    comprobar "anexo: resumen 3/2/1" (resumirFlota resultados == ResumenFlota 3 2 1 0)
    comprobar "intervalo exacto pendiente con cero excedidos"
        (transformarRegistros [RegistroMantenimiento "U4" 5000 0 5000] ==
         [ResultadoMantenimiento "U4" 5000 0 0 True])
    comprobar "justo antes del intervalo al dia"
        (transformarRegistros [RegistroMantenimiento "U4" 4999 0 5000] ==
         [ResultadoMantenimiento "U4" 4999 1 0 False])
    comprobar "decimales" (transformarRegistros [RegistroMantenimiento "U4" 5000.5 0 5000] ==
        [ResultadoMantenimiento "U4" 5000.5 0 0.5 True])
    let invalidosPrueba = [RegistroMantenimiento "negativo" (-1) 0 5000,
                          RegistroMantenimiento "orden" 10 20 5000,
                          RegistroMantenimiento "cero" 10 0 0,
                          RegistroMantenimiento "intervalo" 10 0 (-1),
                          RegistroMantenimiento "ultimo" 10 (-1) 5000,
                          RegistroMantenimiento "" 10 0 5000,
                          RegistroMantenimiento "nan" (0/0) 0 5000,
                          RegistroMantenimiento "infinito" (1/0) 0 5000]
    comprobar "datos invalidos identificados" (transformarRegistros invalidosPrueba ==
        [RegistroInvalido "negativo", RegistroInvalido "orden", RegistroInvalido "cero",
         RegistroInvalido "intervalo", RegistroInvalido "ultimo", RegistroInvalido "",
         RegistroInvalido "nan", RegistroInvalido "infinito"])
    comprobar "invalidos excluidos de pendientes" (seleccionarPendientes (transformarRegistros invalidosPrueba) == [])
    comprobar "resumen distingue los invalidos" (resumirFlota (resultados ++ transformarRegistros invalidosPrueba) == ResumenFlota 3 2 1 8)
    comprobar "flota vacia" (resumirFlota (transformarRegistros []) == ResumenFlota 0 0 0 0)
    let cabecera = "unidad,km_actual,km_ultimo_mantenimiento,intervalo_km\n"
    comprobar "CSV cabecera incorrecta" (leerMantenimientoCSV "codigo,km\nU1,10\n" == Nothing)
    comprobar "CSV numero invalido" (leerMantenimientoCSV (cabecera ++ "U1,abc,0,5000\n") == Nothing)
    comprobar "CSV unidad repetida" (leerMantenimientoCSV (cabecera ++ "U1,10,0,5000\nU1,20,0,5000\n") == Nothing)
    comprobar "CSV no devuelve resultado parcial" (leerMantenimientoCSV (cabecera ++ "U1,10,0,5000\nU2,10,20,5000\n") == Nothing)
    comprobar "CSV acepta CRLF" (leerMantenimientoCSV "unidad,km_actual,km_ultimo_mantenimiento,intervalo_km\r\nU1,10,0,5000\r\n" == Just [RegistroMantenimiento "U1" 10 0 5000])
    comprobar "CSV sin registros" (leerMantenimientoCSV cabecera == Just [])
    comprobar "CSV intervalo cero rechazado" (leerMantenimientoCSV (cabecera ++ "U1,10,0,0\n") == Nothing)
    comprobar "CSV campos sobrantes" (leerMantenimientoCSV (cabecera ++ "U1,10,0,5000,extra\n") == Nothing)
    antes <- readFile (carpeta ++ "/antes/mantenimiento.csv")
    comprobar "CSV real guardado por C++ coincide con anexo" (leerMantenimientoCSV antes == Just registros)
    despues <- readFile (carpeta ++ "/despues/mantenimiento.csv")
    case leerMantenimientoCSV despues of
        Nothing -> comprobar "recarga tras servicio" False
        Just cargados -> do
            let nuevos = transformarRegistros cargados
            comprobar "U2 tras servicio tiene 5000 restantes" (nuevos ==
                [ResultadoMantenimiento "U1" 2000 3000 0 False,
                 ResultadoMantenimiento "U2" 0 5000 0 False,
                 ResultadoMantenimiento "U3" 8000 0 3000 True])
            comprobar "resumen tras servicio 3/1/2" (resumirFlota nuevos == ResumenFlota 3 1 2 0)
            comprobar "solo U3 sigue pendiente" (seleccionarPendientes nuevos == [ResultadoMantenimiento "U3" 8000 0 3000 True])
    limite <- readFile (carpeta ++ "/limite/mantenimiento.csv")
    case leerMantenimientoCSV limite of
        Nothing -> comprobar "recarga intervalo exacto" False
        Just cargados -> comprobar "CSV de intervalo exacto incluye U4 pendiente"
            (seleccionarPendientes (transformarRegistros cargados) ==
             [ResultadoMantenimiento "U3" 8000 0 3000 True, ResultadoMantenimiento "U4" 5000 0 0 True])
    menu <- readFile (carpeta ++ "/menu/mantenimiento.csv")
    comprobar "CSV guardado desde el menu tras servicio" (leerMantenimientoCSV menu == Just
        [RegistroMantenimiento "U1" 12000 10000 5000, RegistroMantenimiento "U2" 45200 45200 5000,
         RegistroMantenimiento "U3" 68000 60000 5000])
    putStrLn "TOTAL: 24/24 comprobaciones aprobadas."
