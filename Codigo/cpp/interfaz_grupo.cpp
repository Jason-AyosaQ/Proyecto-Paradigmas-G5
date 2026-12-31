#define MANTENIMIENTO_SIN_MAIN
#define PROGRAMA_GRUPO_SIN_MAIN
#include "interfaz_mantenimiento.cpp"
#include "4.1.1-4.1.7 y Adicionales - Gestion del grupo.cpp"
#include "consola_procesos.h"

namespace escritorio {
using interfaz::px;
using interfaz::ancho;
using interfaz::utf8;
using interfaz::textoDe;
enum { NAVEGAR = 500, TABLA_DATOS = 600, LENGUAJE, INICIAR, ENVIAR, TERMINAR,
       SALIDA, RESPUESTA, EJEMPLO, RECARGAR_DATOS, ABRIR_CPP, ABRIR_HS, ABRIR_PL,
       PESTANA_CPP, PESTANA_HS, PESTANA_PL, AYUDA, HISTORIAL_CONSOLA,
       REFERENCIA, LISTA_HISTORIAL, USAR_HISTORIAL, CODIGOS };
const wchar_t* secciones[] = {L"Resumen", L"Puntos", L"Conexiones", L"Camiones",
    L"Pedidos", L"Combustible", L"Mantenimiento", L"Consola", L"Rutas y costos", L"Riesgo sanitario", L"Reportes"};
const char* archivos[] = {"", "puntos.csv", "conexiones.csv", "unidades.csv",
    "pedidos.csv", "combustible.csv"};
const wchar_t* cabeceras[][8] = {
    {L"Archivo", L"Registros", L"Contenido"},
    {L"Codigo", L"Nombre del lugar", L"Tipo de punto", L"Zona", L"Dias sin recojo"},
    {L"Origen", L"Destino", L"Distancia (km)", L"Tiempo (min)", L"Estado"},
    {L"Codigo", L"Tipo de camion", L"Capacidad (kg)", L"Combustible (S/ por km)", L"Disponibilidad", L"Especialidad"},
    {L"Codigo", L"Origen", L"Destino", L"Carga (kg)", L"Prioridad", L"Estado", L"Camion", L"Residuo"},
    {L"Camion", L"Capacidad del tanque (L)", L"Combustible actual (L)", L"Consumo (L/km)"}
};
const int columnas[] = {3, 5, 5, 6, 8, 4};
struct Ventana {
    HWND principal = nullptr, tabla = nullptr, mantenimiento = nullptr;
    HWND navegacion[11] = {}, selector = nullptr, iniciar = nullptr, enviar = nullptr;
    HWND terminar = nullptr, salida = nullptr, respuesta = nullptr, ejemplo = nullptr;
    HWND recargar = nullptr, cpp = nullptr, haskell = nullptr, prolog = nullptr, estado = nullptr;
    HWND lenguajes[3] = {}, ayuda = nullptr, historial = nullptr, referencia = nullptr;
    HWND listaHistorial = nullptr, usarHistorial = nullptr, codigos = nullptr;
    HFONT monoespaciada = nullptr;
    HBRUSH terminal = nullptr;
    RECT cajaTerminal = {}, cajaAyuda = {};
    std::wstring datos, codigo, aviso;
    int pagina = 0, limiteEntrada = 0, posicionHistorial = -1;
    bool enCurso = false, viendoHistorial = false, todosLosCodigos = false;
    std::vector<std::wstring> entradas[3];
    std::wstring borrador;
    std::string incompleto;
    consola::Sesion sesion;
};
Ventana vista;

std::wstring padre(const std::wstring& ruta) { return ruta.substr(0, ruta.find_last_of(L"\\/")); }
std::wstring entorno(const wchar_t* nombre) {
    DWORD n = GetEnvironmentVariableW(nombre, nullptr, 0);
    if (!n) return L"";
    std::wstring valor(n, L'\0');
    GetEnvironmentVariableW(nombre, &valor[0], n); valor.pop_back(); return valor;
}
std::wstring herramienta(const wchar_t* variable, const wchar_t* nombre) {
    std::wstring ruta = entorno(variable);
    if (!ruta.empty()) return ruta;
    wchar_t encontrada[32768] = {};
    if (SearchPathW(nullptr, nombre, nullptr, 32768, encontrada, nullptr)) return encontrada;
    return L"";
}
void estado(const std::wstring& texto) {
    vista.aviso = texto; SetWindowTextW(vista.estado, texto.c_str());
}
HWND crear(const wchar_t* clase, const wchar_t* texto, DWORD estilo, int id) {
    return interfaz::control(vista.principal, clase, texto, estilo, id, 0, 0, 0, 0);
}
HWND boton(const wchar_t* texto, int id) { return crear(L"BUTTON", texto, BS_OWNERDRAW | WS_TABSTOP, id); }

// Lee para mostrar; registrar y guardar siguen a cargo de las funciones C++ recibidas.
bool leerTabla(const std::wstring& nombre, std::vector<std::vector<std::string>>& filas) {
    std::ifstream entrada(utf8(nombre));
    if (!entrada) return false;
    std::string linea;
    std::getline(entrada, linea);
    while (std::getline(entrada, linea)) {
        if (!ProgramaGrupo::limpiarTexto(linea).empty()) filas.push_back(ProgramaGrupo::dividirCSV(linea));
    }
    return !entrada.bad();
}
void filaTabla(int indice, const std::vector<std::string>& campos) {
    for (size_t i = 0; i < campos.size(); ++i) {
        std::wstring valor = ancho(campos[i]);
        if (i == 0) {
            LVITEMW item = {}; item.mask = LVIF_TEXT; item.iItem = indice;
            item.pszText = const_cast<wchar_t*>(valor.c_str()); ListView_InsertItem(vista.tabla, &item);
        } else ListView_SetItemText(vista.tabla, indice, static_cast<int>(i), const_cast<wchar_t*>(valor.c_str()));
    }
}
void cargarVista();
void distribuirVista();
void prepararVista();
void pintarVista(HDC dc, RECT r);
bool comandoVista(int id, int aviso);
void terminarConsultaVista();
void actualizarSeleccionVista();
bool hayFormularioVista();
HWND formularioVista();
HWND disenoBuscar();
void liberarVista();
void cargarPagina() { cargarVista(); }

int lenguajeActual() { return static_cast<int>(SendMessageW(vista.selector, CB_GETCURSEL, 0, 0)); }
const wchar_t* nombreLenguaje() {
    const wchar_t* nombres[] = {L"C++", L"Haskell", L"Prolog"};
    return nombres[lenguajeActual()];
}
std::wstring entradaActual() {
    std::wstring texto = textoDe(vista.salida);
    return texto.substr(static_cast<size_t>(vista.limiteEntrada));
}
void ponerEntrada(const std::wstring& texto) {
    SendMessageW(vista.salida, EM_SETSEL, vista.limiteEntrada, -1);
    SendMessageW(vista.salida, EM_REPLACESEL, FALSE, reinterpret_cast<LPARAM>(texto.c_str()));
    SendMessageW(vista.salida, EM_SCROLLCARET, 0, 0);
    SetFocus(vista.salida);
}
void actualizarHistorial() {
    SendMessageW(vista.listaHistorial, LB_RESETCONTENT, 0, 0);
    for (const auto& texto : vista.entradas[lenguajeActual()])
        SendMessageW(vista.listaHistorial, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(texto.c_str()));
    EnableWindow(vista.usarHistorial, vista.enCurso && !vista.entradas[lenguajeActual()].empty());
}

// La referencia muestra los codigos de los CSV; nunca los agrega ni los cambia.
std::wstring listaCodigos() {
    std::wstring texto;
    const wchar_t* nombres[] = {L"puntos.csv", L"unidades.csv", L"pedidos.csv"};
    const wchar_t* titulos[] = {L"Puntos", L"Camiones", L"Pedidos"};
    for (int i = 0; i < 3; ++i) {
        texto += std::wstring(titulos[i]) + L"\r\n";
        std::vector<std::vector<std::string>> filas;
        if (!leerTabla(nombres[i], filas)) { texto += L"No se pudo leer el archivo.\r\n\r\n"; continue; }
        if (filas.empty()) texto += L"Sin registros.\r\n";
        size_t cantidad = vista.todosLosCodigos ? filas.size() : (filas.size() < 2 ? filas.size() : 2);
        for (size_t j = 0; j < cantidad; ++j) {
            if (filas[j].empty()) continue;
            std::wstring codigo = ancho(filas[j][0]);
            if (lenguajeActual() == 2) CharLowerBuffW(&codigo[0], static_cast<DWORD>(codigo.size()));
            texto += codigo;
            if (filas[j].size() > 1) texto += L"  " + ancho(filas[j][1]);
            texto += L"\r\n";
        }
        if (cantidad < filas.size()) texto += L"Hay mas codigos: use Ver todos los codigos.\r\n";
        texto += L"\r\n";
    }
    return texto;
}
void ejemplo() {
    const wchar_t* textos[] = {
        L"REFERENCIA RAPIDA - C++\r\n\r\n"
        L"Escriba el numero del menu y pulse Enter.\r\n\r\n"
        L"1  Registrar puntos, conexiones, camiones y pedidos\r\n"
        L"2  Cerrar vias, asignar y entregar pedidos\r\n"
        L"3  Consultar registros\r\n4  Reporte general (4.1.7)\r\n"
        L"5  Funcionalidades adicionales\r\n0  Salir del menu principal\r\n\r\n",
        L"REFERENCIA RAPIDA - HASKELL\r\n\r\n"
        L"Escriba el numero del menu y pulse Enter.\r\n\r\n"
        L"1  Ver datos cargados\r\n2  Vecinos, rutas y costos\r\n"
        L"3  Reporte de pedidos\r\n4  Resumen de un pedido (4.2.7)\r\n"
        L"5  Mantenimiento, combustible y reciclaje\r\n0  Salir del menu principal\r\n\r\n"
        L"Ejemplo de resumen: 4, Enter, R02, Enter.\r\n\r\n",
        L"REFERENCIA RAPIDA - PROLOG\r\n\r\n"
        L"Escriba la consulta con punto final. El indicador ?- lo muestra Prolog.\r\n"
        L"Los codigos van en minuscula; las variables empiezan en mayuscula.\r\n\r\n"
        L"conectado(p01,p02,Km).\r\nalcanzable(p01,p08).\r\n"
        L"ruta_evitando(p01,p08,p02,Ruta).\r\npuede_atender(u02,r02).\r\n"
        L"pedidos_inaccesibles(Pedidos).\r\nrequiere_mantenimiento(Unidad,Km).\r\n"
        L"litros_faltantes(u02,120,Litros).\r\nevaluar_riesgo_sanitario(Punto,Dias).\r\n"
        L"camiones_compatibles(r02,Unidades).\r\n\r\n"
        L";  Pedir otra respuesta\r\ncargar_csv.  Recargar los archivos\r\n"
        L"halt.  Terminar la sesion\r\n\r\n"
    };
    std::wstring ayuda = textos[lenguajeActual()];
    ayuda += L"CODIGOS DISPONIBLES\r\n\r\n" + listaCodigos();
    SetWindowTextW(vista.referencia, ayuda.c_str());
    SetWindowTextW(vista.codigos, vista.todosLosCodigos ? L"Ver menos codigos" : L"Ver todos los codigos");
    SetWindowTextW(vista.ejemplo, L"Escribe en la terminal y pulsa Enter. Arriba/Abajo recupera respuestas anteriores.");
    actualizarHistorial();
}
void mostrarAyuda(bool historial) {
    vista.viendoHistorial = historial;
    ShowWindow(vista.referencia, historial ? SW_HIDE : SW_SHOW);
    ShowWindow(vista.codigos, historial ? SW_HIDE : SW_SHOW);
    ShowWindow(vista.listaHistorial, historial ? SW_SHOW : SW_HIDE);
    ShowWindow(vista.usarHistorial, historial ? SW_SHOW : SW_HIDE);
    actualizarHistorial();
    InvalidateRect(vista.ayuda, nullptr, TRUE); InvalidateRect(vista.historial, nullptr, TRUE);
}
void usarHistorial() {
    int fila = static_cast<int>(SendMessageW(vista.listaHistorial, LB_GETCURSEL, 0, 0));
    const auto& entradas = vista.entradas[lenguajeActual()];
    if (!vista.enCurso || fila < 0 || static_cast<size_t>(fila) >= entradas.size()) {
        estado(L"Seleccione una respuesta del historial y abra una sesion para recuperarla."); return;
    }
    ponerEntrada(entradas[fila]);
    estado(L"Respuesta recuperada. Revise el texto y pulse Enter para enviarlo.");
}
void recorrerHistorial(bool anterior) {
    const auto& entradas = vista.entradas[lenguajeActual()];
    if (entradas.empty() || !vista.enCurso) return;
    if (vista.posicionHistorial < 0) { vista.borrador = entradaActual(); vista.posicionHistorial = static_cast<int>(entradas.size()); }
    int siguiente = vista.posicionHistorial + (anterior ? -1 : 1);
    if (siguiente < 0 || siguiente > static_cast<int>(entradas.size())) return;
    vista.posicionHistorial = siguiente;
    ponerEntrada(siguiente == static_cast<int>(entradas.size()) ? vista.borrador : entradas[siguiente]);
}
void enviar();

// Solo se edita la respuesta al final. La salida anterior se puede seleccionar y copiar.
bool seleccionEditable(HWND ventana) {
    DWORD inicio = 0, fin = 0; SendMessageW(ventana, EM_GETSEL, reinterpret_cast<WPARAM>(&inicio), reinterpret_cast<LPARAM>(&fin));
    return vista.enCurso && inicio >= static_cast<DWORD>(vista.limiteEntrada);
}
LRESULT CALLBACK terminalProcedimiento(HWND ventana, UINT msj, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR) {
    if (msj == WM_GETDLGCODE) return DLGC_WANTARROWS | DLGC_WANTCHARS | DLGC_WANTALLKEYS;
    if (msj == WM_KEYDOWN) {
        if (w == VK_TAB) { SetFocus(vista.viendoHistorial ? vista.historial : vista.ayuda); return 0; }
        if (w == VK_RETURN) { enviar(); return 0; }
        if ((w == VK_UP || w == VK_DOWN) && seleccionEditable(ventana)) { recorrerHistorial(w == VK_UP); return 0; }
        if (w == VK_DELETE && !seleccionEditable(ventana)) return 0;
    }
    if (msj == WM_UNDO) return 0;
    if ((msj == WM_CUT || msj == WM_CLEAR) && !seleccionEditable(ventana)) return 0;
    if (msj == WM_PASTE || (msj == WM_CHAR && w >= 32)) {
        if (!vista.enCurso) return 0;
        if (!seleccionEditable(ventana)) SendMessageW(ventana, EM_SETSEL, -1, -1);
        if (entradaActual().size() >= 8192) return 0;
    }
    if (msj == WM_CHAR) {
        if (w == L'\r' || w == L'\n' || w == L'\t') return 0;
        if (w == VK_BACK) {
            DWORD inicio = 0, fin = 0; SendMessageW(ventana, EM_GETSEL, reinterpret_cast<WPARAM>(&inicio), reinterpret_cast<LPARAM>(&fin));
            if (!seleccionEditable(ventana) || (inicio == fin && inicio <= static_cast<DWORD>(vista.limiteEntrada))) return 0;
        }
    }
    return DefSubclassProc(ventana, msj, w, l);
}

void distribuir() { distribuirVista(); }

void mostrarPagina(int pagina) {
    if (interfaz::app.dialogo || hayFormularioVista()) { estado(L"Termine o cancele el formulario de mantenimiento antes de cambiar de seccion."); return; }
    if (pagina == 6 && vista.enCurso) { estado(L"Termine la sesion de consola antes de modificar el mantenimiento."); return; }
    terminarConsultaVista();
    if(pagina!=vista.pagina)SetWindowTextW(disenoBuscar(),L"");
    vista.pagina = pagina;
    if (pagina == 6 && !vista.mantenimiento) {
        std::string error;
        if (!interfaz::cargar(error)) { vista.pagina = 0; estado(ancho(error)); return; }
        interfaz::app.carpeta = vista.datos; interfaz::app.integrada = true;
        vista.mantenimiento = CreateWindowExW(WS_EX_CONTROLPARENT, L"MantenimientoG5", L"", WS_CHILD,
            0, 0, 1000, 720, vista.principal, nullptr, interfaz::app.instancia, nullptr);
    }
    bool consola = pagina == 7, datos = pagina != 6 && pagina != 7;
    ShowWindow(vista.tabla, datos ? SW_SHOW : SW_HIDE);
    for (HWND c : {vista.recargar,vista.cpp,vista.haskell,vista.prolog}) ShowWindow(c, SW_HIDE);
    for (HWND c : {vista.iniciar,vista.terminar,vista.salida,vista.ejemplo,vista.ayuda,vista.historial}) ShowWindow(c, consola ? SW_SHOW : SW_HIDE);
    for (HWND c : vista.lenguajes) ShowWindow(c, consola ? SW_SHOW : SW_HIDE);
    ShowWindow(vista.referencia, consola && !vista.viendoHistorial ? SW_SHOW : SW_HIDE);
    ShowWindow(vista.codigos, consola && !vista.viendoHistorial ? SW_SHOW : SW_HIDE);
    ShowWindow(vista.listaHistorial, consola && vista.viendoHistorial ? SW_SHOW : SW_HIDE);
    ShowWindow(vista.usarHistorial, consola && vista.viendoHistorial ? SW_SHOW : SW_HIDE);
    ShowWindow(vista.estado, pagina == 6 ? SW_HIDE : SW_SHOW);
    if (vista.mantenimiento) {
        ShowWindow(vista.mantenimiento, pagina == 6 ? SW_SHOW : SW_HIDE);
        if (pagina == 6) {
            std::string error;
            if (interfaz::cargar(error)) {
                if (interfaz::app.historial) { interfaz::app.historial = false; interfaz::mostrarHistorial(); }
                else interfaz::actualizarTabla();
                interfaz::mensaje(L"Datos recargados desde los CSV.");
            } else interfaz::mensaje(L"No se pudo recargar: " + ancho(error), true);
        }
    }
    if (datos) cargarPagina();
    if (consola) { ejemplo(); estado(vista.enCurso ? L"Escriba directamente en la terminal. Enter envia la respuesta." : L"Seleccione un lenguaje y pulse Abrir sesion."); }
    distribuir(); InvalidateRect(vista.principal, nullptr, TRUE);
}

// Conserva los caracteres UTF-8 que pudieran llegar repartidos en dos lecturas.
void agregarSalida(const std::string& bytes) {
    vista.incompleto += bytes;
    size_t fin = 0;
    while (fin < vista.incompleto.size()) {
        unsigned char c = static_cast<unsigned char>(vista.incompleto[fin]);
        size_t n = c < 128 ? 1 : (c < 224 ? 2 : (c < 240 ? 3 : 4));
        if (fin + n > vista.incompleto.size()) break;
        fin += n;
    }
    std::wstring texto = ancho(vista.incompleto.substr(0, fin)); vista.incompleto.erase(0, fin);
    std::wstring lineas;
    for (size_t i = 0; i < texto.size(); ++i) {
        if (texto[i] == L'\n' && (i == 0 || texto[i-1] != L'\r')) lineas += L'\r';
        lineas += texto[i];
    }
    if (lineas.empty()) return;
    int longitud = GetWindowTextLengthW(vista.salida);
    if (longitud > 900000) {
        int quitar = longitud - 450000;
        SendMessageW(vista.salida, EM_SETSEL, 0, quitar);
        SendMessageW(vista.salida, EM_REPLACESEL, FALSE, reinterpret_cast<LPARAM>(L""));
        vista.limiteEntrada -= quitar;
    }
    DWORD inicio = 0, finSeleccion = 0;
    SendMessageW(vista.salida, EM_GETSEL, reinterpret_cast<WPARAM>(&inicio), reinterpret_cast<LPARAM>(&finSeleccion));
    SendMessageW(vista.salida, EM_SETSEL, vista.limiteEntrada, vista.limiteEntrada);
    SendMessageW(vista.salida, EM_REPLACESEL, FALSE, reinterpret_cast<LPARAM>(lineas.c_str()));
    int anterior = vista.limiteEntrada;
    vista.limiteEntrada += static_cast<int>(lineas.size());
    SendMessageW(vista.salida, EM_SETSEL, inicio >= static_cast<DWORD>(anterior) ? inicio + lineas.size() : inicio,
                 finSeleccion >= static_cast<DWORD>(anterior) ? finSeleccion + lineas.size() : finSeleccion);
    SendMessageW(vista.salida, EM_EMPTYUNDOBUFFER, 0, 0);
    SendMessageW(vista.salida, EM_SCROLLCARET, 0, 0);
}
bool iniciarSesion() {
    if (interfaz::app.dialogo || hayFormularioVista() || vista.enCurso) { estado(L"Termine la operacion actual antes de abrir otra sesion."); return false; }
    int lenguaje = static_cast<int>(SendMessageW(vista.selector, CB_GETCURSEL, 0, 0));
    std::wstring ejecutable, error;
    std::vector<std::wstring> argumentos;
    for (int i = 1; i <= 4; ++i) {
        if (GetFileAttributesW((vista.datos + L"/" + ancho(archivos[i])).c_str()) == INVALID_FILE_ATTRIBUTES) {
            estado(L"Falta " + ancho(archivos[i]) + L" en la carpeta seleccionada. No se abrio la sesion."); return false;
        }
    }
    if (lenguaje == 0) ejecutable = vista.codigo + L"/cpp/build/programa_grupo.exe";
    else if (lenguaje == 1) {
        ejecutable = entorno(L"PP_HASKELL_EXE");
        if (ejecutable.empty()) {
            ejecutable = herramienta(L"PP_RUNGHC", L"runghc.exe");
            argumentos = consola::fuentesHaskell(vista.codigo + L"/haskell", true);
            argumentos.insert(argumentos.end(), {L"-Wall", L"-Werror", L"-i" + vista.codigo + L"/haskell", vista.codigo + L"/haskell/4.2.1-4.2.2, 4.2.6-4.2.7 y Adicionales - Analisis del grupo.hs"});
        }
    } else {
        ejecutable = herramienta(L"PP_SWIPL", L"swipl.exe");
        argumentos = {L"-q",L"-s",vista.codigo + L"/prolog/4.3.1-4.3.2, 4.3.4-4.3.5 y Adicionales - Consultas del grupo.pl",L"-g",
            L"set_prolog_flag(tty_control,false),set_stream(user_input,encoding(utf8)),set_stream(user_output,encoding(utf8)),set_stream(user_error,encoding(utf8)),cargar_csv"};
        std::wstring carpetaProlog=entorno(L"SWI_HOME_DIR");
        if(!carpetaProlog.empty()) argumentos.insert(argumentos.begin(),L"--home="+carpetaProlog);
    }
    if (ejecutable.empty()) { estado(lenguaje == 1 ? L"Falta runghc. Instale o seleccione GHC para usar Haskell." : L"Falta SWI-Prolog. Configure la herramienta instalada para usar las consultas."); return false; }
    SetEnvironmentVariableW(L"PP_DATOS", vista.datos.c_str());
    if (!vista.sesion.iniciar(ejecutable, argumentos, vista.datos, error)) { estado(error); return false; }
    vista.enCurso = true; vista.incompleto.clear(); vista.limiteEntrada = 0;
    vista.posicionHistorial = -1; vista.borrador.clear(); SetWindowTextW(vista.salida, L"");
    agregarSalida(lenguaje == 0 ? "C++ - programa del grupo\n" : (lenguaje == 1 ? "Haskell - programa del grupo\nPreparando el programa...\n" : "Prolog - consultas del grupo\nEscriba la consulta completa, terminada en punto.\n"));
    EnableWindow(vista.selector, FALSE); EnableWindow(vista.iniciar, FALSE); EnableWindow(vista.terminar, TRUE);
    ejemplo(); SetFocus(vista.salida); InvalidateRect(vista.principal, nullptr, TRUE);
    estado(L"Sesion abierta con la carpeta seleccionada. C++ guarda; Haskell y Prolog consultan."); return true;
}
void enviar() {
    std::wstring texto = entradaActual();
    if (texto.size() > 8192) { estado(L"La respuesta supera 8192 caracteres. Acortela antes de enviarla."); return; }
    if (!vista.enCurso || !vista.sesion.enviar(utf8(texto) + "\n")) { estado(L"No hay una sesion abierta que pueda recibir esa respuesta."); return; }
    SendMessageW(vista.salida, EM_SETSEL, -1, -1);
    SendMessageW(vista.salida, EM_REPLACESEL, FALSE, reinterpret_cast<LPARAM>(L"\r\n"));
    vista.limiteEntrada = GetWindowTextLengthW(vista.salida);
    SendMessageW(vista.salida, EM_EMPTYUNDOBUFFER, 0, 0);
    if (!texto.empty()) {
        auto& entradas = vista.entradas[lenguajeActual()];
        entradas.push_back(texto);
        if (entradas.size() > 100) entradas.erase(entradas.begin());
    }
    vista.posicionHistorial = -1; actualizarHistorial(); SetFocus(vista.salida);
}
void cerrarSesion() {
    vista.sesion.cerrar(); vista.enCurso = false; vista.incompleto.clear();
    EnableWindow(vista.selector, TRUE); EnableWindow(vista.iniciar, TRUE);
    EnableWindow(vista.terminar, FALSE); actualizarHistorial(); InvalidateRect(vista.principal, nullptr, TRUE);
}
void seleccionarLenguaje(int lenguaje) {
    if (lenguaje == lenguajeActual()) return;
    if (vista.enCurso) { estado(L"Termine la sesion con 0 o halt. antes de cambiar de lenguaje. Detener permite interrumpirla."); return; }
    SendMessageW(vista.selector, CB_SETCURSEL, lenguaje, 0);
    vista.posicionHistorial = -1; ejemplo();
    SetWindowTextW(vista.salida, L""); vista.limiteEntrada = 0; vista.incompleto.clear();
    estado(L"Pulse Abrir sesion para iniciar " + std::wstring(nombreLenguaje()) + L" con la carpeta seleccionada.");
    InvalidateRect(vista.principal, nullptr, TRUE);
    for (HWND c : vista.lenguajes) InvalidateRect(c, nullptr, TRUE);
}
void consultarSalida() {
    if (!vista.enCurso) return;
    std::string nuevos = vista.sesion.leer(); agregarSalida(nuevos);
    if (!vista.sesion.activa() && nuevos.size() < 65536) {
        DWORD codigo = vista.sesion.codigoSalida(); cerrarSesion();
        agregarSalida("\n[Sesion terminada. Codigo de salida: " + std::to_string(codigo) + "]\n");
        estado(codigo == 0 ? L"Sesion terminada. Las tablas se recargan al abrir cada seccion." : L"El programa termino con un error. Revise el mensaje de la consola.");
    }
}
bool confirmarCierre() {
    if (!vista.enCurso) return true;
    return MessageBoxW(vista.principal, L"Hay una sesion abierta. Use 0 en el menu principal o halt. en Prolog para terminar normalmente.\n\nInterrumpir durante un guardado puede dejar archivos incompletos. Desea interrumpir la sesion?", L"Cerrar sesion", MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) == IDYES;
}
#include "interfaz_vistas.h"

void pintar() {
    PAINTSTRUCT p; HDC dc = BeginPaint(vista.principal, &p);
    RECT r; GetClientRect(vista.principal, &r); pintarVista(dc, r);
    EndPaint(vista.principal, &p);
}
LRESULT CALLBACK procedimiento(HWND ventana, UINT msj, WPARAM w, LPARAM l) {
    if (msj == WM_CREATE) {
        vista.principal = ventana;
        for (int i=0;i<11;++i) vista.navegacion[i] = boton(secciones[i],NAVEGAR+i);
        SetWindowTextW(vista.navegacion[1], L"Puntos y conexiones");
        vista.tabla=crear(WC_LISTVIEWW,L"Datos del grupo",LVS_REPORT|LVS_SINGLESEL|WS_BORDER|WS_TABSTOP,TABLA_DATOS);
        ListView_SetExtendedListViewStyle(vista.tabla,LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER|LVS_EX_LABELTIP);
        ListView_SetBkColor(vista.tabla,interfaz::FONDO); ListView_SetTextBkColor(vista.tabla,interfaz::FONDO); ListView_SetTextColor(vista.tabla,interfaz::TEXTO);
        SetWindowSubclass(vista.tabla,interfaz::tablaProcedimiento,1,0);
        vista.recargar=boton(L"Recargar CSV",RECARGAR_DATOS);
        vista.cpp=boton(L"Registrar o modificar",ABRIR_CPP); vista.haskell=boton(L"Rutas y reportes",ABRIR_HS); vista.prolog=boton(L"Consultas Prolog",ABRIR_PL);
        vista.selector=crear(L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_TABSTOP,LENGUAJE);
        for (const wchar_t* nombre : {L"C++ - menu del grupo",L"Haskell - menu del grupo",L"Prolog - consultas"}) SendMessageW(vista.selector,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(nombre));
        SendMessageW(vista.selector,CB_SETCURSEL,0,0);
        ShowWindow(vista.selector, SW_HIDE);
        const wchar_t* nombres[] = {L"C++", L"Haskell", L"Prolog"};
        for (int i = 0; i < 3; ++i) vista.lenguajes[i] = boton(nombres[i], PESTANA_CPP + i);
        vista.iniciar=boton(L"Abrir sesion",INICIAR); vista.terminar=boton(L"Detener",TERMINAR);
        vista.salida=crear(L"EDIT",L"",ES_MULTILINE|ES_AUTOVSCROLL|WS_VSCROLL|WS_TABSTOP|ES_WANTRETURN,SALIDA);
        SendMessageW(vista.salida,EM_SETLIMITTEXT,1000000,0);
        vista.monoespaciada = CreateFontW(-px(18), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, FIXED_PITCH, L"Consolas");
        SendMessageW(vista.salida, WM_SETFONT, reinterpret_cast<WPARAM>(vista.monoespaciada), TRUE);
        vista.terminal = CreateSolidBrush(RGB(5, 15, 26));
        SetWindowSubclass(vista.salida, terminalProcedimiento, 1, 0);
        vista.respuesta = vista.salida;
        vista.ejemplo=crear(L"STATIC",L"",SS_LEFT,EJEMPLO);
        vista.ayuda = boton(L"Ayuda", AYUDA); vista.historial = boton(L"Historial", HISTORIAL_CONSOLA);
        vista.referencia = crear(L"EDIT",L"",ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL|WS_VSCROLL,REFERENCIA);
        SendMessageW(vista.referencia, EM_SETLIMITTEXT, 1000000, 0);
        vista.listaHistorial = crear(L"LISTBOX",L"",LBS_NOTIFY|WS_VSCROLL|WS_HSCROLL|WS_TABSTOP|LBS_NOINTEGRALHEIGHT,LISTA_HISTORIAL);
        SendMessageW(vista.listaHistorial, LB_SETHORIZONTALEXTENT, px(1400), 0);
        vista.usarHistorial = boton(L"Recuperar sin ejecutar", USAR_HISTORIAL);
        vista.codigos = boton(L"Ver todos los codigos", CODIGOS);
        vista.estado=crear(L"STATIC",L"",SS_LEFT,0);
        EnableWindow(vista.terminar,FALSE);
        prepararVista();mostrarPagina(0);SetTimer(ventana,1,50,nullptr);return 0;
    }
    if (msj == WM_SIZE) { distribuir();InvalidateRect(ventana,nullptr,TRUE);return 0; }
    if (msj == WM_PRINTCLIENT) { RECT r;GetClientRect(ventana,&r);pintarVista(reinterpret_cast<HDC>(w),r);return 0; }
    if (msj == WM_PAINT) { pintar();return 0; }
    if (msj == WM_ERASEBKGND) return 1;
    if (msj == WM_TIMER) { consultarSalida();consultarVista();return 0; }
    if (msj == WM_CTLCOLORSTATIC || msj == WM_CTLCOLOREDIT || msj == WM_CTLCOLORLISTBOX) {
        if (reinterpret_cast<HWND>(l) == vista.salida) {
            HDC dc = reinterpret_cast<HDC>(w); SetTextColor(dc, interfaz::TEXTO); SetBkColor(dc, RGB(5, 15, 26));
            return reinterpret_cast<LRESULT>(vista.terminal);
        }
        return interfaz::colores(msj,w,l);
    }
    if (msj == WM_NOTIFY) {
        NMHDR* n = reinterpret_cast<NMHDR*>(l);
        if (n->hwndFrom == vista.tabla || n->hwndFrom == diseno.secundaria) {
            if (n->code == NM_CUSTOMDRAW) return pintarTablaVista(reinterpret_cast<NMLVCUSTOMDRAW*>(l));
            if (n->code == LVN_ITEMCHANGED) actualizarSeleccionVista();
        }
    }
    if (msj == WM_MEASUREITEM) { reinterpret_cast<MEASUREITEMSTRUCT*>(l)->itemHeight=px(30);return TRUE; }
    if (msj == WM_DRAWITEM) { dibujarBotonVista(*reinterpret_cast<DRAWITEMSTRUCT*>(l)); return TRUE; }
    if (msj == WM_GETMINMAXINFO) { reinterpret_cast<MINMAXINFO*>(l)->ptMinTrackSize={px(1220),px(700)};return 0; }
    if (msj == WM_COMMAND) {
        int id=LOWORD(w);
        if (comandoVista(id, HIWORD(w))) return 0;
        if (id>=NAVEGAR && id<NAVEGAR+11) mostrarPagina(id-NAVEGAR);
        if (id==RECARGAR_DATOS) { cargarPagina();distribuir();InvalidateRect(ventana,nullptr,TRUE); }
        if (id==INICIAR) iniciarSesion();
        if (id==ENVIAR) enviar();
        if (id==TERMINAR && confirmarCierre()) { cerrarSesion();estado(L"Sesion cerrada."); }
        if (id==LENGUAJE && HIWORD(w)==CBN_SELCHANGE) ejemplo();
        if (id>=PESTANA_CPP && id<=PESTANA_PL) seleccionarLenguaje(id-PESTANA_CPP);
        if (id==AYUDA || id==HISTORIAL_CONSOLA) mostrarAyuda(id==HISTORIAL_CONSOLA);
        if (id==CODIGOS) { vista.todosLosCodigos=!vista.todosLosCodigos; ejemplo(); }
        if (id==USAR_HISTORIAL || (id==LISTA_HISTORIAL && HIWORD(w)==LBN_DBLCLK)) usarHistorial();
        if (id==ABRIR_CPP || id==ABRIR_HS || id==ABRIR_PL) {
            mostrarPagina(7);
            if (!vista.enCurso) { seleccionarLenguaje(id-ABRIR_CPP);ejemplo();iniciarSesion(); }
            else estado(L"Ya hay una sesion abierta. Terminela antes de abrir otro programa.");
        }
        return 0;
    }
    if (msj == WM_CLOSE) {
        if (interfaz::app.dialogo || hayFormularioVista()) { SetFocus(interfaz::app.dialogo ? interfaz::app.dialogo : formularioVista());return 0; }
        if (confirmarCierre()) { cerrarSesion();DestroyWindow(ventana); } return 0;
    }
    if (msj == WM_DESTROY) {
        KillTimer(ventana,1);vista.sesion.cerrar();liberarVista();
        if (vista.monoespaciada) DeleteObject(vista.monoespaciada);
        if (vista.terminal) DeleteObject(vista.terminal);
        PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(ventana,msj,w,l);
}
void preparar(HINSTANCE instancia) {
    interfaz::preparar(instancia);
    DeleteObject(interfaz::app.normal);DeleteObject(interfaz::app.negrita);
    interfaz::app.normal=CreateFontW(-px(18),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
    interfaz::app.negrita=CreateFontW(-px(18),0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
    WNDCLASSW clase = {};clase.hInstance=instancia;clase.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    clase.hIcon=LoadIconW(nullptr,IDI_APPLICATION);clase.lpszClassName=L"ProyectoG5";clase.lpfnWndProc=procedimiento;
    RegisterClassW(&clase);
}
}

#ifndef INTERFAZ_GRUPO_SIN_MAIN
int WINAPI wWinMain(HINSTANCE instancia,HINSTANCE,PWSTR,int mostrar) {
    using namespace escritorio;
    SetProcessDPIAware();
    int cantidad=0; LPWSTR* argumentos=CommandLineToArgvW(GetCommandLineW(),&cantidad);
    std::wstring solicitada=cantidad==2 ? argumentos[1] : L"";LocalFree(argumentos);
    if (cantidad>2 || !interfaz::elegirCarpeta(solicitada)) {
        MessageBoxW(nullptr,L"No se encontro la carpeta de datos.",L"Proyecto G5",MB_OK|MB_ICONERROR);return 1;
    }
    wchar_t ruta[32768]={};GetCurrentDirectoryW(32768,ruta);vista.datos=ruta;
    GetModuleFileNameW(nullptr,ruta,32768);vista.codigo=padre(padre(padre(ruta)));
    preparar(instancia);
    RECT area;SystemParametersInfoW(SPI_GETWORKAREA,0,&area,0);
    int ancho=px(1480),alto=px(900);
    if (ancho>area.right-area.left) ancho=area.right-area.left;
    if (alto>area.bottom-area.top) alto=area.bottom-area.top;
    HWND ventana=CreateWindowExW(WS_EX_CONTROLPARENT,L"ProyectoG5",L"Proyecto Paradigmas G5",WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,CW_USEDEFAULT,ancho,alto,nullptr,nullptr,instancia,nullptr);
    if (!ventana) { interfaz::liberar();return 1; }
    ShowWindow(ventana,mostrar);UpdateWindow(ventana);
    MSG msj;int resultado;
    while ((resultado=GetMessageW(&msj,nullptr,0,0))>0) {
        if (msj.message==WM_KEYDOWN && msj.wParam==VK_RETURN && GetFocus()==vista.respuesta) { enviar();continue; }
        HWND destino=interfaz::app.dialogo ? interfaz::app.dialogo : (formularioVista() ? formularioVista() : ventana);
        if (!IsDialogMessageW(destino,&msj)) { TranslateMessage(&msj);DispatchMessageW(&msj); }
    }
    interfaz::liberar();return resultado<0 ? 1 : 0;
}
#endif
