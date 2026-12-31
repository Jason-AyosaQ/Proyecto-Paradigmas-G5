-- Autor: Jason Ayosa
module Vecinos (vecinos) where

import TiposRed

-- Devuelve los puntos unidos por tramos habilitados, en los dos sentidos.
-- Cada tramo debe aparecer una sola vez en la lista.
vecinos :: CodigoPunto -> [Conexion] -> [CodigoPunto]
vecinos punto conexiones =
    map
        (\conexion ->
            if origenConexion conexion == punto
            then destinoConexion conexion
            else origenConexion conexion)
        (filter
            (\conexion ->
                estadoConexion conexion == Habilitada &&
                (origenConexion conexion == punto ||
                 destinoConexion conexion == punto))
            conexiones)
