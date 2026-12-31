% Autor: Jason Ayosa
:- use_module(library(csv)).
:- dynamic registro_mantenimiento/4.

% Al alcanzar el intervalo ya corresponde servicio, con cero kilometros excedidos.
requiere_mantenimiento(Unidad, KmExcedidos) :-
    registro_mantenimiento(Unidad, Actual, Ultimo, Intervalo),
    Actual > Ultimo,
    Saldo is Intervalo - (Actual - Ultimo),
    Margen is Actual * 0.000000000000001 + Ultimo * 0.000000000000001
              + Intervalo * 0.000000000000001,
    excedidos_mantenimiento(Saldo, Margen, KmExcedidos).

% En el limite devuelve cero; una diferencia mayor conserva los kilometros excedidos.
excedidos_mantenimiento(Saldo, Margen, 0) :-
    Saldo >= -Margen,
    Saldo =< Margen.
excedidos_mantenimiento(Saldo, Margen, KmExcedidos) :-
    Saldo < -Margen,
    KmExcedidos is -Saldo.

% Primero valida los dos archivos completos; una carga rechazada conserva los hechos.
cargar_mantenimiento(ArchivoUnidades, ArchivoMantenimiento) :-
    catch(preparar_mantenimiento(ArchivoUnidades, ArchivoMantenimiento, Registros), _, fail),
    retractall(registro_mantenimiento(_, _, _, _)),
    guardar_hechos_mantenimiento(Registros).

preparar_mantenimiento(ArchivoUnidades, ArchivoMantenimiento, Registros) :-
    csv_read_file(ArchivoUnidades, [Cabecera|FilasUnidades], [convert(false)]),
    codigo_fila_mantenimiento(Cabecera, codigo),
    codigos_mantenimiento(FilasUnidades, [], Unidades),
    csv_read_file(ArchivoMantenimiento,
        [row(unidad, km_actual, km_ultimo_mantenimiento, intervalo_km)|Filas],
        [convert(false), arity(4)]),
    validar_filas_mantenimiento(Filas, Unidades, [], Registros).

% Los codigos se consultan como atomos en minusculas, igual que u2 en el anexo.
codigos_mantenimiento([], Unidades, Unidades).
codigos_mantenimiento([Fila|Resto], Anteriores, Unidades) :-
    codigo_fila_mantenimiento(Fila, Codigo),
    codigo_mantenimiento(Codigo, Unidad),
    nuevo_codigo_mantenimiento(Unidad, Anteriores),
    codigos_mantenimiento(Resto, [Unidad|Anteriores], Unidades).

% Usa solo el codigo; la especialidad queda a cargo de las reglas que la necesitan.
codigo_fila_mantenimiento(row(Codigo,_,_,_,_), Codigo).
codigo_fila_mantenimiento(row(Codigo,_,_,_,_,_), Codigo).

codigo_mantenimiento(Codigo, Unidad) :-
    atom_chars(Codigo, [Primero|Resto]),
    caracteres_mantenimiento([Primero|Resto]),
    downcase_atom(Codigo, Unidad).

caracteres_mantenimiento([]).
caracteres_mantenimiento([C|Resto]) :-
    caracter_mantenimiento(C),
    caracteres_mantenimiento(Resto).

caracter_mantenimiento(C) :-
    member(C, [a,b,c,d,e,f,g,h,i,j,k,l,m,n,o,p,q,r,s,t,u,v,w,x,y,z,
        'A','B','C','D','E','F','G','H','I','J','K','L','M','N','O','P','Q','R','S','T','U','V','W','X','Y','Z',
        '0','1','2','3','4','5','6','7','8','9','_','-']).

nuevo_codigo_mantenimiento(_, []).
nuevo_codigo_mantenimiento(Unidad, [Anterior|Resto]) :-
    Unidad \== Anterior,
    nuevo_codigo_mantenimiento(Unidad, Resto).

numero_mantenimiento(Texto, Numero) :-
    atom_number(Texto, Numero),
    Numero >= 0,
    Numero < 1.0Inf.

validar_filas_mantenimiento([], _, _, []).
validar_filas_mantenimiento([row(Codigo, A, U, I)|Resto], Unidades, Anteriores,
        [registro_mantenimiento(Unidad, Actual, Ultimo, Intervalo)|Registros]) :-
    codigo_mantenimiento(Codigo, Unidad),
    member(Unidad, Unidades),
    nuevo_codigo_mantenimiento(Unidad, Anteriores),
    numero_mantenimiento(A, Actual),
    numero_mantenimiento(U, Ultimo),
    numero_mantenimiento(I, Intervalo),
    Actual >= Ultimo,
    Intervalo > 0,
    validar_filas_mantenimiento(Resto, Unidades, [Unidad|Anteriores], Registros).

guardar_hechos_mantenimiento([]).
guardar_hechos_mantenimiento([Registro|Resto]) :-
    assertz(Registro),
    guardar_hechos_mantenimiento(Resto).
