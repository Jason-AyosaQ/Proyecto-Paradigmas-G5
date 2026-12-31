% Estos tramos permiten probar ciclos, cierres y caminos alternativos.

conexion_prueba(p01, p02, 2.5, 10, habilitada).
conexion_prueba(p02, p03, 2.0, 8, habilitada).
conexion_prueba(p03, p01, 1.5, 6, habilitada).
conexion_prueba(p03, p04, 3.0, 12, cerrada).
conexion_prueba(p02, p05, 1.0, 4, cerrada).
conexion_prueba(p03, p05, 1.2, 5, habilitada).
conexion_prueba(p06, p07, 2.0, 8, habilitada).

% La consulta de pedidos inaccesibles debe devolver [d02,d05].

pedido(d01, p01, p05, 100, alta, pendiente, ninguna).
pedido(d02, p01, p04, 120, media, pendiente, ninguna).
pedido(d03, p02, p05, 80, baja, pendiente, ninguna).
pedido(d04, p01, p06, 70, alta, asignado, u01).
pedido(d05, p06, p01, 60, alta, pendiente, ninguna).
pedido(d06, p01, p04, 50, baja, entregado, u02).
pedido(d07, p05, p01, 90, media, pendiente, ninguna).
pedido(d08, p04, p04, 20, baja, pendiente, ninguna).
