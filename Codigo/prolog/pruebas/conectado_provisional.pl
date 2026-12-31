% Usa los tramos habilitados de la prueba y permite recorrerlos al reves.

conectado(Origen, Destino, DistanciaKm) :-
    conexion_prueba(Origen, Destino, DistanciaKm, _, habilitada).
conectado(Origen, Destino, DistanciaKm) :-
    conexion_prueba(Destino, Origen, DistanciaKm, _, habilitada).
