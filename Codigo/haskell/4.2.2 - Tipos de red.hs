module TiposRed (CodigoPunto, EstadoConexion(..), Conexion(..)) where

-- Describe los puntos, los estados y los datos de cada conexion.
type CodigoPunto = String

data EstadoConexion = Habilitada | Cerrada
    deriving (Show, Eq)

data Conexion = Conexion
    { origenConexion :: CodigoPunto
    , destinoConexion :: CodigoPunto
    , distanciaKm :: Double
    , tiempoMinutos :: Double
    , estadoConexion :: EstadoConexion
    } deriving (Show, Eq)
