-- Autor: Jason Ayosa
module Rutas (rutas) where

import TiposRed
import Vecinos (vecinos)

-- Busca todas las rutas sin pasar dos veces por el mismo punto.
rutas :: CodigoPunto -> CodigoPunto -> [Conexion] -> [[CodigoPunto]]
rutas origen destino conexiones = buscarRutas origen destino conexiones []

buscarRutas :: CodigoPunto -> CodigoPunto -> [Conexion] -> [CodigoPunto]
            -> [[CodigoPunto]]
buscarRutas actual destino conexiones visitados
    -- Al llegar al destino, termina esa ruta.
    | actual == destino = [[actual]]
    | otherwise =
        [ actual : resto
        | siguiente <- vecinos actual conexiones
        -- Sigue solo por puntos que aun no aparecen en esta ruta.
        , noVisitado siguiente (actual : visitados)
        , resto <- buscarRutas siguiente destino conexiones (actual : visitados)
        ]

-- Devuelve True si el punto no aparece en la lista.
noVisitado :: CodigoPunto -> [CodigoPunto] -> Bool
noVisitado _ [] = True
noVisitado punto (visitado:resto)
    | punto == visitado = False
    | otherwise = noVisitado punto resto
