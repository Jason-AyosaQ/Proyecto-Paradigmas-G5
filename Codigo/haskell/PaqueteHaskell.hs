module PaqueteHaskell (main) where

import qualified ProgramaGrupoEnlace as G
import System.Environment (getArgs)
import System.Exit (exitFailure)
import System.IO (hPutStrLn, stderr, hSetEncoding, utf8, stdin, stdout)

-- Abre el mismo menu del grupo o devuelve los campos que muestra la interfaz.
main :: IO ()
main = do
    hSetEncoding stdin utf8
    hSetEncoding stdout utf8
    hSetEncoding stderr utf8
    argumentos <- getArgs
    ejecutar argumentos

ejecutar :: [String] -> IO ()
ejecutar [] = G.main
ejecutar ["rutas", origen, destino, unidad] = do
    datos <- cargar
    mapM_ (mapM_ putStrLn)
        [["RUTA", G.formatearRuta ruta, G.formato2 km, show minutos,
          G.formato2 (G.costoEnSoles camion km)]
        | ruta <- G.rutasPosibles (G.dConexiones datos) origen destino
        , Right (km, minutos) <- [G.costoRuta (G.dConexiones datos) ruta]
        , camion <- G.dUnidades datos, G.uCodigo camion == unidad]
    putStrLn "FIN"
ejecutar ["combustible", texto] =
    case G.leerDecimal texto of
        Just distancia | distancia >= 0 -> do
            datos <- cargar
            mapM_ (mapM_ putStrLn)
                [["FUEL", G.cbUnidad registro, G.formato2 (G.autonomia registro),
                  G.formato2 (G.litrosNecesarios distancia registro),
                  G.formato2 (G.litrosFaltantes distancia registro),
                  if G.litrosFaltantes distancia registro > 0 then "Faltante" else "Suficiente"]
                | registro <- G.dCombustibles datos]
            putStrLn "FIN"
        _ -> rechazar
ejecutar ["reportes"] = do
    datos <- cargar
    mapM_ (mapM_ putStrLn)
        [["CARGA", unidad, G.mostrarNumero asignada, G.mostrarNumero entregada]
        | (unidad, asignada, entregada) <- G.cargaPorUnidad (G.dUnidades datos) (G.dPedidos datos)]
    mapM_ (mapM_ putStrLn)
        [["PENDIENTE", G.pCodigo pedido, G.pPrioridad pedido, G.mostrarNumero (G.pCarga pedido)]
        | pedido <- G.pendientesPorPrioridad (G.dPedidos datos)]
    let reciclados = G.reciclablesEntregados (G.dPedidos datos)
    mapM_ putStrLn ["RECICLAJE", G.mostrarNumero (G.sumarCargas reciclados),
        show (length reciclados), G.formato2 (G.valorizacionTotal reciclados), "FIN"]
ejecutar _ = rechazar

cargar :: IO G.Datos
cargar = G.buscarDirectorioData >>= G.cargarDatos

rechazar :: IO ()
rechazar = do
    hPutStrLn stderr "Consulta no valida. Use el menu o las pantallas del programa."
    exitFailure
