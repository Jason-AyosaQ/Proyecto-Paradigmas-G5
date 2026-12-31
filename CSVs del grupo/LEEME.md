# Datos de demostración

Los tres programas comparten los mismos archivos. C++ guarda los cambios y
Haskell y Prolog vuelven a leerlos. Los registros representan un escenario
académico de Santiago de Surco. Los valores son ejemplos para probar el sistema.

| Archivo | Contenido inicial |
| --- | --- |
| puntos.csv | 8 ubicaciones con sus días sin recolección |
| conexiones.csv | 12 tramos con distancia en km, tiempo en minutos y estado |
| unidades.csv | 3 camiones, sus capacidades en kg y tarifas en soles por km |
| pedidos.csv | 6 pedidos con carga, prioridad, estado y unidad cuando corresponde |
| combustible.csv | Capacidad y combustible en litros, consumo en L/km |
| mantenimiento.csv | Kilometrajes e intervalos en km de U01, U02 y U03 |
| historial_mantenimiento.csv | Solo la cabecera hasta registrar el primer servicio |

Para probar un cambio sin perder el escenario inicial, utiliza una copia de
los siete archivos. Conserva la cabecera, el orden de los campos y los códigos.
