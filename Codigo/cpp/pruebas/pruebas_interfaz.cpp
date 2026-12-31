#define MANTENIMIENTO_SIN_MAIN
#include "../interfaz_mantenimiento.cpp"
#include <fstream>
#include <iostream>
#include <iterator>
#include <cstdlib>

using namespace interfaz;
static int comprobaciones = 0;
static void comprobar(bool condicion, const char* nombre) {
    if (!condicion) { std::cerr << "FALLO: " << nombre << '\n'; std::exit(1); }
    ++comprobaciones;
}
static std::string archivo(const char* ruta) {
    std::ifstream entrada(ruta, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(entrada), std::istreambuf_iterator<char>());
}
static void escribir(const char* ruta, const std::string& texto) {
    std::ofstream salida(ruta, std::ios::binary); salida << texto;
}
static void unidad(const wchar_t* codigo) {
    LRESULT i = SendMessageW(app.campos[0], CB_FINDSTRINGEXACT, -1, reinterpret_cast<LPARAM>(codigo));
    comprobar(i != CB_ERR, "camion presente en el selector");
    SendMessageW(app.campos[0], CB_SETCURSEL, i, 0);
    SendMessageW(app.dialogo, WM_COMMAND, MAKEWPARAM(UNIDAD, CBN_SELCHANGE), 0);
}
static void servicio(const wchar_t* codigo, const wchar_t* camion, const wchar_t* fecha,
                     const wchar_t* km, const wchar_t* descripcion) {
    abrirFormulario(true); unidad(camion);
    SetWindowTextW(app.campos[4], codigo); SetWindowTextW(app.campos[5], fecha);
    SetWindowTextW(app.campos[1], km); SetWindowTextW(app.campos[6], descripcion);
}
static void rechazarSinCambiar(const char* nombre) {
    std::string antes = archivo("mantenimiento.csv"), historial = archivo("historial_mantenimiento.csv");
    ControlMantenimiento memoria = app.control;
    comprobar(!guardarFormulario(), nombre);
    comprobar(app.dialogo && !textoDe(app.errorFormulario).empty(), "error concreto visible y formulario abierto");
    comprobar(archivo("mantenimiento.csv") == antes && archivo("historial_mantenimiento.csv") == historial, "rechazo conserva los archivos");
    comprobar(app.control.cantidadServicios == memoria.cantidadServicios &&
        app.control.cantidadRegistros == memoria.cantidadRegistros &&
        app.control.registros[indice("U02")].kmActual == memoria.registros[indice("U02")].kmActual &&
        app.control.registros[indice("U02")].kmUltimoMantenimiento == memoria.registros[indice("U02")].kmUltimoMantenimiento,
        "rechazo conserva la memoria");
    cerrarFormulario();
}
int wmain(int argc, wchar_t* argv[]) {
    comprobar(argc == 2, "carpeta de pruebas indicada");
    comprobar(SetCurrentDirectoryW(argv[1]) != FALSE, "carpeta de pruebas abierta");
    escribir("unidades.csv", "codigo,tipo,capacidad_kg,costo_km,estado,especialidad\nU01,Compactador,5000,4.5,ocupada,domiciliario\nU02,Baranda,3000,3.2,disponible,reciclable\nU03,Volquete,6000,5.8,disponible,desmonte\nU04,Compactador,7368,4.5,disponible,domiciliario\n");
    escribir("mantenimiento.csv", "unidad,km_actual,km_ultimo_mantenimiento,intervalo_km\nU01,12000,10000,5000\nU02,45200,40000,5000\nU03,68000,60000,5000\n");
    escribir("historial_mantenimiento.csv", "codigo_servicio,unidad,fecha,kilometraje,descripcion\n");
    const std::string catalogo = archivo("unidades.csv");
    std::string error;
    comprobar(cargar(error), "carga los ejemplos del anexo");
    preparar(GetModuleHandleW(nullptr));
    HWND ventana = CreateWindowExW(WS_EX_CONTROLPARENT, L"MantenimientoG5", L"Pruebas", WS_OVERLAPPEDWINDOW,
        0, 0, 1200, 760, nullptr, nullptr, app.instancia, nullptr);
    comprobar(ventana != nullptr && ListView_GetItemCount(app.tabla) == 4, "tabla incluye tambien camiones sin registro");
    comprobar(pendiente(app.control.registros[1]) && pendiente(app.control.registros[2]) && !pendiente(app.control.registros[0]), "anexo: dos pendientes y uno al dia");
    abrirFormulario(false); unidad(L"U02");
    comprobar(!IsWindowEnabled(app.campos[2]) && !IsWindowEnabled(app.campos[3]), "conserva ultimo mantenimiento e intervalo existentes");
    cerrarFormulario();

    // Cancela desde cada campo y por las tres salidas del formulario.
    for (int modo = 0; modo < 2; ++modo) {
        int campos[] = {0, 1, 2, 3, 4, 5, 6};
        for (int campo : campos) {
            if ((modo == 0 && campo > 3) || (modo == 1 && (campo == 2 || campo == 3))) continue;
            for (int salida = 0; salida < 3; ++salida) {
                std::string antes = archivo("mantenimiento.csv"), hist = archivo("historial_mantenimiento.csv");
                abrirFormulario(modo == 1); unidad(modo == 1 ? L"U02" : L"U04");
                if (campo != 0) SetWindowTextW(app.campos[campo], L"Texto aún sin guardar");
                SetFocus(app.campos[campo]);
                if (salida == 0) SendMessageW(app.dialogo, WM_COMMAND, CANCELAR, 0);
                else if (salida == 1) SendMessageW(app.dialogo, WM_CLOSE, 0, 0);
                else {
                    MSG escape = {}; escape.hwnd = app.campos[campo]; escape.message = WM_KEYDOWN; escape.wParam = VK_ESCAPE;
                    IsDialogMessageW(app.dialogo, &escape);
                }
                comprobar(!app.dialogo && IsWindowEnabled(ventana), "cancelar, cerrar y Escape vuelven a la lista");
                comprobar(archivo("mantenimiento.csv") == antes && archivo("historial_mantenimiento.csv") == hist && app.control.cantidadServicios == 0 && app.control.cantidadRegistros == 3,
                    "cancelar en cada campo conserva memoria y archivos");
            }
        }
    }
    abrirFormulario(false); unidad(L"U02"); SetWindowTextW(app.campos[1], L"45000"); rechazarSinCambiar("rechaza odometro menor");
    abrirFormulario(false); unidad(L"U02"); SetWindowTextW(app.campos[1], L"NaN"); rechazarSinCambiar("rechaza numero no finito");
    abrirFormulario(false); unidad(L"U04"); SetWindowTextW(app.campos[1], L"0"); SetWindowTextW(app.campos[2], L"0"); SetWindowTextW(app.campos[3], L"0");
    rechazarSinCambiar("rechaza intervalo cero");
    abrirFormulario(false); unidad(L"U04"); SetWindowTextW(app.campos[1], L"0"); SetWindowTextW(app.campos[2], L"0"); SetWindowTextW(app.campos[3], L"5000");
    comprobar(guardarFormulario() && app.control.registros[indice("U04")].kmActual == 0, "acepta cero y crea registro");
    abrirFormulario(false); unidad(L"U04"); SetWindowTextW(app.campos[1], L"5000");
    comprobar(guardarFormulario() && pendiente(app.control.registros[indice("U04")]), "intervalo exacto es pendiente");
    servicio(L"S1", L"U02", L"2026-02-30", L"45200", L"Aceite"); rechazarSinCambiar("rechaza fecha inexistente");
    servicio(L"S1", L"U02", L"2026-11-13", L"45201", L"Aceite"); rechazarSinCambiar("rechaza servicio mayor al odometro");
    servicio(L"S1", L"U02", L"2026-11-13", L"45200", L""); rechazarSinCambiar("rechaza descripcion vacia");
    servicio(L"S1", L"U02", L"2026-11-13", L"45200", L"Cambio de aceite, revisión de \"filtros\" y piñón");
    comprobar(guardarFormulario(), "guarda servicio con tildes, comas y comillas");
    comprobar(app.control.cantidadServicios == 1 && app.control.registros[indice("U02")].kmUltimoMantenimiento == 45200 &&
        !pendiente(app.control.registros[indice("U02")]), "servicio actualiza ultimo kilometraje y pendiente");
    comprobar(cargar(error) && app.control.cantidadServicios == 1 && app.control.historial[0].descripcion ==
        utf8(L"Cambio de aceite, revisión de \"filtros\" y piñón"), "recarga conserva historial y Unicode exacto");
    servicio(L"S1", L"U02", L"2026-11-13", L"45200", L"Repetido"); rechazarSinCambiar("rechaza codigo repetido");
    CreateDirectoryW(L"historial_mantenimiento.csv.tmp", nullptr);
    servicio(L"S2", L"U02", L"2026-11-13", L"45200", L"No guardar"); rechazarSinCambiar("fallo de escritura conserva datos");
    RemoveDirectoryW(L"historial_mantenimiento.csv.tmp");
    mostrarHistorial(); comprobar(app.historial && ListView_GetItemCount(app.tabla) == 1, "tabla de historial muestra el servicio guardado");
    mostrarHistorial(); comprobar(!app.historial && ListView_GetItemCount(app.tabla) == 4, "vuelve a los camiones");
    std::string registros = archivo("mantenimiento.csv");
    escribir("mantenimiento.csv", "CSV incorrecto\n");
    comprobar(!cargar(error) && app.control.cantidadServicios == 1 && app.control.cantidadRegistros == 4, "recarga invalida conserva memoria");
    escribir("mantenimiento.csv", registros);
    comprobar(archivo("unidades.csv") == catalogo, "no cambia disponibilidad ni catalogo");
    comprobar(GetFileAttributesW(L"mantenimiento.csv.tmp") == INVALID_FILE_ATTRIBUTES &&
        GetFileAttributesW(L"mantenimiento.csv.bak") == INVALID_FILE_ATTRIBUTES &&
        GetFileAttributesW(L"historial_mantenimiento.csv.tmp") == INVALID_FILE_ATTRIBUTES &&
        GetFileAttributesW(L"historial_mantenimiento.csv.bak") == INVALID_FILE_ATTRIBUTES, "no deja temporales ni respaldos despues de guardar");
    std::wstring descripcionLarga(5000, L'ñ');
    servicio(L"S_LARGO", L"U02", L"2026-11-13", L"45200", descripcionLarga.c_str());
    comprobar(textoDe(app.campos[6]) == descripcionLarga, "el formulario no recorta las descripciones largas");
    cerrarFormulario();
    comprobar(archivo("mantenimiento.csv") == registros && app.control.cantidadServicios == 1, "cancelar el texto largo conserva los registros");
    DestroyWindow(ventana); liberar();
    std::cout << "Interfaz: " << comprobaciones << " comprobaciones aprobadas.\n";
}
