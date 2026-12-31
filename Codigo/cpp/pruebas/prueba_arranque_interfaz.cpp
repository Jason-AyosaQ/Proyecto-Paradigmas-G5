#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>
#include <iostream>
#include <string>

struct VentanaPrueba { DWORD proceso; HWND ventana; };
static BOOL CALLBACK encontrar(HWND ventana, LPARAM dato) {
    VentanaPrueba& prueba = *reinterpret_cast<VentanaPrueba*>(dato);
    DWORD proceso = 0; GetWindowThreadProcessId(ventana, &proceso);
    wchar_t clase[80] = {};
    GetClassNameW(ventana, clase, 80);
    if (proceso == prueba.proceso && std::wstring(clase) == L"MantenimientoG5") prueba.ventana = ventana;
    return TRUE;
}

// Abre el ejecutable entregable desde otra carpeta y lo cierra sin editar datos.
int wmain(int argc, wchar_t* argv[]) {
    if (argc != 4) return 1;
    std::wstring comando = L"\"" + std::wstring(argv[1]) + L"\"";
    if (std::wstring(argv[2]) != L"-") comando += L" \"" + std::wstring(argv[2]) + L"\"";
    STARTUPINFOW inicio = {}; inicio.cb = sizeof(inicio);
    inicio.dwFlags = STARTF_USESHOWWINDOW; inicio.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION proceso = {};
    if (!CreateProcessW(argv[1], &comando[0], nullptr, nullptr, FALSE, 0, nullptr, nullptr, &inicio, &proceso)) {
        std::cerr << "FALLO: no se pudo iniciar el ejecutable.\n"; return 1;
    }
    WaitForInputIdle(proceso.hProcess, 10000);
    VentanaPrueba prueba = {proceso.dwProcessId, nullptr};
    EnumWindows(encontrar, reinterpret_cast<LPARAM>(&prueba));
    HWND tabla = GetDlgItem(prueba.ventana, 105);
    int esperadas = static_cast<int>(wcstol(argv[3], nullptr, 10));
    bool correcto = prueba.ventana && tabla && SendMessageW(tabla, LVM_GETITEMCOUNT, 0, 0) == esperadas;
    if (prueba.ventana) PostMessageW(prueba.ventana, WM_CLOSE, 0, 0);
    if (WaitForSingleObject(proceso.hProcess, 5000) != WAIT_OBJECT_0) { TerminateProcess(proceso.hProcess, 1); correcto = false; }
    DWORD salida = 1; GetExitCodeProcess(proceso.hProcess, &salida);
    CloseHandle(proceso.hThread); CloseHandle(proceso.hProcess);
    if (!correcto || salida != 0) { std::cerr << "FALLO: ventana, cantidad de camiones o salida incorrecta.\n"; return 1; }
    std::cout << "OK: ejecutable abre " << esperadas << " camiones y cierra sin guardar.\n";
}
