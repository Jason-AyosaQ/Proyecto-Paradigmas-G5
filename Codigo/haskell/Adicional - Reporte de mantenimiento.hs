-- Autor: Jason Ayosa
module Main (main) where

import Mantenimiento
import LecturaMantenimiento
import System.Environment (getArgs)
import System.Exit (exitFailure)

-- Solo la entrada y la salida usan IO; el reporte se calcula con funciones puras.
main :: IO ()
main = do
    argumentos <- getArgs
    case argumentos of
        [archivo] -> do
            contenido <- readFile archivo
            case leerMantenimientoCSV contenido of
                Nothing -> do
                    putStrLn "Archivo de mantenimiento invalido."
                    exitFailure
                Just registros -> do
                    let resultados = transformarRegistros registros
                    print resultados
                    print (seleccionarPendientes resultados)
                    print (resumirFlota resultados)
        _ -> do
            putStrLn "Uso: runghc -Wall -Werror -i. Adicional - Reporte de mantenimiento.hs archivo.csv"
            exitFailure
