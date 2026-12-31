# Proyecto Paradigmas G5

Proyecto grupal del curso de Paradigmas de Programación de la Universidad de Lima, ciclo 2026-2.

Desarrollamos un programa para simular la recolección de residuos en Santiago de Surco, Lima. El programa permite registrar pedidos, consultar el estado de los camiones, comparar rutas y revisar el mantenimiento, entre otras funciones.

## Cómo probarlo

1. Descarga [Programa_G5.zip](https://github.com/Jason-AyosaQ/Proyecto-Paradigmas-G5/releases/download/v1.0.0/Programa_G5.zip) para Windows x64.
2. Extrae todo el contenido del ZIP.
3. Abre `ProgramaG5.exe` para usar la interfaz gráfica o `ConsolaG5.exe` para acceder al menú de C++.

No necesitas instalar los compiladores para ejecutar esta versión. El ZIP incluye los componentes necesarios. Los archivos "Source code" de GitHub contienen el código fuente y requieren compilación.

## Interfaz gráfica

**Resumen general**

![Resumen general del programa](capturas/resumen.png)

**Rutas y costos**

![Consulta de rutas y costos](capturas/rutas.png)

**Mantenimiento preventivo**

![Control de mantenimiento de los camiones](capturas/mantenimiento.png)

Por ejemplo, con los datos de prueba, la ruta P04 → P08 → P06 para el camión U02 tiene una distancia de 5,20 km, toma 17 minutos y tiene un costo estimado de S/ 18,46.

## Tecnologías utilizadas

- [C++](Codigo/cpp/): interfaz gráfica, registro de datos, validaciones y gestión de CSV.
- [Haskell](Codigo/haskell/): consulta de vecinos, rutas, costos, prioridades y reportes.
- [Prolog](Codigo/prolog/): consultas sobre conectividad, compatibilidad, pedidos y alertas.

Los [CSV de ejemplo](<CSVs del grupo/>) representan 8 puntos, 12 conexiones, 3 camiones y 6 pedidos, además de datos de combustible y mantenimiento. Son datos de simulación.

## Aportes de los integrantes

En mi caso (Jason Ayosa), me encargué del desarrollo de la interfaz gráfica, la gestión de estados en C++ (4.1.4), los vecinos, las rutas y sus costos en Haskell (4.2.3–4.2.5), la alcanzabilidad y los pedidos inaccesibles en Prolog (4.3.3 y 4.3.6), y el mantenimiento preventivo en los tres lenguajes.

- **Juan David Morales Rabelly:** menú, persistencia, reportes y clasificación de residuos.
- **Diana Condor Vilchez:** consultas, carga de hechos, riesgo sanitario y consolidación del grupo.
- **Carlos Nicolas Robles Mosqueira:** registros, lectura y análisis de CSV, conexiones directas, combustible y autonomía.

El reparto detallado de funciones y los créditos del proyecto están en [AUTORES.md](Codigo/AUTORES.md).

## Ejecutar desde el código fuente

En Windows x64 se necesita PowerShell 7, Clang++ con `llvm-rc`, GHC y `runghc` (GHCup), y SWI-Prolog. Para generar el ZIP también se necesita `llvm-objdump`.

Desde la raíz del repositorio, crea una copia de los datos y abre la interfaz:

```powershell
New-Item -ItemType Directory -Path .\PruebaGrupo
Copy-Item -Path '.\CSVs del grupo\*.csv' -Destination .\PruebaGrupo
.\Codigo\interfaz.ps1 -Compilar -Datos .\PruebaGrupo
```

Puedes ejecutar cada lenguaje por separado. Cierra una sesión antes de abrir otra que escriba sobre los mismos datos.

```powershell
.\Codigo\programa.ps1 -Lenguaje cpp -Compilar -Datos .\PruebaGrupo
.\Codigo\programa.ps1 -Lenguaje haskell -Datos .\PruebaGrupo
.\Codigo\programa.ps1 -Lenguaje prolog -Consola -Datos .\PruebaGrupo
```

Por ejemplo, en Prolog puedes consultar `alcanzable(p01,p08).` o `pedidos_inaccesibles(P).`. Usa `halt.` para salir.

## Pruebas

Desde PowerShell 7, en una sesión de Windows:

```powershell
.\Codigo\probar_todo.ps1
```

Para generar un ZIP nuevo a partir del código:

```powershell
.\Codigo\preparar_paquete.ps1 -Destino 'build/Programa_G5.zip'
```

Consulta también las [instrucciones del programa](LEEME_PRIMERO.md) y los [avisos de los componentes de terceros](Codigo/licencias/COMPONENTES.txt).
