// Autor: Jason Ayosa
#include "Adicional - Mantenimiento.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <cmath>
#include <cstdio>
#include <cerrno>

static bool rechazar(std::string& error, const std::string& mensaje) {
    error = mensaje;
    return false;
}

// Trata como cero el residuo de los decimales, sin redondear los kilometrajes.
double saldoMantenimiento(double actual, double ultimo, double intervalo) {
    if (actual == ultimo) return intervalo;
    double saldo = intervalo - (actual - ultimo);
    double margen = actual * 0.000000000000001 + ultimo * 0.000000000000001
                    + intervalo * 0.000000000000001;
    if (saldo >= -margen && saldo <= margen) return 0;
    return saldo;
}

static bool codigoValido(const std::string& codigo) {
    if (codigo.empty()) return false;
    for (char letra : codigo) {
        if (!((letra >= 'a' && letra <= 'z') || (letra >= 'A' && letra <= 'Z') ||
              (letra >= '0' && letra <= '9') || letra == '_' || letra == '-')) return false;
    }
    return true;
}

static bool existeUnidad(const CatalogoUnidades& catalogo, const std::string& codigo) {
    for (int i = 0; i < catalogo.cantidad; ++i)
        if (catalogo.codigos[i] == codigo) return true;
    return false;
}

static int indiceRegistro(const ControlMantenimiento& control, const std::string& unidad) {
    for (int i = 0; i < control.cantidadRegistros; ++i)
        if (control.registros[i].unidad == unidad) return i;
    return -1;
}

bool leerNumeroKm(const std::string& texto, double& numero) {
    if (texto.empty()) return false;
    std::istringstream entrada(texto);
    entrada >> numero;
    if (entrada.fail() || !std::isfinite(numero) || numero < 0) return false;
    entrada >> std::ws;
    return entrada.eof();
}

// Separa campos y acepta comas y comillas dentro de textos entrecomillados.
static bool leerFila(const std::string& linea, std::string campos[], int& cantidad) {
    cantidad = 0;
    std::string campo;
    bool comillas = false;
    bool cerrado = false;
    for (std::size_t i = 0; i < linea.size(); ++i) {
        char c = linea[i];
        if (comillas) {
            if (c == '"') {
                if (i + 1 < linea.size() && linea[i + 1] == '"') { campo += '"'; ++i; }
                else { comillas = false; cerrado = true; }
            } else campo += c;
        } else if (c == ',') {
            if (cantidad >= 16) return false;
            campos[cantidad++] = campo;
            campo.clear();
            cerrado = false;
        } else if (c == '"' && campo.empty() && !cerrado) comillas = true;
        else if (cerrado || c == '"') return false;
        else campo += c;
    }
    if (comillas || cantidad >= 16) return false;
    campos[cantidad++] = campo;
    return true;
}

static bool siguienteLinea(std::ifstream& archivo, std::string& linea) {
    if (!std::getline(archivo, linea)) return false;
    if (!linea.empty() && linea.back() == '\r') linea.pop_back();
    return true;
}

// Distingue un archivo ausente de uno que no se puede abrir por otro motivo.
static int estadoArchivo(const std::string& ruta) {
    errno = 0;
    std::FILE* archivo = std::fopen(ruta.c_str(), "rb");
    if (archivo) { std::fclose(archivo); return 0; }
    return errno == ENOENT ? 1 : -1;
}

bool catalogoDesdeUnidades(const Unidad unidades[], int cantidad,
                          CatalogoUnidades& catalogo, std::string& error) {
    if (cantidad < 0 || cantidad > MAX_CAMIONES) return rechazar(error, "Cantidad de unidades invalida.");
    CatalogoUnidades nuevo;
    for (int i = 0; i < cantidad; ++i) {
        if (!codigoValido(unidades[i].codigo) || existeUnidad(nuevo, unidades[i].codigo))
            return rechazar(error, "Codigo de unidad invalido o repetido.");
        nuevo.codigos[nuevo.cantidad++] = unidades[i].codigo;
    }
    catalogo = nuevo;
    error.clear();
    return true;
}

// Solo toma los codigos del catalogo del grupo; no modifica unidades.csv.
bool cargarCatalogo(const std::string& archivo, CatalogoUnidades& catalogo, std::string& error) {
    std::ifstream entrada(archivo);
    std::string linea, campos[16];
    int cantidad = 0;
    if (!siguienteLinea(entrada, linea) || !leerFila(linea, campos, cantidad) || campos[0] != "codigo")
        return rechazar(error, "No se pudo leer unidades.csv con primera columna codigo.");
    const int columnas = cantidad;
    CatalogoUnidades nuevo;
    while (siguienteLinea(entrada, linea)) {
        if (!leerFila(linea, campos, cantidad) || cantidad != columnas ||
            !codigoValido(campos[0]) || existeUnidad(nuevo, campos[0]) || nuevo.cantidad == MAX_CAMIONES)
            return rechazar(error, "Fila invalida o codigo repetido en unidades.csv.");
        nuevo.codigos[nuevo.cantidad++] = campos[0];
    }
    if (entrada.bad()) return rechazar(error, "Error al leer unidades.csv.");
    catalogo = nuevo;
    error.clear();
    return true;
}

// Valida todos los valores antes de agregar o actualizar el kilometraje.
bool registrarKilometraje(ControlMantenimiento& control, const CatalogoUnidades& catalogo,
                          const std::string& unidad, double actual, double ultimo,
                          double intervalo, std::string& error) {
    if (!existeUnidad(catalogo, unidad)) return rechazar(error, "El codigo del camion no esta en el catalogo de unidades. Revise el codigo ingresado.");
    if (!std::isfinite(actual) || !std::isfinite(ultimo) || !std::isfinite(intervalo) ||
        ultimo < 0 || actual < ultimo || intervalo <= 0)
        return rechazar(error, "Los kilometrajes deben ser numeros finitos y no negativos; el ultimo mantenimiento no puede superar el kilometraje actual y el intervalo debe ser mayor que 0 km.");
    int indice = indiceRegistro(control, unidad);
    if (indice >= 0) {
        const RegistroMantenimiento& anterior = control.registros[indice];
        if (actual < anterior.kmActual || ultimo != anterior.kmUltimoMantenimiento || intervalo != anterior.intervaloKm)
            return rechazar(error, "El kilometraje actual no puede ser menor que el ya registrado. El ultimo mantenimiento se cambia con la opcion 2 y el intervalo se conserva.");
    } else if (control.cantidadRegistros == MAX_CAMIONES) return rechazar(error, "No hay espacio para mas registros.");
    else indice = control.cantidadRegistros++;
    control.registros[indice] = {unidad, actual, ultimo, intervalo};
    error.clear();
    return true;
}

static bool fechaValida(const std::string& fecha) {
    if (fecha.size() != 10 || fecha[4] != '-' || fecha[7] != '-') return false;
    int valores[3] = {0, 0, 0};
    int parte = 0;
    for (std::size_t i = 0; i < fecha.size(); ++i) {
        if (i == 4 || i == 7) ++parte;
        else if (fecha[i] < '0' || fecha[i] > '9') return false;
        else valores[parte] = valores[parte] * 10 + fecha[i] - '0';
    }
    int anio = valores[0], mes = valores[1], dia = valores[2];
    if (anio == 0 || mes < 1 || mes > 12) return false;
    int dias[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    if (anio % 400 == 0 || (anio % 4 == 0 && anio % 100 != 0)) dias[1] = 29;
    return dia >= 1 && dia <= dias[mes - 1];
}

static bool servicioValido(const ServicioMantenimiento& servicio, std::string& error) {
    bool tieneTexto = false;
    for (char c : servicio.descripcion) if (c != ' ' && c != '\t') tieneTexto = true;
    if (!codigoValido(servicio.codigoServicio))
        return rechazar(error, "El codigo del servicio no puede estar vacio: use letras sin tildes, numeros, guion o guion bajo, sin espacios.");
    if (!codigoValido(servicio.unidad))
        return rechazar(error, "El codigo del camion no puede estar vacio ni contener espacios: use el codigo del catalogo de unidades.");
    if (!fechaValida(servicio.fecha))
        return rechazar(error, "La fecha debe existir en el calendario y escribirse como ano-mes-dia (AAAA-MM-DD); por ejemplo: 2026-11-13.");
    if (!tieneTexto || servicio.descripcion.find_first_of("\r\n") != std::string::npos)
        return rechazar(error, "La descripcion debe explicar el mantenimiento en una sola linea; no puede quedar vacia ni contener solo espacios.");
    if (!std::isfinite(servicio.kilometraje) || servicio.kilometraje < 0)
        return rechazar(error, "El kilometraje del mantenimiento debe ser un numero finito mayor o igual que 0 km.");
    return true;
}

// El servicio conserva el evento y fija el punto de partida del siguiente intervalo.
bool registrarServicio(ControlMantenimiento& control, const ServicioMantenimiento& servicio,
                       std::string& error) {
    int indice = indiceRegistro(control, servicio.unidad);
    if (indice < 0) return rechazar(error, "El camion no tiene un registro de kilometraje. Revise su codigo o registre primero sus kilometrajes con la opcion 1.");
    if (!servicioValido(servicio, error)) return false;
    if (control.cantidadServicios == MAX_SERVICIOS) return rechazar(error, "No hay espacio para mas servicios.");
    const RegistroMantenimiento& registro = control.registros[indice];
    if (servicio.kilometraje < registro.kmUltimoMantenimiento || servicio.kilometraje > registro.kmActual)
        return rechazar(error, "El kilometraje del mantenimiento no puede ser menor que el del ultimo mantenimiento ni mayor que el kilometraje actual del camion.");
    for (int i = 0; i < control.cantidadServicios; ++i) {
        const ServicioMantenimiento& anterior = control.historial[i];
        if (anterior.codigoServicio == servicio.codigoServicio) return rechazar(error, "Ese codigo del servicio ya esta en el historial. Use otro codigo para el nuevo mantenimiento.");
        if (anterior.unidad == servicio.unidad && (servicio.fecha < anterior.fecha || servicio.kilometraje < anterior.kilometraje))
            return rechazar(error, "La fecha y el kilometraje no pueden ser anteriores a los de un mantenimiento ya registrado para ese camion.");
    }
    control.historial.push_back(servicio);
    ++control.cantidadServicios;
    control.registros[indice].kmUltimoMantenimiento = servicio.kilometraje;
    error.clear();
    return true;
}

// Una carga invalida deja intactos los datos que ya estaban en memoria.
bool cargarMantenimiento(const std::string& carpeta, const CatalogoUnidades& catalogo,
                         ControlMantenimiento& control, std::string& error) {
    for (const std::string& nombre : {"mantenimiento.csv", "historial_mantenimiento.csv"}) {
        if (estadoArchivo(carpeta + "/" + nombre + ".bak") != 1)
            return rechazar(error, "Hay respaldos pendientes de revisar o no se puede comprobar su ausencia.");
    }
    std::ifstream registros(carpeta + "/mantenimiento.csv");
    std::ifstream historial(carpeta + "/historial_mantenimiento.csv");
    std::string linea, campos[16];
    int cantidad = 0;
    if (!registros.is_open() && !historial.is_open()) {
        // Solo se inicia vacio cuando no existen ambos archivos.
        if (estadoArchivo(carpeta + "/mantenimiento.csv") != 1 || estadoArchivo(carpeta + "/historial_mantenimiento.csv") != 1)
            return rechazar(error, "No se pueden abrir los CSV existentes.");
        control = ControlMantenimiento{};
        error.clear();
        return true;
    }
    if (!siguienteLinea(registros, linea) || linea != "unidad,km_actual,km_ultimo_mantenimiento,intervalo_km")
        return rechazar(error, "Cabecera de mantenimiento.csv invalida o archivo ausente.");
    ControlMantenimiento nuevo;
    while (siguienteLinea(registros, linea)) {
        double actual = 0, ultimo = 0, intervalo = 0;
        if (!leerFila(linea, campos, cantidad) || cantidad != 4 || indiceRegistro(nuevo, campos[0]) >= 0 ||
            !leerNumeroKm(campos[1], actual) || !leerNumeroKm(campos[2], ultimo) || !leerNumeroKm(campos[3], intervalo) ||
            !registrarKilometraje(nuevo, catalogo, campos[0], actual, ultimo, intervalo, error))
            return rechazar(error, "Registro invalido en mantenimiento.csv.");
    }
    if (!siguienteLinea(historial, linea) || linea != "codigo_servicio,unidad,fecha,kilometraje,descripcion")
        return rechazar(error, "Cabecera de historial_mantenimiento.csv invalida o archivo ausente.");
    while (siguienteLinea(historial, linea)) {
        double km = 0;
        if (!leerFila(linea, campos, cantidad) || cantidad != 5 || !leerNumeroKm(campos[3], km))
            return rechazar(error, "Fila invalida en historial_mantenimiento.csv.");
        ServicioMantenimiento servicio{campos[0],campos[1],campos[2],km,campos[4]};
        int indice = indiceRegistro(nuevo, servicio.unidad);
        if (indice < 0 || !servicioValido(servicio, error) || nuevo.cantidadServicios == MAX_SERVICIOS ||
            km > nuevo.registros[indice].kmUltimoMantenimiento)
            return rechazar(error, "Historial incompatible con los kilometrajes.");
        for (int i = 0; i < nuevo.cantidadServicios; ++i) {
            const ServicioMantenimiento& anterior = nuevo.historial[i];
            if (anterior.codigoServicio == servicio.codigoServicio ||
                (anterior.unidad == servicio.unidad && (servicio.fecha < anterior.fecha || km < anterior.kilometraje)))
                return rechazar(error, "Historial repetido o fuera de orden.");
        }
        nuevo.historial.push_back(servicio);
        ++nuevo.cantidadServicios;
    }
    for (int i = 0; i < nuevo.cantidadRegistros; ++i) {
        double ultimo = -1;
        for (int j = 0; j < nuevo.cantidadServicios; ++j)
            if (nuevo.historial[j].unidad == nuevo.registros[i].unidad) ultimo = nuevo.historial[j].kilometraje;
        if (ultimo >= 0 && ultimo != nuevo.registros[i].kmUltimoMantenimiento)
            return rechazar(error, "El ultimo servicio del historial no coincide con el registro.");
    }
    if (registros.bad() || historial.bad()) return rechazar(error, "Error al leer los CSV.");
    control = nuevo;
    error.clear();
    return true;
}

static std::string textoCSV(const std::string& texto) {
    std::string salida = "\"";
    for (char c : texto) { if (c == '"') salida += '"'; salida += c; }
    return salida + '"';
}

// Escribe primero copias nuevas; si falla el reemplazo, recupera las anteriores.
bool guardarMantenimiento(const std::string& carpeta, const ControlMantenimiento& control,
                          std::string& error) {
    std::string rutas[2] = {carpeta + "/mantenimiento.csv", carpeta + "/historial_mantenimiento.csv"};
    bool anteriores[2] = {false, false};
    for (int i = 0; i < 2; ++i) {
        if (estadoArchivo(rutas[i] + ".bak") != 1) return rechazar(error, "Existe un respaldo .bak o no se puede revisar su ausencia.");
        int estado = estadoArchivo(rutas[i]);
        if (estado == -1) return rechazar(error, "No se puede abrir un CSV existente.");
        anteriores[i] = estado == 0;
    }
    std::ofstream registros(rutas[0] + ".tmp");
    std::ofstream historial(rutas[1] + ".tmp");
    registros << "unidad,km_actual,km_ultimo_mantenimiento,intervalo_km\n" << std::setprecision(17);
    for (int i = 0; i < control.cantidadRegistros; ++i) {
        const RegistroMantenimiento& r = control.registros[i];
        registros << r.unidad << ',' << r.kmActual << ',' << r.kmUltimoMantenimiento << ',' << r.intervaloKm << '\n';
    }
    historial << "codigo_servicio,unidad,fecha,kilometraje,descripcion\n" << std::setprecision(17);
    for (int i = 0; i < control.cantidadServicios; ++i) {
        const ServicioMantenimiento& s = control.historial[i];
        historial << s.codigoServicio << ',' << s.unidad << ',' << s.fecha << ',' << s.kilometraje << ',' << textoCSV(s.descripcion) << '\n';
    }
    registros.close(); historial.close();
    if (!registros || !historial) {
        std::remove((rutas[0] + ".tmp").c_str()); std::remove((rutas[1] + ".tmp").c_str());
        return rechazar(error, "No se pudieron escribir los dos CSV; no se reemplazaron los originales.");
    }
    for (int i = 0; i < 2; ++i) {
        if (anteriores[i] && std::rename(rutas[i].c_str(), (rutas[i] + ".bak").c_str()) != 0) {
            for (int j = 0; j < i; ++j) if (anteriores[j]) std::rename((rutas[j] + ".bak").c_str(), rutas[j].c_str());
            std::remove((rutas[0] + ".tmp").c_str()); std::remove((rutas[1] + ".tmp").c_str());
            return rechazar(error, "No se pudieron respaldar los originales.");
        }
    }
    for (int i = 0; i < 2; ++i) {
        if (std::rename((rutas[i] + ".tmp").c_str(), rutas[i].c_str()) != 0) {
            for (int j = 0; j < i; ++j) std::remove(rutas[j].c_str());
            for (int j = 0; j < 2; ++j) {
                if (anteriores[j]) std::rename((rutas[j] + ".bak").c_str(), rutas[j].c_str());
                std::remove((rutas[j] + ".tmp").c_str());
            }
            return rechazar(error, "Fallo el reemplazo de los CSV; revise los respaldos si el disco no responde.");
        }
    }
    for (int i = 0; i < 2; ++i) if (anteriores[i]) std::remove((rutas[i] + ".bak").c_str());
    error.clear();
    return true;
}
