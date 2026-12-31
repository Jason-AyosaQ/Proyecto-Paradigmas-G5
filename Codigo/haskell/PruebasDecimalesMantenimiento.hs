module Main (main) where

import Mantenimiento
import LecturaMantenimiento
import System.Environment (getArgs)
import System.Exit (exitFailure)

comprobar :: String -> Bool -> IO ()
comprobar nombre condicion =
    if condicion then putStrLn ("OK: " ++ nombre)
    else do
        putStrLn ("FALLO: " ++ nombre)
        exitFailure

-- El cero debe ser exacto; las diferencias reales conservan su signo y magnitud.
coincide :: Double -> Double -> Bool
coincide esperado obtenido
    | esperado == 0 = obtenido == 0
    | otherwise = obtenido >= esperado - 0.0000000001 && obtenido <= esperado + 0.0000000001

probarCaso :: String -> (String, Bool, Double, Double) -> IO ()
probarCaso carpeta (nombre, pendiente, restantes, excedidos) = do
    texto <- readFile (carpeta ++ "/" ++ nombre ++ "/mantenimiento.csv")
    case leerMantenimientoCSV texto of
        Just registros -> case transformarRegistros registros of
            [resultado@(ResultadoMantenimiento "U01" _ r e p)] -> do
                comprobar (nombre ++ ": clasificacion desde CSV C++") (p == pendiente)
                comprobar (nombre ++ ": restantes y excedidos") (coincide restantes r && coincide excedidos e)
                comprobar (nombre ++ ": pendientes exactos")
                    (seleccionarPendientes [resultado] == if pendiente then [resultado] else [])
                comprobar (nombre ++ ": resumen de flota")
                    (resumirFlota [resultado] == if pendiente then ResumenFlota 1 1 0 0 else ResumenFlota 1 0 1 0)
            _ -> comprobar (nombre ++ ": resultado inesperado") False
        Nothing -> comprobar (nombre ++ ": CSV rechazado") False

main :: IO ()
main = do
    argumentos <- getArgs
    case argumentos of
        [carpeta] -> do
            let casos = [("exacto", True, 0, 0), ("antes", False, 0.0001, 0),
                         ("despues", True, 0, 0.0001), ("corto", True, 0, 0),
                         ("exceso_redondeo", True, 0, 0), ("odometro_grande", True, 0, 0),
                         ("sin_recorrido", False, 0.000000000001, 0), ("intervalo_pequeno", True, 0, 0),
                         ("antes_cercano", False, 0.00000001, 0), ("despues_cercano", True, 0, 0.00000001),
                         ("legado", True, 0, 0), ("anexo", True, 0, 200), ("servicio", False, 5000.2, 0)]
            mapM_ (probarCaso carpeta) casos
            putStrLn ("Decimales Haskell: " ++ show (4 * length casos) ++ " comprobaciones aprobadas.")
        _ -> comprobar "indique la carpeta de pruebas C++" False
