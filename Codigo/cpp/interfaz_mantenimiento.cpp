#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <shellapi.h>
#include <sstream>
#include <iomanip>
#include "Adicional - Mantenimiento.h"

namespace interfaz {
const COLORREF FONDO = RGB(9, 22, 39), PANEL = RGB(17, 36, 57);
const COLORREF CAMPO = RGB(27, 48, 72), TEXTO = RGB(231, 239, 248);
const COLORREF SUAVE = RGB(161, 181, 202), CELESTE = RGB(69, 222, 230);
const COLORREF AMBAR = RGB(255, 195, 106);
enum { KM = 101, SERVICIO, HISTORIAL, RECARGAR, TABLA, CERRAR_HISTORIAL,
       UNIDAD = 201, ACTUAL, ULTIMO, INTERVALO, CODIGO, FECHA, DESCRIPCION,
       CONTROL_VISTA=130, HISTORIAL_VISTA, FILTRO_HISTORIAL, BUSCAR_HISTORIAL,
       GUARDAR = IDOK, CANCELAR = IDCANCEL };

struct Aplicacion {
    HINSTANCE instancia = nullptr;
    HWND ventana = nullptr, tabla = nullptr, dialogo = nullptr;
    HWND botonKm = nullptr, botonServicio = nullptr, botonHistorial = nullptr;
    HWND botonRecargar = nullptr, aviso = nullptr, errorFormulario = nullptr;
    HWND tabControl=nullptr,tabHistorial=nullptr,filtroHistorial=nullptr,buscarHistorial=nullptr;
    HWND campos[7] = {};
    CatalogoUnidades catalogo;
    ControlMantenimiento control;
    std::wstring carpeta;
    std::wstring mensaje;
    bool servicio = false, historial = false, fallo = false, integrada = false;
    int escala = 96;
    HFONT normal = nullptr, titulo = nullptr, grande = nullptr, negrita = nullptr;
    HBRUSH fondo = nullptr, panel = nullptr, campo = nullptr;
    HIMAGELIST filas = nullptr;
};
Aplicacion app;

int px(int valor) { return MulDiv(valor, app.escala, 96); }
std::wstring ancho(const std::string& texto) {
    if (texto.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, texto.c_str(), -1, nullptr, 0);
    if (!n) return L"Texto UTF-8 no válido";
    std::wstring resultado(n, L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, texto.c_str(), -1, &resultado[0], n);
    resultado.pop_back();
    return resultado;
}
std::string utf8(const std::wstring& texto) {
    if (texto.empty()) return "";
    int n = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, texto.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (!n) return "";
    std::string resultado(n, '\0');
    WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, texto.c_str(), -1, &resultado[0], n, nullptr, nullptr);
    resultado.pop_back();
    return resultado;
}
std::wstring textoDe(HWND control) {
    int n = GetWindowTextLengthW(control);
    std::wstring texto(n + 1, L'\0');
    GetWindowTextW(control, &texto[0], n + 1);
    texto.resize(n);
    return texto;
}
std::wstring numero(double valor) {
    std::ostringstream texto;
    texto << std::setprecision(12) << valor;
    return ancho(texto.str());
}
int indice(const std::string& unidad) {
    for (int i = 0; i < app.control.cantidadRegistros; ++i)
        if (app.control.registros[i].unidad == unidad) return i;
    return -1;
}
bool pendiente(const RegistroMantenimiento& r) {
    return saldoMantenimiento(r.kmActual, r.kmUltimoMantenimiento, r.intervaloKm) <= 0;
}
HWND control(HWND padre, const wchar_t* clase, const std::wstring& texto, DWORD estilo,
             int id, int x, int y, int w, int h) {
    HWND ventana = CreateWindowExW(0, clase, texto.c_str(), WS_CHILD | WS_VISIBLE | estilo,
        px(x), px(y), px(w), px(h), padre, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), app.instancia, nullptr);
    SendMessageW(ventana, WM_SETFONT, reinterpret_cast<WPARAM>(app.normal), TRUE);
    return ventana;
}
HWND boton(HWND padre, const wchar_t* texto, int id, int x, int y, int w, int h) {
    return control(padre, L"BUTTON", texto, BS_OWNERDRAW | WS_TABSTOP, id, x, y, w, h);
}
void dibujarTexto(HDC dc, const std::wstring& texto, RECT caja, HFONT fuente, COLORREF color,
                  UINT formato = DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS) {
    HGDIOBJ anterior = SelectObject(dc, fuente);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);
    DrawTextW(dc, texto.c_str(), -1, &caja, formato);
    SelectObject(dc, anterior);
}
void bloque(HDC dc, RECT caja, COLORREF color) {
    HBRUSH brocha = CreateSolidBrush(color);
    FillRect(dc, &caja, brocha);
    DeleteObject(brocha);
}
void dibujarBoton(const DRAWITEMSTRUCT& d) {
    bool primario = d.CtlID == GUARDAR || d.CtlID == SERVICIO || (d.CtlID==CONTROL_VISTA&&!app.historial) || (d.CtlID==HISTORIAL_VISTA&&app.historial);
    COLORREF relleno = primario ? CELESTE : CAMPO;
    if (d.itemState & ODS_DISABLED) relleno = CAMPO;
    if (d.itemState & ODS_SELECTED) relleno = RGB(46, 152, 173);
    bloque(d.hDC,d.rcItem,FONDO);
    HBRUSH brocha=CreateSolidBrush(relleno);HPEN lapiz=CreatePen(PS_SOLID,1,primario?CELESTE:RGB(62,108,137));
    HGDIOBJ b=SelectObject(d.hDC,brocha),p=SelectObject(d.hDC,lapiz);RoundRect(d.hDC,d.rcItem.left,d.rcItem.top,d.rcItem.right,d.rcItem.bottom,px(8),px(8));SelectObject(d.hDC,b);SelectObject(d.hDC,p);DeleteObject(brocha);DeleteObject(lapiz);
    RECT texto = d.rcItem;
    InflateRect(&texto, -px(9), 0);
    dibujarTexto(d.hDC, textoDe(d.hwndItem), texto, app.negrita,
                  d.itemState & ODS_DISABLED ? SUAVE : (primario ? FONDO : TEXTO), DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    if (d.itemState & ODS_FOCUS) {
        RECT foco = d.rcItem;
        InflateRect(&foco, -3, -3);
        DrawFocusRect(d.hDC, &foco);
    }
}

// La tabla usa las mismas unidades del catálogo, incluso si aún no tienen kilometraje.
void actualizarTabla() {
    ListView_DeleteAllItems(app.tabla);
    for (int i = 0; i < app.catalogo.cantidad; ++i) {
        std::wstring codigo = ancho(app.catalogo.codigos[i]);
        LVITEMW item = {};
        item.mask = LVIF_TEXT;
        item.iItem = i;
        item.pszText = &codigo[0];
        ListView_InsertItem(app.tabla, &item);
        int pos = indice(app.catalogo.codigos[i]);
        std::wstring valores[4] = {L"Sin información", L"Sin información", L"Sin información", L"Sin registro"};
        if (pos >= 0) {
            const RegistroMantenimiento& r = app.control.registros[pos];
            valores[0] = numero(r.kmActual) + L" km";
            valores[1] = numero(r.kmUltimoMantenimiento) + L" km";
            valores[2] = numero(r.intervaloKm) + L" km";
            valores[3] = pendiente(r) ? L"Pendiente" : L"Al día";
        }
        for (int j = 0; j < 4; ++j) ListView_SetItemText(app.tabla, i, j + 1, &valores[j][0]);
    }
    if (app.catalogo.cantidad) ListView_SetItemState(app.tabla, 0, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
    InvalidateRect(app.ventana, nullptr, FALSE);
}
void mensaje(const std::wstring& texto, bool fallo = false) {
    app.mensaje = texto;
    app.fallo = fallo;
    SetWindowTextW(app.aviso, texto.c_str());
    InvalidateRect(app.aviso, nullptr, TRUE);
}
bool cargar(std::string& error) {
    CatalogoUnidades catalogo;
    ControlMantenimiento nuevo;
    if (!cargarCatalogo("unidades.csv", catalogo, error) || !cargarMantenimiento(".", catalogo, nuevo, error)) return false;
    app.catalogo = catalogo;
    app.control = nuevo;
    return true;
}
void distribuir() {
    RECT r;
    GetClientRect(app.ventana, &r);
    int w = r.right, h = r.bottom;
    int tablaY=app.integrada?230:284;
    MoveWindow(app.tabla, px(28), px(tablaY), w - px(56), h - px(tablaY+122), TRUE);
    MoveWindow(app.botonKm, px(28), h - px(104), px(225), px(40), TRUE);
    MoveWindow(app.botonServicio, px(267), h - px(104), px(245), px(40), TRUE);
    MoveWindow(app.botonHistorial, w - px(392), h - px(104), px(205), px(40), TRUE);
    MoveWindow(app.botonRecargar, w - px(173), h - px(104), px(145), px(40), TRUE);
    MoveWindow(app.aviso, px(28), h - px(52), w - px(56), px(42), TRUE);
    if(app.integrada){
        MoveWindow(app.tabControl,px(28),px(180),px(145),px(36),TRUE);MoveWindow(app.tabHistorial,px(185),px(180),px(145),px(36),TRUE);
        MoveWindow(app.filtroHistorial,px(356),px(180),px(190),px(230),TRUE);MoveWindow(app.buscarHistorial,px(566),px(180),w-px(594),px(36),TRUE);
        for(HWND c:{app.filtroHistorial,app.buscarHistorial})ShowWindow(c,app.historial?SW_SHOW:SW_HIDE);
        InvalidateRect(app.tabControl,nullptr,TRUE);InvalidateRect(app.tabHistorial,nullptr,TRUE);
    }
    int anchuras[] = {110, 210, 245, 195};
    int usados = 0;
    for (int i = 0; i < 4; ++i) { int porcentajes[]={14,12,18,18};int a=app.integrada ? (w-px(80))*(app.historial?porcentajes[i]:(i==0?12:(i==1?22:23)))/100 : px(anchuras[i]); ListView_SetColumnWidth(app.tabla, i, a); usados+=a; }
    int restante = w - px(80) - usados;
    if (restante < px(120)) restante = px(120);
    ListView_SetColumnWidth(app.tabla, 4, restante);
}
LRESULT CALLBACK tablaProcedimiento(HWND ventana, UINT msj, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR) {
    if (msj == WM_NOTIFY) {
        NMHDR* n = reinterpret_cast<NMHDR*>(l);
        if (n->code == NM_CUSTOMDRAW) {
            NMCUSTOMDRAW* d = reinterpret_cast<NMCUSTOMDRAW*>(l);
            if (d->dwDrawStage == CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW | CDRF_NOTIFYPOSTPAINT;
            if (d->dwDrawStage == CDDS_POSTPAINT) {
                RECT libre, ultima = {};
                GetClientRect(n->hwndFrom, &libre);
                int cantidad = Header_GetItemCount(n->hwndFrom);
                if (cantidad) Header_GetItemRect(n->hwndFrom, cantidad - 1, &ultima);
                libre.left = ultima.right;
                if (libre.left < libre.right) bloque(d->hdc, libre, CAMPO);
                return CDRF_DODEFAULT;
            }
            if (d->dwDrawStage == CDDS_ITEMPREPAINT) {
                bloque(d->hdc, d->rc, CAMPO);
                wchar_t texto[100] = {};
                HDITEMW item = {};
                item.mask = HDI_TEXT;
                item.pszText = texto;
                item.cchTextMax = 100;
                Header_GetItem(n->hwndFrom, d->dwItemSpec, &item);
                RECT caja = d->rc;
                caja.left += px(12);
                dibujarTexto(d->hdc, texto, caja, app.negrita, TEXTO);
                return CDRF_SKIPDEFAULT;
            }
        }
    }
    return DefSubclassProc(ventana, msj, w, l);
}

HWND entrada(HWND padre, const wchar_t* etiqueta, const wchar_t* ejemplo, int id,
             int x, int y, int anchoCampo, bool combo = false) {
    control(padre, L"STATIC", etiqueta, 0, 0, x, y, anchoCampo, 23);
    HWND campo = control(padre, combo ? L"COMBOBOX" : L"EDIT", L"",
        WS_TABSTOP | (combo ? CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS | WS_VSCROLL : WS_BORDER | ES_AUTOHSCROLL),
        id, x, y + 29, anchoCampo, combo ? 220 : 36);
    if (!combo) SendMessageW(campo, EM_SETLIMITTEXT, 0, 0);
    else { SendMessageW(campo, CB_SETITEMHEIGHT, -1, px(28)); SendMessageW(campo, CB_SETITEMHEIGHT, 0, px(28)); }
    control(padre, L"STATIC", ejemplo, 0, 0, x, y + 69, anchoCampo, 22);
    return campo;
}
void adaptarUnidad() {
    std::string unidad = utf8(textoDe(app.campos[0]));
    int pos = indice(unidad);
    if (app.servicio) {
        SetWindowTextW(app.campos[1], pos >= 0 ? numero(app.control.registros[pos].kmActual).c_str() : L"");
    } else {
        SetWindowTextW(app.campos[1], pos >= 0 ? numero(app.control.registros[pos].kmActual).c_str() : L"");
        SetWindowTextW(app.campos[2], pos >= 0 ? numero(app.control.registros[pos].kmUltimoMantenimiento).c_str() : L"");
        SetWindowTextW(app.campos[3], pos >= 0 ? numero(app.control.registros[pos].intervaloKm).c_str() : L"");
        EnableWindow(app.campos[2], pos < 0);
        EnableWindow(app.campos[3], pos < 0);
    }
}
void cerrarFormulario() {
    HWND dialogo = app.dialogo;
    app.dialogo = nullptr;
    EnableWindow(app.ventana, TRUE);
    DestroyWindow(dialogo);
    SetActiveWindow(app.ventana);
    SetFocus(app.servicio ? app.botonServicio : app.botonKm);
}

// Valida una copia y confirma la memoria solo cuando se guardan ambos CSV.
bool guardarFormulario() {
    ControlMantenimiento nuevo = app.control;
    std::string error;
    bool valido = false;
    double km = 0, ultimo = 0, intervalo = 0;
    if (!leerNumeroKm(utf8(textoDe(app.campos[1])), km)) {
        error = "Kilometraje: escriba un numero mayor o igual que 0. Use punto para los decimales y no escriba km.";
    } else if (app.servicio) {
        ServicioMantenimiento s = {utf8(textoDe(app.campos[4])), utf8(textoDe(app.campos[0])),
            utf8(textoDe(app.campos[5])), km, utf8(textoDe(app.campos[6]))};
        valido = registrarServicio(nuevo, s, error);
    } else if (!leerNumeroKm(utf8(textoDe(app.campos[2])), ultimo) ||
               !leerNumeroKm(utf8(textoDe(app.campos[3])), intervalo)) {
        error = "Ultimo mantenimiento e intervalo: escriba numeros sin la palabra km. El intervalo debe ser mayor que 0.";
    } else {
        valido = registrarKilometraje(nuevo, app.catalogo, utf8(textoDe(app.campos[0])), km, ultimo, intervalo, error);
    }
    if (!valido && error.empty()) error = "No se pudo validar la operacion.";
    if (error.empty() && !guardarMantenimiento(".", nuevo, error) && error.empty()) error = "No se pudieron guardar los archivos.";
    if (!error.empty()) {
        SetWindowTextW(app.errorFormulario, ancho(error).c_str());
        return false;
    }
    app.control = nuevo;
    std::wstring confirmacion = app.servicio ? L"Mantenimiento guardado: " + textoDe(app.campos[4]) : L"Kilometraje guardado";
    confirmacion += L" · Camión " + textoDe(app.campos[0]) + L" · " + numero(km) + L" km.";
    cerrarFormulario();
    actualizarTabla();
    mensaje(confirmacion);
    return true;
}
LRESULT colores(UINT msj, WPARAM w, LPARAM l) {
    HDC dc = reinterpret_cast<HDC>(w);
    SetTextColor(dc, TEXTO);
    if (reinterpret_cast<HWND>(l) == app.errorFormulario ||
        (reinterpret_cast<HWND>(l) == app.aviso && app.fallo)) SetTextColor(dc, AMBAR);
    SetBkColor(dc, msj == WM_CTLCOLOREDIT || msj == WM_CTLCOLORLISTBOX ? CAMPO : PANEL);
    return reinterpret_cast<LRESULT>(msj == WM_CTLCOLOREDIT || msj == WM_CTLCOLORLISTBOX ? app.campo : app.panel);
}
LRESULT CALLBACK formularioProcedimiento(HWND ventana, UINT msj, WPARAM w, LPARAM l) {
    if(msj==WM_PRINTCLIENT){RECT r;GetClientRect(ventana,&r);bloque(reinterpret_cast<HDC>(w),r,FONDO);return 0;}
    if (msj == WM_COMMAND) {
        int id = LOWORD(w);
        if (id == CANCELAR) { cerrarFormulario(); return 0; }
        if (id == GUARDAR) { guardarFormulario(); return 0; }
        if (id == UNIDAD && HIWORD(w) == CBN_SELCHANGE) { adaptarUnidad(); return 0; }
    } else if (msj == WM_CLOSE) { cerrarFormulario(); return 0; }
    else if (msj == WM_DRAWITEM) {
        const DRAWITEMSTRUCT& d = *reinterpret_cast<DRAWITEMSTRUCT*>(l);
        if (d.CtlType == ODT_COMBOBOX) {
            std::wstring texto;
            if (d.itemID != static_cast<UINT>(-1)) {
                LRESULT largo = SendMessageW(d.hwndItem, CB_GETLBTEXTLEN, d.itemID, 0);
                if (largo >= 0) {
                    texto.resize(largo + 1, L'\0');
                    SendMessageW(d.hwndItem, CB_GETLBTEXT, d.itemID, reinterpret_cast<LPARAM>(&texto[0]));
                    texto.resize(largo);
                }
            }
            bloque(d.hDC, d.rcItem, CAMPO);
            RECT caja = d.rcItem; caja.left += px(8);
            dibujarTexto(d.hDC, texto, caja, app.normal, d.itemState & ODS_SELECTED ? CELESTE : TEXTO);
            if (d.itemState & ODS_FOCUS) DrawFocusRect(d.hDC, &d.rcItem);
        } else dibujarBoton(d);
        return TRUE;
    }
    else if (msj == WM_MEASUREITEM) { reinterpret_cast<MEASUREITEMSTRUCT*>(l)->itemHeight = px(28); return TRUE; }
    else if (msj == WM_CTLCOLORSTATIC || msj == WM_CTLCOLOREDIT || msj == WM_CTLCOLORLISTBOX) return colores(msj, w, l);
    else if (msj == WM_ERASEBKGND) {
        RECT r; GetClientRect(ventana, &r); FillRect(reinterpret_cast<HDC>(w), &r, app.panel); return 1;
    }
    return DefWindowProcW(ventana, msj, w, l);
}
void abrirFormulario(bool servicio) {
    if (app.dialogo) return;
    app.servicio = servicio;
    app.errorFormulario = nullptr;
    for (HWND& c : app.campos) c = nullptr;
    RECT padre;
    GetWindowRect(app.ventana, &padre);
    int alto = servicio ? 594 : 475;
    RECT caja = {0, 0, px(640), px(alto)};
    AdjustWindowRectEx(&caja, WS_POPUP | WS_CAPTION | WS_SYSMENU, FALSE, WS_EX_DLGMODALFRAME);
    int x = padre.left + (padre.right - padre.left - caja.right + caja.left) / 2;
    int y = padre.top + (padre.bottom - padre.top - caja.bottom + caja.top) / 2;
    app.dialogo = CreateWindowExW(WS_EX_DLGMODALFRAME | WS_EX_CONTROLPARENT, L"FormularioMantenimiento",
        servicio ? L"Registrar mantenimiento" : L"Registrar o actualizar kilometraje",
        WS_POPUP | WS_CAPTION | WS_SYSMENU, x, y, caja.right - caja.left, caja.bottom - caja.top,
        app.ventana, nullptr, app.instancia, nullptr);
    if (!app.dialogo) { mensaje(L"No se pudo abrir el formulario. No se guardaron cambios.", true); return; }
    HWND d = app.dialogo;
    HWND titulo = control(d, L"STATIC", servicio ? L"Registrar mantenimiento" : L"Kilometraje del camión", 0, 0, 28, 17, 584, 35);
    SendMessageW(titulo, WM_SETFONT, reinterpret_cast<WPARAM>(app.titulo), TRUE);
    control(d, L"STATIC", L"Cancelar o cerrar vuelve a la lista sin guardar cambios.", 0, 0, 28, 57, 584, 25);
    if (servicio) {
        app.campos[4] = entrada(d, L"Código del servicio", L"Ejemplo: S01 · Debe ser único", CODIGO, 28, 101, 280);
        app.campos[0] = entrada(d, L"Código del camión", L"Camion con kilometraje registrado", UNIDAD, 332, 101, 280, true);
        app.campos[5] = entrada(d, L"Fecha del mantenimiento", L"Año-mes-día: 2026-11-16", FECHA, 28, 207, 280);
        app.campos[1] = entrada(d, L"Kilometraje del servicio (km)", L"Ejemplo: 86500 · No escriba km", ACTUAL, 332, 207, 280);
        app.campos[6] = entrada(d, L"Descripción del mantenimiento", L"Ejemplo: Cambio de aceite y filtro", DESCRIPCION, 28, 313, 584);
    } else {
        app.campos[0] = entrada(d, L"Código del camión", L"Camion del catalogo. Ejemplo: U02", UNIDAD, 28, 101, 280, true);
        app.campos[1] = entrada(d, L"Kilometraje actual (km)", L"Ejemplo: 86500. Acepta 0.", ACTUAL, 332, 101, 280);
        app.campos[2] = entrada(d, L"Último mantenimiento (km)", L"Solo para el primer registro", ULTIMO, 28, 207, 280);
        app.campos[3] = entrada(d, L"Intervalo de mantenimiento (km)", L"Ejemplo: 5000. Mayor que 0.", INTERVALO, 332, 207, 280);
    }
    int fila = ListView_GetNextItem(app.tabla, -1, LVNI_SELECTED);
    int seleccion = -1, agregados = 0;
    for (int i = 0; i < app.catalogo.cantidad; ++i) {
        if (servicio && indice(app.catalogo.codigos[i]) < 0) continue;
        std::wstring codigo = ancho(app.catalogo.codigos[i]);
        SendMessageW(app.campos[0], CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(codigo.c_str()));
        if (i == fila) seleccion = agregados;
        ++agregados;
    }
    SendMessageW(app.campos[0], CB_SETCURSEL, seleccion >= 0 ? seleccion : 0, 0);
    adaptarUnidad();
    app.errorFormulario = control(d, L"STATIC", L"", 0, 0, 28, alto - 164, 584, 94);
    boton(d, L"Cancelar", CANCELAR, 250, alto - 58, 120, 38);
    boton(d, servicio ? L"Guardar mantenimiento" : L"Guardar kilometraje", GUARDAR, 384, alto - 58, 228, 38);
    EnableWindow(app.ventana, FALSE);
    ShowWindow(d, IsWindowVisible(app.ventana) ? SW_SHOW : SW_HIDE);
    SetFocus(servicio ? app.campos[4] : app.campos[1]);
}

// Busca dentro del historial mostrado; conserva todos los servicios guardados.
void filasHistorial(){
    ListView_DeleteAllItems(app.tabla);std::wstring filtro=app.integrada?textoDe(app.filtroHistorial):L"",buscar=app.integrada?textoDe(app.buscarHistorial):L"";
    if(!buscar.empty())CharLowerBuffW(&buscar[0],static_cast<DWORD>(buscar.size()));
    int fila=0;
    for(int i=0;i<app.control.cantidadServicios;++i){const ServicioMantenimiento& s=app.control.historial[i];std::wstring codigo=ancho(s.codigoServicio),comparar=codigo;
        if(!comparar.empty())CharLowerBuffW(&comparar[0],static_cast<DWORD>(comparar.size()));
        if(!filtro.empty()&&filtro!=L"Todos"&&filtro!=ancho(s.unidad))continue;
        if(!buscar.empty()&&comparar.find(buscar)==std::wstring::npos)continue;
        std::wstring valores[]={codigo,ancho(s.unidad),ancho(s.fecha),numero(s.kilometraje)+L" km",ancho(s.descripcion)};
        LVITEMW item={};item.mask=LVIF_TEXT;item.iItem=fila;item.pszText=&valores[0][0];ListView_InsertItem(app.tabla,&item);
        for(int j=1;j<5;++j)ListView_SetItemText(app.tabla,fila,j,&valores[j][0]);++fila;
    }
    mensaje(fila?L"Historial filtrado. Los servicios guardados se conservan completos.":L"No hay servicios que coincidan con esta seleccion.");
}
void mostrarHistorial() {
    app.historial = !app.historial;
    if (!app.historial) {
        while (ListView_DeleteColumn(app.tabla, 0)) {}
    } else {
        ListView_DeleteAllItems(app.tabla);
        while (ListView_DeleteColumn(app.tabla, 0)) {}
    }
    const wchar_t* columnas[] = {L"Camión", L"Kilometraje actual", L"Último mantenimiento", L"Intervalo", L"Estado"};
    const wchar_t* servicios[] = {L"Servicio", L"Camión", L"Fecha (año-mes-día)", L"Kilometraje", L"Descripción"};
    for (int i = 0; i < 5; ++i) {
        LVCOLUMNW c = {}; c.mask = LVCF_TEXT | LVCF_WIDTH; c.cx = px(170);
        c.pszText = const_cast<wchar_t*>(app.historial ? servicios[i] : columnas[i]);
        ListView_InsertColumn(app.tabla, i, &c);
    }
    if (app.historial) {
        filasHistorial();
        mensaje(app.control.cantidadServicios ? L"Historial de mantenimientos realizados. Seleccione una fila para leerla." : L"Todavía no hay mantenimientos en el historial. Use Registrar mantenimiento para añadir uno.");
    } else {
        actualizarTabla();
        mensaje(L"Seleccione un camión para actualizar su kilometraje o registrar un mantenimiento.");
    }
    EnableWindow(app.botonKm, !app.historial);
    EnableWindow(app.botonServicio, !app.historial);
    SetWindowTextW(app.botonHistorial, app.historial ? L"Volver a camiones" : L"Ver historial");
    distribuir();
    InvalidateRect(app.ventana, nullptr, FALSE);
}
void pintarContenido(HWND ventana, HDC dc) {
    RECT r; GetClientRect(ventana, &r); bloque(dc, r, FONDO);
    if(app.integrada) {
        RECT titulo={px(28),px(7),r.right-px(28),px(53)};
        dibujarTexto(dc,app.historial?L"Historial de mantenimientos":L"Mantenimiento preventivo",titulo,app.titulo,TEXTO);
        int pendientes=0;for(int i=0;i<app.control.cantidadRegistros;++i)if(pendiente(app.control.registros[i]))++pendientes;
        int cifras[]={app.catalogo.cantidad,pendientes,app.control.cantidadRegistros-pendientes};
        const wchar_t* etiquetas[]={L"Camiones registrados",L"Mantenimiento pendiente",L"Camiones al dia"};
        int ancho=(r.right-px(84))/3;
        for(int i=0;i<3;++i){RECT caja={px(28)+i*(ancho+px(14)),px(70),px(28)+i*(ancho+px(14))+ancho,px(166)};
            HBRUSH brocha=CreateSolidBrush(PANEL);HPEN borde=CreatePen(PS_SOLID,1,RGB(62,108,137));HGDIOBJ b=SelectObject(dc,brocha),p=SelectObject(dc,borde);RoundRect(dc,caja.left,caja.top,caja.right,caja.bottom,px(8),px(8));SelectObject(dc,b);SelectObject(dc,p);DeleteObject(brocha);DeleteObject(borde);
            RECT texto={caja.left+px(18),caja.top+px(4),caja.right-px(15),caja.top+px(51)};dibujarTexto(dc,std::to_wstring(cifras[i]),texto,app.grande,i==1?AMBAR:CELESTE);texto.top=caja.top+px(56);texto.bottom=caja.bottom-px(9);dibujarTexto(dc,etiquetas[i],texto,app.normal,SUAVE);
        }

        return;
    }
    RECT encabezado = {0, 0, r.right, px(92)}; bloque(dc, encabezado, PANEL);
    RECT t = {px(28), px(18), px(480), px(53)};
    dibujarTexto(dc, L"Proyecto Paradigmas G5", t, app.titulo, TEXTO);
    t = {px(28), px(53), r.right - px(28), px(78)};
    dibujarTexto(dc, L"Gestión de residuos · Santiago de Surco", t, app.normal, SUAVE);
    t = {r.right - px(340), px(22), r.right - px(28), px(62)};
    dibujarTexto(dc, L"MANTENIMIENTO", t, app.negrita, CELESTE, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
    t.top = px(58); t.bottom = px(80);
    dibujarTexto(dc, L"Datos: " + app.carpeta.substr(app.carpeta.find_last_of(L"\\/") + 1), t, app.normal, SUAVE, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    t = {px(28), px(108), r.right - px(28), px(148)};
    dibujarTexto(dc, app.historial ? L"Historial de mantenimientos" : L"Mantenimiento preventivo", t, app.titulo, TEXTO);
    int pendientes = 0;
    for (int i = 0; i < app.control.cantidadRegistros; ++i) if (pendiente(app.control.registros[i])) ++pendientes;
    int valores[] = {app.catalogo.cantidad, pendientes, app.control.cantidadRegistros - pendientes};
    const wchar_t* etiquetas[] = {L"Camiones en el catálogo", L"Mantenimientos pendientes", L"Camiones al día"};
    int anchoTarjeta = (r.right - px(84)) / 3;
    for (int i = 0; i < 3; ++i) {
        RECT tarjeta = {px(28) + i * (anchoTarjeta + px(14)), px(165), px(28) + i * (anchoTarjeta + px(14)) + anchoTarjeta, px(253)};
        bloque(dc, tarjeta, PANEL);
        RECT cifra = {tarjeta.left + px(18), tarjeta.top + px(8), tarjeta.right - px(12), tarjeta.top + px(49)};
        dibujarTexto(dc, std::to_wstring(valores[i]), cifra, app.grande, i == 1 ? AMBAR : CELESTE);
        cifra.top = tarjeta.top + px(51); cifra.bottom = tarjeta.bottom - px(8);
        dibujarTexto(dc, etiquetas[i], cifra, app.normal, SUAVE);
    }
    t = {px(28), px(258), r.right - px(28), px(281)};
    dibujarTexto(dc, app.historial ? L"Servicios guardados: " + std::to_wstring(app.control.cantidadServicios)
        : L"Seleccione una fila. El mantenimiento no cambia la disponibilidad del camión.", t, app.normal, SUAVE);

}
void pintar(HWND ventana) { PAINTSTRUCT p;HDC dc=BeginPaint(ventana,&p);pintarContenido(ventana,dc);EndPaint(ventana,&p); }
LRESULT CALLBACK principalProcedimiento(HWND ventana, UINT msj, WPARAM w, LPARAM l) {
    if (msj == WM_CREATE) {
        app.ventana = ventana;
        app.tabla = control(ventana, WC_LISTVIEWW, L"Camiones e historial", LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS | WS_TABSTOP | WS_BORDER, TABLA, 28, 284, 1000, 220);
        ListView_SetExtendedListViewStyle(app.tabla, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_LABELTIP);
        app.filas = ImageList_Create(1, px(46), ILC_COLOR32, 1, 1);
        ListView_SetImageList(app.tabla, app.filas, LVSIL_SMALL);
        ListView_SetBkColor(app.tabla, FONDO); ListView_SetTextBkColor(app.tabla, FONDO); ListView_SetTextColor(app.tabla, TEXTO);
        SetWindowSubclass(app.tabla, tablaProcedimiento, 1, 0);
        app.botonKm = boton(ventana, L"Actualizar kilometraje", KM, 0, 0, 0, 0);
        app.botonServicio = boton(ventana, L"Registrar mantenimiento", SERVICIO, 0, 0, 0, 0);
        app.botonHistorial = boton(ventana, L"Ver historial", HISTORIAL, 0, 0, 0, 0);
        app.botonRecargar = boton(ventana, L"Recargar CSV", RECARGAR, 0, 0, 0, 0);
        app.aviso = control(ventana, L"STATIC", L"", 0, 0, 0, 0, 0, 0);
        if(app.integrada){
            app.tabControl=boton(ventana,L"Control",CONTROL_VISTA,0,0,0,0);app.tabHistorial=boton(ventana,L"Historial",HISTORIAL_VISTA,0,0,0,0);
            app.filtroHistorial=control(ventana,L"COMBOBOX",L"",CBS_DROPDOWNLIST|CBS_OWNERDRAWFIXED|CBS_HASSTRINGS|WS_VSCROLL|WS_TABSTOP,FILTRO_HISTORIAL,0,0,0,0);
            SendMessageW(app.filtroHistorial,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(L"Todos"));
            for(int i=0;i<app.catalogo.cantidad;++i){std::wstring u=ancho(app.catalogo.codigos[i]);SendMessageW(app.filtroHistorial,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(u.c_str()));}
            SendMessageW(app.filtroHistorial,CB_SETCURSEL,0,0);SendMessageW(app.filtroHistorial,CB_SETITEMHEIGHT,-1,px(28));
            app.buscarHistorial=control(ventana,L"EDIT",L"",ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP,BUSCAR_HISTORIAL,0,0,0,0);SendMessageW(app.buscarHistorial,EM_SETCUEBANNER,TRUE,reinterpret_cast<LPARAM>(L"Buscar codigo del servicio"));
        }
        app.historial = true; mostrarHistorial();
        return 0;
    }
    if (msj == WM_SIZE) { distribuir(); InvalidateRect(ventana, nullptr, FALSE); return 0; }
    if (msj == WM_PRINTCLIENT) { pintarContenido(ventana,reinterpret_cast<HDC>(w));return 0; }
    if (msj == WM_PAINT) { pintar(ventana); return 0; }
    if (msj == WM_ERASEBKGND) return 1;
    if (msj == WM_DRAWITEM) { const auto& d=*reinterpret_cast<DRAWITEMSTRUCT*>(l);if(d.CtlType==ODT_COMBOBOX)return formularioProcedimiento(ventana,msj,w,l);dibujarBoton(d);return TRUE; }
    if (msj == WM_MEASUREITEM) { reinterpret_cast<MEASUREITEMSTRUCT*>(l)->itemHeight=px(28);return TRUE; }
    if (msj == WM_CTLCOLORSTATIC) return colores(msj, w, l);
    if (msj == WM_GETMINMAXINFO) {
        MINMAXINFO* m = reinterpret_cast<MINMAXINFO*>(l);
        m->ptMinTrackSize = {px(980), px(640)}; return 0;
    }
    if (msj == WM_COMMAND) {
        if(LOWORD(w)==CONTROL_VISTA&&app.historial)mostrarHistorial();
        if(LOWORD(w)==HISTORIAL_VISTA&&!app.historial)mostrarHistorial();
        if(app.historial&&((LOWORD(w)==BUSCAR_HISTORIAL&&HIWORD(w)==EN_CHANGE)||(LOWORD(w)==FILTRO_HISTORIAL&&HIWORD(w)==CBN_SELCHANGE)))filasHistorial();
        if (LOWORD(w) == KM) abrirFormulario(false);
        if (LOWORD(w) == SERVICIO) {
            if (!app.control.cantidadRegistros) mensaje(L"Primero registre el kilometraje del camión con Actualizar kilometraje.", true);
            else abrirFormulario(true);
        }
        if (LOWORD(w) == HISTORIAL) mostrarHistorial();
        if (LOWORD(w) == RECARGAR) {
            std::string error;
            if (cargar(error)) {
                if (app.historial) mostrarHistorial();
                actualizarTabla(); mensaje(L"Datos recargados desde los CSV.");
            } else mensaje(L"No se pudo recargar. Se conservan los datos anteriores: " + ancho(error), true);
        }
        return 0;
    }
    if (msj == WM_NOTIFY) {
        NMHDR* n = reinterpret_cast<NMHDR*>(l);
        if (n->hwndFrom == app.tabla && n->code == NM_CUSTOMDRAW) {
            NMLVCUSTOMDRAW* d = reinterpret_cast<NMLVCUSTOMDRAW*>(l);
            if (d->nmcd.dwDrawStage == CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW;
            if (d->nmcd.dwDrawStage == CDDS_ITEMPREPAINT) return CDRF_NOTIFYSUBITEMDRAW;
            if (d->nmcd.dwDrawStage == (CDDS_ITEMPREPAINT | CDDS_SUBITEM)) {
                int fila = static_cast<int>(d->nmcd.dwItemSpec);
                RECT caja; ListView_GetSubItemRect(app.tabla, fila, d->iSubItem, LVIR_BOUNDS, &caja);
                if (d->iSubItem == 0) caja.right = caja.left + ListView_GetColumnWidth(app.tabla, 0);
                bool seleccionado = ListView_GetItemState(app.tabla, fila, LVIS_SELECTED) != 0;
                bloque(d->nmcd.hdc, caja, seleccionado ? CAMPO : FONDO);
                RECT linea = caja; linea.top = linea.bottom - 1; bloque(d->nmcd.hdc, linea, PANEL);
                wchar_t texto[4096] = {};
                ListView_GetItemText(app.tabla, fila, d->iSubItem, texto, 4096);
                caja.left += px(12); caja.right -= px(8);
                COLORREF color = TEXTO;
                if (!app.historial && d->iSubItem == 4) {
                    color = std::wstring(texto) == L"Pendiente" ? AMBAR : CELESTE;
                }
                dibujarTexto(d->nmcd.hdc, texto, caja, d->iSubItem == 0 ? app.negrita : app.normal, color);
                return CDRF_SKIPDEFAULT;
            }
        }
    }
    if (msj == WM_DESTROY) { if (!app.integrada) PostQuitMessage(0); return 0; }
    return DefWindowProcW(ventana, msj, w, l);
}

void preparar(HINSTANCE instancia) {
    app.instancia = instancia;
    HDC dc = GetDC(nullptr); app.escala = GetDeviceCaps(dc, LOGPIXELSX); ReleaseDC(nullptr, dc);
    app.normal = CreateFontW(-px(15), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    app.titulo = CreateFontW(-px(25), 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    app.grande = CreateFontW(-px(34), 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    app.negrita = CreateFontW(-px(15), 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    app.fondo = CreateSolidBrush(FONDO); app.panel = CreateSolidBrush(PANEL); app.campo = CreateSolidBrush(CAMPO);
    INITCOMMONCONTROLSEX comunes = {sizeof(comunes), ICC_LISTVIEW_CLASSES}; InitCommonControlsEx(&comunes);
    WNDCLASSW clase = {}; clase.hInstance = instancia; clase.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    clase.hIcon = LoadIconW(nullptr, IDI_APPLICATION); clase.lpszClassName = L"MantenimientoG5"; clase.lpfnWndProc = principalProcedimiento;
    RegisterClassW(&clase);
    clase.lpszClassName = L"FormularioMantenimiento"; clase.lpfnWndProc = formularioProcedimiento;
    RegisterClassW(&clase);
}
void liberar() {
    if (app.filas) ImageList_Destroy(app.filas);
    for (HGDIOBJ objeto : {static_cast<HGDIOBJ>(app.normal), static_cast<HGDIOBJ>(app.titulo),
         static_cast<HGDIOBJ>(app.grande), static_cast<HGDIOBJ>(app.negrita),
         static_cast<HGDIOBJ>(app.fondo), static_cast<HGDIOBJ>(app.panel), static_cast<HGDIOBJ>(app.campo)}) DeleteObject(objeto);
}

// Cambia de carpeta con Unicode; los lectores existentes reciben nombres CSV sencillos.
bool elegirCarpeta(const std::wstring& solicitada) {
    wchar_t ejecutable[32768] = {};
    GetModuleFileNameW(nullptr, ejecutable, 32768);
    std::wstring base(ejecutable);
    base = base.substr(0, base.find_last_of(L"\\/"));
    if (!solicitada.empty()) return SetCurrentDirectoryW(solicitada.c_str()) != FALSE;
    if (SetCurrentDirectoryW((base + L"/CSVs del grupo").c_str())) return true;
    return SetCurrentDirectoryW((base + L"/../../../CSVs del grupo").c_str()) != FALSE;
}
} // namespace interfaz

#ifndef MANTENIMIENTO_SIN_MAIN
int WINAPI wWinMain(HINSTANCE instancia, HINSTANCE, PWSTR, int mostrar) {
    using namespace interfaz;
    SetProcessDPIAware();
    int cantidad = 0;
    LPWSTR* argumentos = CommandLineToArgvW(GetCommandLineW(), &cantidad);
    std::wstring carpeta = cantidad == 2 ? argumentos[1] : L"";
    LocalFree(argumentos);
    if (cantidad > 2 || !elegirCarpeta(carpeta)) {
        MessageBoxW(nullptr, L"No se encontró la carpeta de datos. Abra Mantenimiento.exe con una carpeta que contenga unidades.csv.", L"No se pudo abrir", MB_OK | MB_ICONERROR); return 1;
    }
    std::string error;
    if (!cargar(error)) { MessageBoxW(nullptr, ancho(error).c_str(), L"No se pudieron cargar los CSV", MB_OK | MB_ICONERROR); return 1; }
    wchar_t ruta[32768] = {}; GetCurrentDirectoryW(32768, ruta); app.carpeta = ruta;
    preparar(instancia);
    RECT escritorio; SystemParametersInfoW(SPI_GETWORKAREA, 0, &escritorio, 0);
    int ancho = px(1230), alto = px(790);
    if (ancho > escritorio.right - escritorio.left) ancho = escritorio.right - escritorio.left;
    if (alto > escritorio.bottom - escritorio.top) alto = escritorio.bottom - escritorio.top;
    HWND ventana = CreateWindowExW(WS_EX_CONTROLPARENT, L"MantenimientoG5", L"Proyecto Paradigmas G5 · Mantenimiento", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, ancho, alto, nullptr, nullptr, instancia, nullptr);
    if (!ventana) { liberar(); return 1; }
    ShowWindow(ventana, mostrar); UpdateWindow(ventana);
    MSG msj;
    int estado;
    while ((estado = GetMessageW(&msj, nullptr, 0, 0)) > 0) {
        HWND destino = app.dialogo ? app.dialogo : ventana;
        if (!IsDialogMessageW(destino, &msj)) { TranslateMessage(&msj); DispatchMessageW(&msj); }
    }
    liberar();
    return estado < 0 ? 1 : 0;
}
#endif
