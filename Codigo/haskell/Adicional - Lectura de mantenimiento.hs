-- Autor: Jason Ayosa
module LecturaMantenimiento (leerMantenimientoCSV) where

import Mantenimiento

-- La lectura rechaza todo el archivo si hay una fila invalida o una unidad repetida.
leerMantenimientoCSV :: String -> Maybe [RegistroMantenimiento]
leerMantenimientoCSV texto = case map quitarRetorno (lines texto) of
    (cabecera:filas)
        | cabecera == "unidad,km_actual,km_ultimo_mantenimiento,intervalo_km" -> leerFilas filas []
    _ -> Nothing

quitarRetorno :: String -> String
quitarRetorno [] = []
quitarRetorno ['\r'] = []
quitarRetorno (c:resto) = c : quitarRetorno resto

separarCampos :: String -> [String]
separarCampos [] = [""]
separarCampos (',':resto) = "" : separarCampos resto
separarCampos (c:resto) = case separarCampos resto of
    (campo:campos) -> (c:campo) : campos
    [] -> [[c]]

leerNumero :: String -> Maybe Double
leerNumero texto = case reads texto of
    [(numero, "")] -> Just numero
    _ -> Nothing

codigoValido :: String -> Bool
codigoValido [] = False
codigoValido codigo = caracteresValidos codigo

caracteresValidos :: String -> Bool
caracteresValidos [] = True
caracteresValidos (c:resto) =
    ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
     (c >= '0' && c <= '9') || c == '_' || c == '-') && caracteresValidos resto

unidadNueva :: String -> [String] -> Bool
unidadNueva _ [] = True
unidadNueva unidad (primera:resto) = unidad /= primera && unidadNueva unidad resto

leerFilas :: [String] -> [String] -> Maybe [RegistroMantenimiento]
leerFilas [] _ = Just []
leerFilas (fila:resto) visitadas = case separarCampos fila of
    [unidad, actual, ultimo, intervalo]
        | codigoValido unidad && unidadNueva unidad visitadas ->
            case (leerNumero actual, leerNumero ultimo, leerNumero intervalo) of
                (Just a, Just u, Just i) -> agregarRegistro (RegistroMantenimiento unidad a u i) resto visitadas
                _ -> Nothing
    _ -> Nothing

agregarRegistro :: RegistroMantenimiento -> [String] -> [String] -> Maybe [RegistroMantenimiento]
agregarRegistro registro resto visitadas
    | not (registroValido registro) = Nothing
    | otherwise = case leerFilas resto (unidadMantenimiento registro : visitadas) of
        Just registros -> Just (registro : registros)
        Nothing -> Nothing
