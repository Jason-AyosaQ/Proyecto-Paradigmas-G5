-- Autor: Jason Ayosa
module CostosRuta (ResultadoCosto(..), ErrorRuta(..), costoRuta) where

import TiposRed

-- Indica si la ruta esta vacia o que tramo tiene un problema.
data ErrorRuta
    = RutaVacia
    | TramoCerrado CodigoPunto CodigoPunto
    | TramoInexistente CodigoPunto CodigoPunto
    deriving (Show, Eq)

-- Un resultado valido guarda primero kilometros y despues minutos.
data ResultadoCosto
    = CostoValido Double Double
    | CostoInvalido ErrorRuta
    deriving (Show, Eq)

-- Reune los tramos y suma su distancia y tiempo.
costoRuta :: [CodigoPunto] -> [Conexion] -> ResultadoCosto
costoRuta [] _ = CostoInvalido RutaVacia
costoRuta ruta conexiones =
    foldr (\tramo resto -> acumularTramo conexiones tramo resto)
        (CostoValido 0 0) (tramosConsecutivos ruta)

-- Forma un tramo con cada par de puntos seguidos.
tramosConsecutivos :: [CodigoPunto] -> [(CodigoPunto, CodigoPunto)]
tramosConsecutivos [] = []
tramosConsecutivos [_] = []
tramosConsecutivos (origen:destino:resto) =
    (origen, destino) : tramosConsecutivos (destino:resto)

-- Busca el tramo en ambos sentidos antes de revisar si esta cerrado.
acumularTramo :: [Conexion] -> (CodigoPunto, CodigoPunto)
              -> ResultadoCosto -> ResultadoCosto
acumularTramo conexiones (origen, destino) resto =
    case buscarConexion origen destino conexiones of
        Nothing -> CostoInvalido (TramoInexistente origen destino)
        Just conexion
            | estadoConexion conexion == Cerrada ->
                CostoInvalido (TramoCerrado origen destino)
            | otherwise ->
                case resto of
                    CostoValido kilometros minutos ->
                        CostoValido
                            (distanciaKm conexion + kilometros)
                            (tiempoMinutos conexion + minutos)
                    -- Si un tramo falla, devuelve el problema sin una suma parcial.
                    CostoInvalido problema -> CostoInvalido problema

-- Busca la primera conexion del tramo; si no existe, devuelve Nothing.
buscarConexion :: CodigoPunto -> CodigoPunto -> [Conexion] -> Maybe Conexion
buscarConexion _ _ [] = Nothing
buscarConexion origen destino (conexion:resto)
    | conecta origen destino conexion = Just conexion
    | otherwise = buscarConexion origen destino resto

-- Comprueba si los extremos coinciden, incluso al reves.
conecta :: CodigoPunto -> CodigoPunto -> Conexion -> Bool
conecta origen destino conexion =
    (origenConexion conexion == origen && destinoConexion conexion == destino)
    || (origenConexion conexion == destino && destinoConexion conexion == origen)
