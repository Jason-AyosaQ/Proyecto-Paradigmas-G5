#include "../Adicional - Mantenimiento.h"
#include "../Adicional - Mantenimiento.h"
#include <fstream>
#include <iostream>
#include <limits>

static int pruebas = 0;
static int fallos = 0;

static void comprobar(const std::string& caso, bool condicion) {
    ++pruebas;
    std::cout << (condicion ? "OK: " : "FALLO: ") << caso << '\n';
    if (!condicion) ++fallos;
}

// Compara todos los campos para comprobar que un rechazo no altere otros registros.
static bool iguales(const ControlMantenimiento& a, const ControlMantenimiento& b) {
    if (a.cantidadRegistros != b.cantidadRegistros || a.cantidadServicios != b.cantidadServicios) return false;
    for (int i = 0; i < a.cantidadRegistros; ++i) {
        const RegistroMantenimiento& x = a.registros[i];
        const RegistroMantenimiento& y = b.registros[i];
        if (x.unidad != y.unidad || x.kmActual != y.kmActual || x.kmUltimoMantenimiento != y.kmUltimoMantenimiento || x.intervaloKm != y.intervaloKm) return false;
    }
    for (int i = 0; i < a.cantidadServicios; ++i) {
        const ServicioMantenimiento& x = a.historial[i];
        const ServicioMantenimiento& y = b.historial[i];
        if (x.codigoServicio != y.codigoServicio || x.unidad != y.unidad || x.fecha != y.fecha || x.kilometraje != y.kilometraje || x.descripcion != y.descripcion) return false;
    }
    return true;
}

static std::string leerArchivo(const std::string& ruta) {
    std::ifstream archivo(ruta);
    std::string linea, texto;
    while (std::getline(archivo, linea)) texto += linea + '\n';
    return texto;
}

static void escribirArchivo(const std::string& ruta, const std::string& texto) {
    std::ofstream archivo(ruta);
    archivo << texto;
}

int main(int argc, char* argv[]) {
    if (argc != 2) { std::cerr << "Indique la carpeta de pruebas.\n"; return 1; }
    std::string carpeta = argv[1], error;
    Unidad unidades[] = {{"U1",5000,EstadoUnidad::Disponible}, {"U2",5000,EstadoUnidad::Ocupada}, {"U3",5000,EstadoUnidad::Disponible}, {"U4",5000,EstadoUnidad::Disponible}};
    CatalogoUnidades catalogo;
    comprobar("reutiliza los codigos de Unidad", catalogoDesdeUnidades(unidades, 4, catalogo, error));
    escribirArchivo(carpeta + "/unidades.csv", "codigo,tipo,capacidad,costo_km,estado\nU1,camion,5000,2,disponible\nU2,camion,5000,2,ocupada\nU3,camion,5000,2,disponible\nU4,camion,5000,2,disponible\n");
    std::string unidadesAntes = leerArchivo(carpeta + "/unidades.csv");
    comprobar("carga catalogo desde CSV", cargarCatalogo(carpeta + "/unidades.csv", catalogo, error) && catalogo.cantidad == 4);
    ControlMantenimiento control;
    comprobar("anexo U1", registrarKilometraje(control,catalogo,"U1",12000,10000,5000,error));
    comprobar("anexo U2 ocupada admite kilometraje", registrarKilometraje(control,catalogo,"U2",45200,40000,5000,error));
    comprobar("anexo U3", registrarKilometraje(control,catalogo,"U3",68000,60000,5000,error));
    comprobar("guarda ejemplo inicial", guardarMantenimiento(carpeta + "/antes",control,error));
    ControlMantenimiento cargado;
    comprobar("recarga exacta de los dos CSV", cargarMantenimiento(carpeta + "/antes",catalogo,cargado,error) && iguales(control,cargado));
    ControlMantenimiento anterior = control;
    comprobar("unidad inexistente no cambia datos", !registrarKilometraje(control,catalogo,"U9",100,0,5000,error) && iguales(control,anterior));
    comprobar("kilometraje negativo no cambia datos", !registrarKilometraje(control,catalogo,"U4",-1,0,5000,error) && iguales(control,anterior));
    comprobar("ultimo mayor al actual no cambia datos", !registrarKilometraje(control,catalogo,"U4",10,20,5000,error) && iguales(control,anterior));
    comprobar("intervalo cero no cambia datos", !registrarKilometraje(control,catalogo,"U4",100,0,0,error) && iguales(control,anterior));
    comprobar("intervalo negativo no cambia datos", !registrarKilometraje(control,catalogo,"U4",100,0,-1,error) && iguales(control,anterior));
    comprobar("NaN no cambia datos", !registrarKilometraje(control,catalogo,"U4",std::numeric_limits<double>::quiet_NaN(),0,5000,error) && iguales(control,anterior));
    comprobar("infinito no cambia datos", !registrarKilometraje(control,catalogo,"U4",100,0,std::numeric_limits<double>::infinity(),error) && iguales(control,anterior));
    comprobar("odometro no retrocede", !registrarKilometraje(control,catalogo,"U2",45000,40000,5000,error) && iguales(control,anterior));
    comprobar("no altera ultimo sin servicio", !registrarKilometraje(control,catalogo,"U2",45200,45000,5000,error) && iguales(control,anterior));
    comprobar("servicio de unidad inexistente", !registrarServicio(control,{"S0","U9","2026-11-12",10,"Revision"},error) && iguales(control,anterior));
    comprobar("fecha imposible", !registrarServicio(control,{"S0","U2","2026-02-29",45200,"Revision"},error) && iguales(control,anterior));
    comprobar("fecha sin formato", !registrarServicio(control,{"S0","U2","12/11/2026",45200,"Revision"},error) && iguales(control,anterior));
    comprobar("descripcion vacia", !registrarServicio(control,{"S0","U2","2026-11-12",45200,"  "},error) && iguales(control,anterior));
    comprobar("kilometraje de servicio futuro", !registrarServicio(control,{"S0","U2","2026-11-12",50000,"Revision"},error) && iguales(control,anterior));
    comprobar("kilometraje de servicio anterior", !registrarServicio(control,{"S0","U2","2026-11-12",39000,"Revision"},error) && iguales(control,anterior));
    comprobar("servicio U2 conserva evento y reinicia intervalo", registrarServicio(control,{"S1","U2","2026-11-12",45200,"Aceite, filtro y \"revision\""},error) && control.cantidadServicios == 1 && control.registros[1].kmUltimoMantenimiento == 45200);
    anterior = control;
    comprobar("codigo de servicio repetido", !registrarServicio(control,{"S1","U1","2026-11-12",12000,"Revision"},error) && iguales(control,anterior));
    comprobar("servicio fuera de orden de fechas", !registrarServicio(control,{"S2","U2","2026-11-11",45200,"Revision"},error) && iguales(control,anterior));
    comprobar("guarda despues del servicio", guardarMantenimiento(carpeta + "/despues",control,error));
    comprobar("recarga conserva comas comillas e historial", cargarMantenimiento(carpeta + "/despues",catalogo,cargado,error) && iguales(control,cargado));
    comprobar("guardar sobre archivos previos", guardarMantenimiento(carpeta + "/despues",cargado,error) && cargarMantenimiento(carpeta + "/despues",catalogo,cargado,error) && iguales(control,cargado));
    comprobar("disponibilidad y unidades.csv intactos", unidades[0].estado == EstadoUnidad::Disponible && unidades[1].estado == EstadoUnidad::Ocupada && unidadesAntes == leerArchivo(carpeta + "/unidades.csv"));
    comprobar("intervalo exacto se registra", registrarKilometraje(control,catalogo,"U4",5000,0,5000,error) && guardarMantenimiento(carpeta + "/limite",control,error));
    anterior = control;
    escribirArchivo(carpeta + "/errores/mantenimiento.csv", "unidad,km_actual,km_ultimo_mantenimiento,intervalo_km\nU1,10,0,0\n");
    escribirArchivo(carpeta + "/errores/historial_mantenimiento.csv", "codigo_servicio,unidad,fecha,kilometraje,descripcion\n");
    comprobar("CSV invalido conserva memoria", !cargarMantenimiento(carpeta + "/errores",catalogo,control,error) && iguales(control,anterior));
    escribirArchivo(carpeta + "/errores/mantenimiento.csv", "unidad,km_actual,km_ultimo_mantenimiento,intervalo_km\nU1,10,0,5000\nU1,20,0,5000\n");
    comprobar("CSV con unidad repetida conserva memoria", !cargarMantenimiento(carpeta + "/errores",catalogo,control,error) && iguales(control,anterior));
    escribirArchivo(carpeta + "/errores/mantenimiento.csv", "unidad,km_actual,km_ultimo_mantenimiento,intervalo_km\nU1,10,0,5000\n");
    escribirArchivo(carpeta + "/errores/historial_mantenimiento.csv", "codigo_servicio,unidad,fecha,kilometraje,descripcion\nS9,U1,2026-11-12,10,Revision\n");
    comprobar("historial incompatible conserva memoria", !cargarMantenimiento(carpeta + "/errores",catalogo,control,error) && iguales(control,anterior));
    comprobar("error al guardar no cambia memoria", !guardarMantenimiento(carpeta + "/no_existe",control,error) && iguales(control,anterior));
    std::string registroAntes = leerArchivo(carpeta + "/antes/mantenimiento.csv");
    std::string historialAntes = leerArchivo(carpeta + "/antes/historial_mantenimiento.csv");
    escribirArchivo(carpeta + "/fallo_guardado/mantenimiento.csv",registroAntes);
    escribirArchivo(carpeta + "/fallo_guardado/historial_mantenimiento.csv",historialAntes);
    comprobar("fallo del segundo CSV conserva ambos originales", !guardarMantenimiento(carpeta + "/fallo_guardado",control,error) &&
        leerArchivo(carpeta + "/fallo_guardado/mantenimiento.csv") == registroAntes &&
        leerArchivo(carpeta + "/fallo_guardado/historial_mantenimiento.csv") == historialAntes && iguales(control,anterior));
    double numero = 0;
    comprobar("numero con texto rechazado", !leerNumeroKm("12 km",numero));
    comprobar("numero no finito rechazado", !leerNumeroKm("nan",numero));
    comprobar("kilometrajes decimales", leerNumeroKm("12000.25",numero) && numero == 12000.25);
    ControlMantenimiento conHistorial = anterior;
    comprobar("nuevo odometro y segundo servicio conservan historial", registrarKilometraje(conHistorial,catalogo,"U2",45300,45200,5000,error) && registrarServicio(conHistorial,{"S2","U2","2026-11-13",45300,"Segunda revision"},error) && conHistorial.cantidadServicios == 2 && conHistorial.historial[0].codigoServicio == "S1" && guardarMantenimiento(carpeta + "/historial",conHistorial,error) && cargarMantenimiento(carpeta + "/historial",catalogo,cargado,error) && iguales(conHistorial,cargado));
    std::cout << "TOTAL: " << pruebas - fallos << '/' << pruebas << " comprobaciones aprobadas.\n";
    return fallos == 0 ? 0 : 1;
}
