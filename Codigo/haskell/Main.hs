module Main where

import CostosRuta
import Rutas
import TiposRed
import Vecinos

-- Estos tramos permiten probar vecinos, rutas y costos.
-- El tramo P3-P1 permite comprobar el recorrido al reves.
conexionesPrueba :: [Conexion]
conexionesPrueba =
    [ Conexion "P1" "P2" 2.5 10 Habilitada
    , Conexion "P3" "P1" 1.5 6 Habilitada
    , Conexion "P1" "P4" 3.0 12 Cerrada
    , Conexion "P2" "P5" 2.0 8 Habilitada
    ]

-- Esta red tiene dos rutas entre P1 y P4.
conexionesRutas :: [Conexion]
conexionesRutas =
    [ Conexion "P1" "P2" 1.0 1 Habilitada
    , Conexion "P1" "P3" 1.0 1 Habilitada
    , Conexion "P2" "P4" 1.0 1 Habilitada
    , Conexion "P3" "P4" 1.0 1 Habilitada
    ]

-- El tramo P2-P3 crea ciclos y permite encontrar otras rutas.
conexionesConCiclo :: [Conexion]
conexionesConCiclo = conexionesRutas ++
    [Conexion "P2" "P3" 1.0 1 Habilitada]

-- Al cerrar dos tramos, solo queda la ruta P1-P3-P4.
conexionesConCierre :: [Conexion]
conexionesConCierre =
    [ Conexion "P1" "P2" 1.0 1 Habilitada
    , Conexion "P2" "P4" 1.0 1 Cerrada
    , Conexion "P1" "P3" 1.0 1 Habilitada
    , Conexion "P3" "P4" 1.0 1 Habilitada
    , Conexion "P1" "P4" 1.0 1 Cerrada
    ]

-- Cada prueba compara el resultado completo y muestra los valores si falla.
verificar :: String -> [CodigoPunto] -> [CodigoPunto] -> IO ()
verificar caso esperado obtenido =
    if esperado == obtenido
    then putStrLn ("OK: " ++ caso)
    else do
        putStrLn "Esperado:"
        print esperado
        putStrLn "Obtenido:"
        print obtenido
        fallar caso

verificarRutas :: String -> [[CodigoPunto]] -> [[CodigoPunto]] -> IO ()
verificarRutas caso esperado obtenido =
    if esperado == obtenido
    then putStrLn ("OK: " ++ caso)
    else do
        putStrLn "Esperado:"
        print esperado
        putStrLn "Obtenido:"
        print obtenido
        fallar caso

verificarCostos :: String -> ResultadoCosto -> ResultadoCosto -> IO ()
verificarCostos caso esperado obtenido =
    if esperado == obtenido
    then putStrLn ("OK: " ++ caso)
    else do
        putStrLn "Esperado:"
        print esperado
        putStrLn "Obtenido:"
        print obtenido
        fallar caso

-- Detiene las pruebas cuando un resultado no coincide.
fallar :: String -> IO ()
fallar caso = error ("FALLO: " ++ caso)

-- Ejecuta las comprobaciones de vecinos, rutas y costos.
main :: IO ()
main = do
    putStrLn "Vecinos de P1 (esperado: P2 y P3):"
    print (vecinos "P1" conexionesPrueba)
    verificar "origen, destino y exclusion de tramos cerrados"
        ["P2", "P3"] (vecinos "P1" conexionesPrueba)
    verificar "doble sentido desde P2 y exclusion de tramos ajenos"
        ["P1", "P5"] (vecinos "P2" conexionesPrueba)
    verificar "doble sentido desde P3"
        ["P1"] (vecinos "P3" conexionesPrueba)
    verificar "punto con solo una conexion cerrada"
        [] (vecinos "P4" conexionesPrueba)
    verificar "punto que no aparece en la red"
        [] (vecinos "P9" conexionesPrueba)
    verificar "red vacia"
        [] (vecinos "P1" [])
    verificar "cerrar la conexion elimina al vecino"
        [] (vecinos "P1" [Conexion "P1" "P2" 2.5 10 Cerrada])

    verificarRutas "rutas: varias rutas exactas entre P1 y P4"
        [["P1", "P2", "P4"], ["P1", "P3", "P4"]]
        (rutas "P1" "P4" conexionesRutas)
    verificarRutas "rutas: red con ciclos sin repetir puntos"
        [ ["P1", "P2", "P4"]
        , ["P1", "P2", "P3", "P4"]
        , ["P1", "P3", "P4"]
        , ["P1", "P3", "P2", "P4"]
        ]
        (rutas "P1" "P4" conexionesConCiclo)
    verificarRutas "rutas: conexiones cerradas excluidas"
        [["P1", "P3", "P4"]]
        (rutas "P1" "P4" conexionesConCierre)
    verificarRutas "rutas: destino existente pero inaccesible"
        []
        (rutas "P1" "P6" (conexionesRutas ++
            [Conexion "P5" "P6" 1.0 1 Habilitada]))
    verificarRutas "rutas: recorrido en sentido inverso"
        [["P4", "P2", "P1"], ["P4", "P3", "P1"]]
        (rutas "P4" "P1" conexionesRutas)
    verificarRutas "rutas: origen igual al destino"
        [["P1"]]
        (rutas "P1" "P1" conexionesConCiclo)

    verificarCostos "costos: dos tramos suman 4.5 km y 18 min"
        (CostoValido 4.5 18)
        (costoRuta ["P1", "P2", "P5"] conexionesPrueba)
    verificarCostos "costos: misma ruta en sentido inverso"
        (CostoValido 4.5 18)
        (costoRuta ["P5", "P2", "P1"] conexionesPrueba)
    verificarCostos "costos: tramo cerrado invalida toda la ruta"
        (CostoInvalido (TramoCerrado "P1" "P4"))
        (costoRuta ["P5", "P2", "P1", "P4"] conexionesPrueba)
    verificarCostos "costos: tramo inexistente invalida toda la ruta"
        (CostoInvalido (TramoInexistente "P2" "P9"))
        (costoRuta ["P1", "P2", "P9"] conexionesPrueba)
    verificarCostos "costos: un solo punto tiene costo cero"
        (CostoValido 0 0)
        (costoRuta ["P1"] conexionesPrueba)
    verificarCostos "costos: ruta vacia invalida"
        (CostoInvalido RutaVacia)
        (costoRuta [] conexionesPrueba)
