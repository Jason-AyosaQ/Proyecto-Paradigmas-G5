# Proyecto Paradigmas G5

**Planificación de la recolección de residuos en Santiago de Surco, Lima.** Esta
versión del Grupo 5 integra una interfaz gráfica de Windows y consolas de C++,
Haskell y Prolog. Permite registrar pedidos, comparar recorridos y consultar
si un camión puede atender un recojo.

Universidad de Lima · Paradigmas de Programación · Ciclo 2026-2

## Probar el programa en Windows

En **Releases**, descarga **Programa_G5.zip**, extrae todo el contenido y abre
**ProgramaG5.exe**. El paquete para Windows x64 incluye los componentes necesarios
para los tres lenguajes. **ConsolaG5.exe** abre el menú de C++.

El ZIP de código fuente que genera GitHub requiere compilación.

### Dos ejemplos para empezar

| En la interfaz | Qué comprobar con los datos iniciales |
| --- | --- |
| Rutas → P04 a P06 → U02 | Hay dos rutas posibles. P04 → P08 → P06 suma 5,20 km, 17 min y S/ 18,46. |
| Consola → Prolog → `requiere_mantenimiento(u02, K).` | U02 superó en 1500 km su intervalo de mantenimiento. |

Al registrar un servicio en C++ y recargar los datos, Haskell y Prolog
reflejan el nuevo estado. El servicio conserva la disponibilidad del camión.

## Cómo se comunican los tres lenguajes

| Lenguaje | Responsabilidad | Fuentes |
| --- | --- | --- |
| C++ | Gestión de la red, camiones, pedidos, validaciones y escritura de CSV. Interfaz gráfica de Windows. | [cpp](Codigo/cpp/) |
| Haskell | Vecinos, rutas, costos, prioridades y resúmenes a partir de los CSV. | [haskell](Codigo/haskell/) |
| Prolog | Consultas sobre conectividad, compatibilidad, pedidos y alertas. | [prolog](Codigo/prolog/) |

Los [siete CSV de ejemplo](<CSVs del grupo/>) contienen 8 puntos, 12 conexiones,
3 unidades y 6 pedidos. El combustible, el mantenimiento y su historial
completan los cuatro archivos base. Los datos simulan un escenario de prueba.
Las distancias, los consumos y los costos son valores de referencia.

## Aportes de los cuatro integrantes

**Jason Ayosa** desarrolló la gestión de estados (4.1.4), los vecinos, las rutas
y su costo (4.2.3–4.2.5), la alcanzabilidad y los pedidos inaccesibles
(4.3.3 y 4.3.6), además del mantenimiento preventivo en los tres lenguajes.

**Juan David Morales Rabelly** aportó el menú, la persistencia, los reportes y la
clasificación de residuos. **Diana Condor Vilchez** trabajó en las consultas,
la carga de hechos, el riesgo sanitario y la consolidación del grupo.
**Carlos Nicolas Robles Mosqueira** aportó registros, lectura y análisis de CSV,
conexiones directas, combustible y autonomía.

Consulta el [reparto por funcionalidad y los ajustes de integración](Codigo/AUTORES.md).
Los créditos individuales también figuran en el código.

## Ejecutar desde las fuentes

Para desarrollar en Windows x64 usa PowerShell 7, Clang++ para Windows con
`llvm-rc`, GHC y `runghc` de GHCup, y SWI-Prolog. Para construir el ZIP también
se necesita `llvm-objdump` junto al compilador. Ejecuta los comandos desde la
raíz del repositorio.

Crea una copia de los datos para poder registrar cambios durante la demostración.
Elige una carpeta nueva cada vez que quieras comenzar con los datos iniciales.

```powershell
New-Item -ItemType Directory -Path .\PruebaGrupo
Copy-Item -Path '.\CSVs del grupo\*.csv' -Destination .\PruebaGrupo
.\Codigo\interfaz.ps1 -Compilar -Datos .\PruebaGrupo
```

Para trabajar desde la terminal, ejecuta un comando a la vez. Cierra una sesión
antes de abrir otra que escriba sobre los mismos datos.

```powershell
.\Codigo\programa.ps1 -Lenguaje cpp -Compilar -Datos .\PruebaGrupo
.\Codigo\programa.ps1 -Lenguaje haskell -Datos .\PruebaGrupo
.\Codigo\programa.ps1 -Lenguaje prolog -Consola -Datos .\PruebaGrupo
```

En Prolog prueba `alcanzable(p01,p08).` y `pedidos_inaccesibles(P).`.
Usa `halt.` para terminar. Los archivos numerados de Haskell conservan sus
nombres de módulo y los scripts pasan sus rutas al compilador.

## Pruebas y distribución

En PowerShell 7, desde la raíz, ejecuta la batería de pruebas en una sesión
interactiva de Windows. Las pruebas de interfaz crean ventanas y las de
integración trabajan con copias de los registros.

```powershell
.\Codigo\probar_todo.ps1
```

Para generar un paquete de Windows desde las fuentes, usa un destino nuevo.
La compilación incluye los ejecutables, los siete CSV y los componentes de
ejecución con sus avisos de licencia.

```powershell
.\Codigo\preparar_paquete.ps1 -Destino 'build/Programa_G5.zip'
```

Consulta las [instrucciones del paquete](LEEME_PRIMERO.md) y los
[avisos de terceros](Codigo/licencias/COMPONENTES.txt).
