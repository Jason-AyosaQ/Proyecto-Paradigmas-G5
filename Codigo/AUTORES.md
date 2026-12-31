# Autoría del Grupo 5

El reparto corresponde al Anexo A de la propuesta del equipo. Los números
identifican las funcionalidades base. Las adicionales se indican por su nombre.

| Integrante | C++ | Haskell | Prolog | Adicional |
| --- | --- | --- | --- | --- |
| Juan David Morales Rabelly | 4.1.1, 4.1.2, 4.1.5, 4.1.7 | 4.2.7 | — | Clasificación, compatibilidad y reciclaje |
| Jason Ayosa | 4.1.4 | 4.2.3, 4.2.4, 4.2.5 | 4.3.3, 4.3.6 | Mantenimiento preventivo |
| Diana Condor Vilchez | 4.1.6 | — | 4.3.1, 4.3.4, 4.3.5 | Riesgo sanitario |
| Carlos Nicolas Robles Mosqueira | 4.1.3 | 4.2.1, 4.2.2, 4.2.6 | 4.3.2 | Combustible y autonomía |

## Cómo localizar cada aporte

Los comentarios de autoría identifican las secciones dentro de los archivos
compartidos. La tabla describe las responsabilidades del grupo y los comentarios
conservan los créditos de implementación e integración. La interfaz, los
lanzadores y las pruebas sirven de apoyo común.

## Cambios frente a las entregas recibidas

- **Juan:** cargarTodo, reporteGeneral, menuRegistro y menuGestionEstados
  conservan exactamente sus cuerpos frente al ZIP entregado. El menú de
  adicionales enlaza el mantenimiento y la clasificación. La escritura de sus
  siete CSV se conserva en escribirTemporalesCSV; guardarTodo y guardado_csv.h
  coordinan las copias para evitar un guardado parcial y conservar decimales.
  Se recuperan los datos anteriores cuando falla el guardado.
- **Carlos:** la lectura Haskell abre los archivos CSV en vez de utilizar listas
  escritas en el código. El reporte suma como carga actual solo los pedidos
  asignados. Se añadieron rechazos de códigos que colisionan por mayúsculas y de
  números no finitos. En combustible se corrigió el límite decimal sin cambiar
  las interfaces. conectado/3 conserva su regla de doble sentido habilitado.
- **Diana:** se conserva la procedencia de la consolidación recibida en version2
  y sus créditos por funcionalidad. Prolog utiliza la carpeta de CSV elegida;
  los avisos de riesgo distinguen los cambios que aún no se han guardado.
- **Jason:** se conservan sus módulos de estados, vecinos, rutas, costos,
  conectividad y mantenimiento, junto con sus comprobaciones.

La incorporación de las pantallas no reemplaza los cálculos por otros algoritmos:
los formularios utilizan C++, las consultas gráficas llaman a Haskell y la consola
Prolog carga sus reglas. El paquete utiliza Haskell compilado y un intérprete
Prolog incluido; los originales de los módulos no se renombran para compilarlo.

## Procedencia

La integración conserva los créditos de la [versión de Diana](https://github.com/DianaCondorV/ProyectoRecoleccionResiduos/tree/946d4fb6cd1997d2b864b32eae83d4a346bb9f13/PP-Proyecto)
y de la [base compartida por Juan David](https://github.com/DianaCondorV/ProyectoRecoleccionResiduos/tree/5d8c1c7c00d8f6e4656bba285e96e4c16494baa3).
El historial de este repositorio empieza con la copia integrada del equipo.
