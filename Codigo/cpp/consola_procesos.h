#ifndef CONSOLA_PROCESOS_H
#define CONSOLA_PROCESOS_H
#include <windows.h>
#include <string>
#include <vector>

namespace consola {
// Entrega al compilador las fuentes numeradas que conservan sus modulos.
inline std::vector<std::wstring> fuentesHaskell(const std::wstring& carpeta, bool runghc=false) {
    std::vector<std::wstring> rutas;
    for (const auto* nombre : {L"4.2.2 - Tipos de red.hs", L"4.2.3 - Vecinos.hs",
                              L"4.2.4 - Rutas.hs", L"4.2.5 - Costo de ruta.hs",
                              L"Adicional - Mantenimiento.hs", L"Adicional - Lectura de mantenimiento.hs"}) {
        rutas.push_back((runghc?L"--ghc-arg=":L"") + carpeta + L"/" + nombre);
    }
    return rutas;
}

// Conserva cada argumento, incluso si contiene espacios, comillas o barras finales.
inline std::wstring argumento(const std::wstring& valor) {
    std::wstring resultado = L"\"";
    unsigned barras = 0;
    for (wchar_t c : valor) {
        if (c == L'\\') { ++barras; continue; }
        resultado.append(c == L'"' ? barras * 2 + 1 : barras, L'\\');
        resultado += c; barras = 0;
    }
    resultado.append(barras * 2, L'\\');
    return resultado + L'"';
}

// La ventana consulta la salida disponible sin esperar a que termine el programa.
class Sesion {
    HANDLE proceso = nullptr, entrada = nullptr, salida = nullptr, grupo = nullptr;
public:
    Sesion() = default;
    Sesion(const Sesion&) = delete;
    Sesion& operator=(const Sesion&) = delete;
    ~Sesion() { cerrar(); }
    bool activa() const { return proceso && WaitForSingleObject(proceso, 0) == WAIT_TIMEOUT; }
    bool iniciar(const std::wstring& ejecutable, const std::vector<std::wstring>& argumentos,
                 const std::wstring& carpeta, std::wstring& error) {
        if (activa()) { error = L"Ya hay un programa abierto. Termine esa sesion primero."; return false; }
        cerrar();
        SECURITY_ATTRIBUTES permisos = {sizeof(permisos), nullptr, TRUE};
        HANDLE lectura = nullptr, escritura = nullptr;
        if (!CreatePipe(&lectura, &entrada, &permisos, 0)) { error = L"No se pudo preparar la entrada."; return false; }
        if (!CreatePipe(&salida, &escritura, &permisos, 0)) {
            CloseHandle(lectura); cerrar(); error = L"No se pudo preparar la salida."; return false;
        }
        SetHandleInformation(entrada, HANDLE_FLAG_INHERIT, 0);
        SetHandleInformation(salida, HANDLE_FLAG_INHERIT, 0);
        STARTUPINFOW inicio = {}; inicio.cb = sizeof(inicio);
        inicio.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
        inicio.wShowWindow = SW_HIDE;
        inicio.hStdInput = lectura; inicio.hStdOutput = escritura; inicio.hStdError = escritura;
        std::wstring comando = argumento(ejecutable);
        for (const auto& a : argumentos) comando += L" " + argumento(a);
        grupo = CreateJobObjectW(nullptr, nullptr);
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION limites = {};
        limites.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        if (!grupo || !SetInformationJobObject(grupo, JobObjectExtendedLimitInformation, &limites, sizeof(limites))) {
            CloseHandle(lectura); CloseHandle(escritura); cerrar();
            error = L"No se pudo preparar el cierre de la sesion."; return false;
        }
        PROCESS_INFORMATION nuevo = {};
        bool creado = CreateProcessW(ejecutable.c_str(), &comando[0], nullptr, nullptr, TRUE,
            CREATE_NO_WINDOW | CREATE_SUSPENDED, nullptr, carpeta.c_str(), &inicio, &nuevo) != FALSE;
        DWORD codigo = GetLastError();
        CloseHandle(lectura); CloseHandle(escritura);
        if (!creado) {
            cerrar(); error = L"No se pudo abrir el programa (Windows " + std::to_wstring(codigo) + L"). Revise la herramienta instalada."; return false;
        }
        proceso = nuevo.hProcess;
        if (!AssignProcessToJobObject(grupo, proceso)) {
            TerminateProcess(proceso, 1); CloseHandle(nuevo.hThread); cerrar();
            error = L"Windows no permitio agrupar los procesos de esta sesion."; return false;
        }
        ResumeThread(nuevo.hThread); CloseHandle(nuevo.hThread);
        return true;
    }
    bool enviar(const std::string& texto) {
        if (!activa()) return false;
        DWORD escritos = 0;
        return WriteFile(entrada, texto.data(), static_cast<DWORD>(texto.size()), &escritos, nullptr)
            && escritos == texto.size();
    }
    std::string leer() {
        std::string texto;
        DWORD disponibles = 0;
        // Limita el trabajo por vuelta para que la ventana siga respondiendo.
        while (salida && texto.size() < 65536 && PeekNamedPipe(salida, nullptr, 0, nullptr, &disponibles, nullptr) && disponibles) {
            char buffer[4096]; DWORD leidos = 0;
            DWORD cantidad = disponibles < sizeof(buffer) ? disponibles : sizeof(buffer);
            if (!ReadFile(salida, buffer, cantidad, &leidos, nullptr) || !leidos) break;
            texto.append(buffer, leidos);
        }
        return texto;
    }
    DWORD codigoSalida() const {
        DWORD codigo = 1;
        if (proceso) GetExitCodeProcess(proceso, &codigo);
        return codigo;
    }
    void cerrar() {
        if (grupo) CloseHandle(grupo);
        if (entrada) CloseHandle(entrada);
        if (salida) CloseHandle(salida);
        if (proceso) { WaitForSingleObject(proceso, 3000); CloseHandle(proceso); }
        proceso = entrada = salida = grupo = nullptr;
    }
};
}
#endif
