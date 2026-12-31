// Autor: Jason Ayosa
#include "Adicional - Mantenimiento.h"
#include "Adicional - Menu de mantenimiento.h"
#include <iostream>

enum class EstadoEntrada { Leida, Cancelada, Invalida };

static bool pedirTexto(const std::string& mensaje, std::string& texto) {
    std::cout << mensaje;
    return static_cast<bool>(std::getline(std::cin, texto));
}

// Distingue volver al menu de una entrada que no se puede leer.
static EstadoEntrada pedirDato(const std::string& mensaje, const std::string& ejemplo, std::string& texto) {
    std::cout << mensaje << " - ejemplo: " << ejemplo << "\n[V] Volver al menu\n";
    if (!pedirTexto("Respuesta: ", texto)) {
        std::cout << "No se pudo leer la respuesta. La operacion no se guardo.\n";
        return EstadoEntrada::Invalida;
    }
    if (texto == "V" || texto == "v" || texto == "/volver") return EstadoEntrada::Cancelada;
    return EstadoEntrada::Leida;
}

static EstadoEntrada pedirKm(const std::string& mensaje, const std::string& ejemplo, double& km) {
    std::string texto;
    EstadoEntrada estado = pedirDato(mensaje, ejemplo, texto);
    if (estado != EstadoEntrada::Leida) return estado;
    if (!leerNumeroKm(texto, km)) {
        std::cout << "No se registro la operacion. " << mensaje
                  << ": escriba un numero mayor o igual que 0, sin la palabra km.\n"
                  << "Use punto para los decimales; por ejemplo: " << ejemplo << ".\n";
        return EstadoEntrada::Invalida;
    }
    return EstadoEntrada::Leida;
}

// Reune las respuestas sin cambiar el registro que ya esta guardado.
static EstadoEntrada pedirRegistro(const ControlMantenimiento& control, RegistroMantenimiento& registro) {
    EstadoEntrada estado = pedirDato("Codigo del camion", "U2", registro.unidad);
    if (estado != EstadoEntrada::Leida) return estado;
    estado = pedirKm("Kilometraje actual del camion, en km", "45300", registro.kmActual);
    if (estado != EstadoEntrada::Leida) return estado;
    for (int i = 0; i < control.cantidadRegistros; ++i) {
        if (control.registros[i].unidad == registro.unidad) {
            registro.kmUltimoMantenimiento = control.registros[i].kmUltimoMantenimiento;
            registro.intervaloKm = control.registros[i].intervaloKm;
            return EstadoEntrada::Leida;
        }
    }
    estado = pedirKm("Kilometraje del ultimo mantenimiento, en km", "40000", registro.kmUltimoMantenimiento);
    if (estado != EstadoEntrada::Leida) return estado;
    return pedirKm("Intervalo entre mantenimientos, en km", "5000", registro.intervaloKm);
}

static EstadoEntrada pedirServicio(ServicioMantenimiento& servicio) {
    EstadoEntrada estado = pedirDato("Codigo del servicio (identificador unico de este mantenimiento)", "S2", servicio.codigoServicio);
    if (estado != EstadoEntrada::Leida) return estado;
    estado = pedirDato("Codigo del camion que recibio el mantenimiento", "U2", servicio.unidad);
    if (estado != EstadoEntrada::Leida) return estado;
    estado = pedirDato("Fecha del mantenimiento (ano-mes-dia: AAAA-MM-DD)", "2026-11-13", servicio.fecha);
    if (estado != EstadoEntrada::Leida) return estado;
    estado = pedirKm("Kilometraje del camion al realizar el mantenimiento, en km", "45300", servicio.kilometraje);
    if (estado != EstadoEntrada::Leida) return estado;
    return pedirDato("Descripcion del mantenimiento realizado", "Cambio de aceite y filtro", servicio.descripcion);
}

// Muestra cada valor con su nombre y su unidad de medida.
static void mostrarRegistro(const RegistroMantenimiento& registro) {
    std::cout << "\nCodigo del camion: " << registro.unidad
              << "\nKilometraje actual: " << registro.kmActual << " km"
              << "\nKilometraje del ultimo mantenimiento: " << registro.kmUltimoMantenimiento << " km"
              << "\nIntervalo entre mantenimientos: " << registro.intervaloKm << " km\n";
}

static void mostrarServicio(const ServicioMantenimiento& servicio) {
    std::cout << "\nCodigo del servicio: " << servicio.codigoServicio
              << "\nCodigo del camion: " << servicio.unidad
              << "\nFecha del mantenimiento (ano-mes-dia): " << servicio.fecha
              << "\nKilometraje al realizar el mantenimiento: " << servicio.kilometraje << " km"
              << "\nDescripcion: " << servicio.descripcion << '\n';
}

// Cada cambio se guarda antes de confirmarlo en memoria.
int menuMantenimiento(int argc, char* argv[]) {
    if (argc > 2) { std::cerr << "Uso: menu_mantenimiento [carpeta_datos]\n"; return 1; }
    const std::string carpeta = argc == 2 ? argv[1] : "../../CSVs del grupo";
    CatalogoUnidades catalogo;
    ControlMantenimiento control;
    std::string error;
    if (!cargarCatalogo(carpeta + "/unidades.csv", catalogo, error) ||
        !cargarMantenimiento(carpeta, catalogo, control, error)) {
        std::cerr << error << '\n'; return 1;
    }
    std::string opcion;
    while (pedirTexto("\nMantenimiento preventivo de camiones\n"
                     "1. Registrar o actualizar kilometraje de un camion\n"
                     "2. Registrar un mantenimiento realizado\n"
                     "3. Ver kilometrajes y ultimo mantenimiento\n"
                     "4. Ver historial de mantenimientos\n"
                     "0. Salir\nSeleccione una opcion: ", opcion)) {
        if (opcion == "0") return 0;
        if (opcion == "3") {
            std::cout << "\nKilometrajes y ultimo mantenimiento\n";
            if (control.cantidadRegistros == 0) std::cout << "No hay kilometrajes registrados. Puede agregarlos con la opcion 1.\n";
            for (int i = 0; i < control.cantidadRegistros; ++i) {
                mostrarRegistro(control.registros[i]);
            }
        } else if (opcion == "4") {
            std::cout << "\nHistorial de mantenimientos\n";
            if (control.cantidadServicios == 0) std::cout << "No hay mantenimientos en el historial. Puede registrar uno con la opcion 2.\n";
            for (int i = 0; i < control.cantidadServicios; ++i) {
                mostrarServicio(control.historial[i]);
            }
        } else if (opcion == "1" || opcion == "2") {
            std::cout << "Puede escribir V, v o /volver en cualquier pregunta para volver al menu sin guardar.\n";
            ControlMantenimiento nuevo = control;
            bool valido = false;
            EstadoEntrada entrada;
            RegistroMantenimiento registro;
            ServicioMantenimiento servicio;
            if (opcion == "1") {
                entrada = pedirRegistro(control, registro);
                if (entrada == EstadoEntrada::Leida) {
                    valido = registrarKilometraje(nuevo, catalogo, registro.unidad, registro.kmActual,
                        registro.kmUltimoMantenimiento, registro.intervaloKm, error);
                }
            } else {
                entrada = pedirServicio(servicio);
                if (entrada == EstadoEntrada::Leida) valido = registrarServicio(nuevo, servicio, error);
            }
            // Cancelar termina la operacion antes de modificar o guardar datos.
            if (entrada == EstadoEntrada::Cancelada) {
                std::cout << "Operacion cancelada. No se cambiaron datos ni archivos.\n";
                continue;
            }
            if (entrada == EstadoEntrada::Invalida) {
                continue;
            }
            if (valido && guardarMantenimiento(carpeta, nuevo, error)) {
                control = nuevo;
                if (opcion == "1") {
                    std::cout << "Kilometraje guardado para el camion " << registro.unidad << ".\n";
                    mostrarRegistro(registro);
                } else {
                    std::cout << "Mantenimiento registrado: servicio " << servicio.codigoServicio
                              << " para el camion " << servicio.unidad << ".\n";
                    mostrarServicio(servicio);
                }
            } else std::cout << "No se registro la operacion: " << error << '\n';
        } else std::cout << "Opcion no reconocida. Escriba 1, 2, 3, 4 o 0 para salir.\n";
    }
    return 0;
}

#ifndef SIN_MAIN_MANTENIMIENTO
int main(int argc, char* argv[]) { return menuMantenimiento(argc, argv); }
#endif
