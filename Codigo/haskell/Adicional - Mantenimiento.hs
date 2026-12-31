-- Autor: Jason Ayosa
module Mantenimiento (RegistroMantenimiento(..), ResultadoMantenimiento(..),
    ResumenFlota(..), registroValido, transformarRegistros, seleccionarPendientes,
    resumirFlota, saldoMantenimiento) where

-- Los kilometrajes se mantienen separados del estado de disponibilidad.
data RegistroMantenimiento = RegistroMantenimiento
    { unidadMantenimiento :: String
    , kmActual :: Double
    , kmUltimoMantenimiento :: Double
    , intervaloKm :: Double
    } deriving (Show, Eq)

data ResultadoMantenimiento
    = ResultadoMantenimiento String Double Double Double Bool
    | RegistroInvalido String
    deriving (Show, Eq)

-- Cuenta por separado los registros rechazados para no presentarlos como evaluados.
data ResumenFlota = ResumenFlota
    { evaluados :: Int, pendientes :: Int, alDia :: Int, invalidos :: Int }
    deriving (Show, Eq)

registroValido :: RegistroMantenimiento -> Bool
registroValido (RegistroMantenimiento unidad actual ultimo intervalo) =
    unidad /= "" && numeroValido actual && numeroValido ultimo &&
    numeroValido intervalo && ultimo >= 0 && actual >= ultimo && intervalo > 0

numeroValido :: Double -> Bool
numeroValido numero = not (isNaN numero || isInfinite numero)

-- Trata como cero el residuo de los decimales, sin redondear los kilometrajes.
saldoMantenimiento :: Double -> Double -> Double -> Double
saldoMantenimiento actual ultimo intervalo
    | actual == ultimo = intervalo
    | otherwise = let saldo = intervalo - (actual - ultimo)
                      margen = actual * 0.000000000000001 + ultimo * 0.000000000000001
                               + intervalo * 0.000000000000001
                  in if saldo >= -margen && saldo <= margen then 0 else saldo

-- Cada resultado indica recorridos, restantes, excedidos y si corresponde servicio.
transformarRegistros :: [RegistroMantenimiento] -> [ResultadoMantenimiento]
transformarRegistros = map transformarRegistro

transformarRegistro :: RegistroMantenimiento -> ResultadoMantenimiento
transformarRegistro registro@(RegistroMantenimiento unidad actual ultimo intervalo)
    | not (registroValido registro) = RegistroInvalido unidad
    | otherwise = let recorridos = actual - ultimo
                      saldo = saldoMantenimiento actual ultimo intervalo
                  in ResultadoMantenimiento unidad recorridos (max 0 saldo)
                      (if saldo < 0 then -saldo else 0) (saldo <= 0)

-- Llegar al intervalo ya requiere servicio, incluso con cero kilometros excedidos.
seleccionarPendientes :: [ResultadoMantenimiento] -> [ResultadoMantenimiento]
seleccionarPendientes = filter (\resultado -> case resultado of
    ResultadoMantenimiento _ _ _ _ pendiente -> pendiente
    RegistroInvalido _ -> False)

resumirFlota :: [ResultadoMantenimiento] -> ResumenFlota
resumirFlota = foldr sumarResultado (ResumenFlota 0 0 0 0)

sumarResultado :: ResultadoMantenimiento -> ResumenFlota -> ResumenFlota
sumarResultado (RegistroInvalido _) (ResumenFlota e p a i) = ResumenFlota e p a (i + 1)
sumarResultado (ResultadoMantenimiento _ _ _ _ pendiente) (ResumenFlota e p a i)
    | pendiente = ResumenFlota (e + 1) (p + 1) a i
    | otherwise = ResumenFlota (e + 1) p (a + 1) i
