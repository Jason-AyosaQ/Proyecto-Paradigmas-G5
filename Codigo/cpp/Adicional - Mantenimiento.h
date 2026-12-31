// Autor: Jason Ayosa
#ifndef MANTENIMIENTO_H
#define MANTENIMIENTO_H

#include "4.1.4 - Gestion de estados.h"
#include <string>
#include <vector>

// El control guarda kilometrajes y servicios, sin cambiar la disponibilidad.
const int MAX_CAMIONES = 200;
const int MAX_SERVICIOS = 2000;
struct CatalogoUnidades {
    std::string codigos[MAX_CAMIONES];
    int cantidad = 0;
};
struct RegistroMantenimiento {
    std::string unidad;
    double kmActual;
    double kmUltimoMantenimiento;
    double intervaloKm;
};
struct ServicioMantenimiento {
    std::string codigoServicio;
    std::string unidad;
    std::string fecha;
    double kilometraje;
    std::string descripcion;
};
struct ControlMantenimiento {
    RegistroMantenimiento registros[MAX_CAMIONES];
    int cantidadRegistros = 0;
    std::vector<ServicioMantenimiento> historial;
    int cantidadServicios = 0;
};

bool catalogoDesdeUnidades(const Unidad unidades[], int cantidad,
                          CatalogoUnidades& catalogo, std::string& error);
bool cargarCatalogo(const std::string& archivo, CatalogoUnidades& catalogo,
                   std::string& error);
bool registrarKilometraje(ControlMantenimiento& control, const CatalogoUnidades& catalogo,
                          const std::string& unidad, double actual, double ultimo,
                          double intervalo, std::string& error);
bool registrarServicio(ControlMantenimiento& control, const ServicioMantenimiento& servicio,
                       std::string& error);
bool cargarMantenimiento(const std::string& carpeta, const CatalogoUnidades& catalogo,
                         ControlMantenimiento& control, std::string& error);
bool guardarMantenimiento(const std::string& carpeta, const ControlMantenimiento& control,
                          std::string& error);
bool leerNumeroKm(const std::string& texto, double& numero);
double saldoMantenimiento(double actual, double ultimo, double intervalo);

#endif
