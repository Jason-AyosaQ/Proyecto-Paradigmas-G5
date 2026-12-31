#define MANTENIMIENTO_SIN_MAIN
#define PROGRAMA_GRUPO_SIN_MAIN
#include "../interfaz_mantenimiento.cpp"
#include "../4.1.1-4.1.7 y Adicionales - Gestion del grupo.cpp"
#include <cstdlib>

static int aprobadas = 0;
static void comprobar(bool condicion, const std::string& nombre) {
    if (!condicion) { std::cerr << "FALLO: " << nombre << '\n'; std::exit(1); }
    ++aprobadas;
    std::cout << "OK: " << nombre << '\n';
}
struct CasoDecimal {
    const char* nombre;
    double actual, ultimo, intervalo;
    bool pendiente;
};

// Guarda con el mismo codigo del menu y vuelve a cargar antes de consultar.
int main(int argc, char* argv[]) {
    comprobar(argc == 2, "recibe la carpeta de pruebas");
    const std::string base = argv[1];
    const CasoDecimal casos[] = {
        {"exacto", 10000.3, 5000.1, 5000.2, true},
        {"antes", 10000.2999, 5000.1, 5000.2, false},
        {"despues", 10000.3001, 5000.1, 5000.2, true},
        {"corto", 0.3, 0.1, 0.2, true},
        {"exceso_redondeo", 0.4, 0.1, 0.3, true},
        {"odometro_grande", 1000000.3, 1000000.1, 0.2, true},
        {"sin_recorrido", 1000000, 1000000, 0.000000000001, false},
        {"intervalo_pequeno", 0.0000003, 0.0000001, 0.0000002, true},
        {"antes_cercano", 10000.29999999, 5000.1, 5000.2, false},
        {"despues_cercano", 10000.30000001, 5000.1, 5000.2, true},
        {"legado", 10000.299999999999, 5000.1000000000004, 5000.1999999999998, true},
        {"anexo", 45200, 40000, 5000, true}
    };
    for (const auto& caso : casos) {
        const std::string carpeta = base + "/" + caso.nombre;
        CatalogoUnidades catalogo;
        ControlMantenimiento control, recargado;
        std::string error;
        comprobar(cargarCatalogo(carpeta + "/unidades.csv", catalogo, error), std::string(caso.nombre) + ": catalogo");
        comprobar(registrarKilometraje(control, catalogo, "U01", caso.actual, caso.ultimo, caso.intervalo, error), std::string(caso.nombre) + ": registro valido");
        comprobar((saldoMantenimiento(caso.actual, caso.ultimo, caso.intervalo) <= 0) == caso.pendiente,
                  std::string(caso.nombre) + ": clasificacion en memoria");
        comprobar(guardarMantenimiento(carpeta, control, error) && cargarMantenimiento(carpeta, catalogo, recargado, error),
                  std::string(caso.nombre) + ": guarda y recarga los dos CSV");
        const auto& r = recargado.registros[0];
        comprobar(r.kmActual == caso.actual && r.kmUltimoMantenimiento == caso.ultimo && r.intervaloKm == caso.intervalo,
                  std::string(caso.nombre) + ": conserva los valores sin redondearlos");
        comprobar(interfaz::pendiente(r) == caso.pendiente, std::string(caso.nombre) + ": calculo usado por la ventana");

        // Consulta el bloque compartido sin abrir una ventana ni editar los datos.
        ProgramaGrupo::Unidad unidad;
        unidad.codigo = "U01";
        std::vector<ProgramaGrupo::Unidad> unidades{unidad};
        std::vector<ProgramaGrupo::Mantenimiento> mantenimientos{{"U01", r.kmActual, r.kmUltimoMantenimiento, r.intervaloKm}};
        std::istringstream entrada("U01\n");
        std::ostringstream salida;
        auto* anteriorEntrada = std::cin.rdbuf(entrada.rdbuf());
        auto* anteriorSalida = std::cout.rdbuf(salida.rdbuf());
        ProgramaGrupo::consultarMantenimientoPreventivo(unidades, mantenimientos);
        std::cin.rdbuf(anteriorEntrada); std::cin.clear(); std::cout.rdbuf(anteriorSalida);
        comprobar((salida.str().find("[ALERTA] Mantenimiento pendiente.") != std::string::npos) == caso.pendiente,
                  std::string(caso.nombre) + ": consulta C++ del grupo");
    }
    CatalogoUnidades catalogo;
    ControlMantenimiento control, recargado;
    std::string error;
    const std::string carpeta = base + "/servicio";
    comprobar(cargarCatalogo(carpeta + "/unidades.csv", catalogo, error) &&
        registrarKilometraje(control, catalogo, "U01", 10000.3, 5000.1, 5000.2, error), "servicio: prepara el limite decimal");
    comprobar(registrarServicio(control, {"S_DECIMAL_01", "U01", "2026-11-16", 10000.3, "Cambio de aceite"}, error),
        "servicio: registra el trabajo realizado");
    comprobar(guardarMantenimiento(carpeta, control, error) && cargarMantenimiento(carpeta, catalogo, recargado, error),
        "servicio: guarda y recupera kilometrajes e historial");
    comprobar(recargado.cantidadServicios == 1 && recargado.historial[0].codigoServicio == "S_DECIMAL_01" &&
        recargado.registros[0].kmActual == recargado.registros[0].kmUltimoMantenimiento &&
        saldoMantenimiento(recargado.registros[0].kmActual, recargado.registros[0].kmUltimoMantenimiento, recargado.registros[0].intervaloKm) == 5000.2 &&
        !interfaz::pendiente(recargado.registros[0]), "servicio: reinicia el intervalo sin perder el evento");
    std::cout << "Decimales C++: " << aprobadas << " comprobaciones aprobadas.\n";
}
