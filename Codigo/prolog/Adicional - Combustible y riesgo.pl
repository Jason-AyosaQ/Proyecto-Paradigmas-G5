% Autores: Carlos Nicolas Robles Mosqueira y Diana Condor Vilchez
% Calcula combustible y prioridad sanitaria con los registros cargados.

% FA - Autor: Carlos
% Calcula autonomia, litros necesarios y suficiencia para una distancia.
autonomia_km(Unidad, Km) :-
    combustible(Unidad, _, Litros, Consumo),
    Consumo > 0,
    Km is Litros / Consumo.

litros_necesarios(Unidad, DistanciaKm, Litros) :-
    combustible(Unidad, _, _, Consumo),
    DistanciaKm >= 0,
    catch(Litros is DistanciaKm * Consumo, _, fail).

litros_faltantes(Unidad, DistanciaKm, Faltan) :-
    combustible(Unidad, _, Actual, _),
    litros_necesarios(Unidad, DistanciaKm, Necesarios),
    saldo_combustible(Actual, Necesarios, Saldo),
    Faltan is max(0, -Saldo).

combustible_suficiente(Unidad, DistanciaKm) :-
    combustible(Unidad, _, Actual, _),
    litros_necesarios(Unidad, DistanciaKm, Necesarios),
    saldo_combustible(Actual, Necesarios, Saldo),
    Saldo >= 0.

% El margen evita un faltante falso al alcanzar exactamente el combustible.
saldo_combustible(Disponible, Requerido, Saldo) :-
    Diferencia is Disponible - Requerido,
    Margen is Disponible * 0.000000000000001 + Requerido * 0.000000000000001,
    (   Diferencia >= -Margen, Diferencia =< Margen
    ->  Saldo = 0
    ;   Saldo = Diferencia
    ).

% FA - Autor: Diana
% Umbrales iguales a los documentados e implementados en el modulo C++.
max_dias_sin_recojo(mercado, 2).
max_dias_sin_recojo(residencial, 3).
max_dias_sin_recojo(comercial, 4).
max_dias_sin_recojo(recreativo, 4).

nivel_riesgo_sanitario(Punto, Nivel, Dias) :-
    detalle_punto(Punto, Tipo, _, Dias),
    max_dias_sin_recojo(Tipo, Maximo),
    (   Dias > Maximo
    ->  Nivel = alto
    ;   Dias =:= Maximo
    ->  Nivel = medio
    ;   Nivel = bajo
    ).

% Consulta solicitada en el Anexo: devuelve los dias de los puntos de riesgo alto.
evaluar_riesgo_sanitario(Punto, Dias) :-
    nivel_riesgo_sanitario(Punto, alto, Dias).

pedido_prioritario_por_riesgo(Pedido, Punto) :-
    pedido(Pedido, Punto, _, _, _, pendiente, _, _),
    evaluar_riesgo_sanitario(Punto, _).

camion_sugerido_por_riesgo(Pedido, Unidad) :-
    camion_compatible(Pedido, Unidad).

% Consulta combustible para una distancia de recorrido ingresada.
opcion_combustible :-
    writeln('\n--- COMBUSTIBLE Y AUTONOMIA (Carlos) ---'),
    pedir_texto('Distancia del recorrido en km: ', Texto),
    (   a_numero(Texto, Distancia),
        Distancia > 0
    ->  (   combustible(_, _, _, _)
        ->  forall(combustible(U, _, Actual, _Consumo),
                   (   autonomia_km(U, Autonomia),
                       litros_necesarios(U, Distancia, Necesarios),
                       litros_faltantes(U, Distancia, Faltan),
                       (   combustible_suficiente(U, Distancia)
                       ->  Estado = suficiente
                       ;   Estado = insuficiente
                       ),
                       format("~w: autonomia ~2f km; ~2f L disponibles; ~2f L necesarios; faltan ~2f L; ~w.~n",
                              [U, Autonomia, Actual, Necesarios, Faltan, Estado])
                   ))
        ;   writeln('No hay registros en combustible.csv.')
        )
    ;   writeln('[ERROR] Ingrese una distancia numerica mayor que cero.')
    ).

% Clasifica puntos por riesgo y propone unidades compatibles para pedidos
% pendientes en puntos de riesgo alto. La asignacion se confirma en C++.
opcion_riesgo_sanitario :-
    writeln('\n--- PRIORIZACION POR RIESGO SANITARIO (Diana) ---'),
    (   detalle_punto(_, _, _, _)
    ->  forall(nivel_riesgo_sanitario(P, Nivel, Dias),
               (   detalle_punto(P, Tipo, Zona, _),
                   format("~w (~w, ~w): ~w; ~w dias sin recojo.~n",
                          [P, Tipo, Zona, Nivel, Dias])
               )),
        findall(Pedido-Punto, pedido_prioritario_por_riesgo(Pedido, Punto), Altos),
        (   Altos == []
        ->  writeln('No hay pedidos pendientes en puntos de riesgo alto.')
        ;   writeln('Atencion prioritaria para pedidos en riesgo alto:'),
            forall(member(Pedido-Punto, Altos),
                   (   findall(U, camion_sugerido_por_riesgo(Pedido, U), Unidades),
                       unir(Unidades, Lista),
                       format("Pedido ~w en ~w -> unidad compatible sugerida: ~w~n",
                              [Pedido, Punto, Lista])
                   ))
        )
    ;   writeln('No hay dias_sin_recolectar cargados en puntos.csv.')
    ).


