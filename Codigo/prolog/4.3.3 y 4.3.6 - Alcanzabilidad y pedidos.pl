% Autor: Jason Ayosa

% Comprueba si hay un camino habilitado entre los dos puntos.
alcanzable(Origen, Destino) :-
    camino_habilitado(Origen, Destino, [Origen]).

% Si origen y destino coinciden, no hace falta recorrer un tramo.
camino_habilitado(Punto, Punto, _).
camino_habilitado(Actual, Destino, Visitados) :-
    conectado(Actual, Siguiente, _),
    punto_no_visitado(Siguiente, Visitados),
    camino_habilitado(Siguiente, Destino, [Siguiente | Visitados]).

% Compara puntos ya conocidos para no volver a uno visitado.
punto_no_visitado(_, []).
punto_no_visitado(Punto, [Visitado | Resto]) :-
    Punto \== Visitado,
    punto_no_visitado(Punto, Resto).

% Devuelve los codigos de los pedidos pendientes que no tienen camino.
pedidos_inaccesibles(Pedidos) :-
    findall(Codigo, pedido_inaccesible(Codigo), Pedidos).

pedido_inaccesible(Codigo) :-
    pedido(Codigo, Origen, Destino, _, _, pendiente, _),
    % Si no se encuentra ningun camino, la lista de resultados queda vacia.
    findall(Destino, alcanzable(Origen, Destino), []).
