#include <windows.h>
#include <iostream>
#include "consola_procesos.h"

namespace arranque {
int error(const std::wstring& mensaje) {
#ifdef ARRANQUE_CONSOLA
    std::wcerr << mensaje << L'\n';
#else
    MessageBoxW(nullptr,mensaje.c_str(),L"Proyecto Paradigmas G5",MB_OK|MB_ICONERROR);
#endif
    return 1;
}

bool archivo(const std::wstring& ruta) {
    DWORD atributos=GetFileAttributesW(ruta.c_str());
    return atributos!=INVALID_FILE_ATTRIBUTES && !(atributos&FILE_ATTRIBUTE_DIRECTORY);
}

// Prepara las rutas a partir de la ubicacion del ejecutable, sin cambiar el PATH.
int abrir(const std::wstring& modo) {
    wchar_t nombre[32768]={};
    DWORD n=GetModuleFileNameW(nullptr,nombre,32768);
    if(!n || n>=32768) return error(L"No se pudo encontrar la carpeta del programa.");
    std::wstring raiz=nombre;
    raiz=raiz.substr(0,raiz.find_last_of(L"\\/"));
    std::wstring datos=raiz+L"/CSVs del grupo";
    std::wstring haskell=raiz+L"/Codigo/haskell/build/programa_haskell.exe";
    std::wstring home=raiz+L"/Herramientas/SWI-Prolog";
    std::wstring prolog=home+L"/bin/swipl.exe";
    std::wstring programa=raiz+L"/Codigo/cpp/build/"+
        (modo==L"interfaz"?L"ProgramaG5.exe":L"programa_grupo.exe");
    std::vector<std::wstring> argumentos;
    if(modo==L"interfaz") argumentos={datos};
    else if(modo==L"haskell") programa=haskell;
    else if(modo==L"prolog") {
        programa=prolog;
        argumentos={L"--home="+home,L"-q",L"-s",raiz+L"/Codigo/prolog/4.3.1-4.3.2, 4.3.4-4.3.5 y Adicionales - Consultas del grupo.pl",L"-g",
            L"set_stream(user_input,encoding(utf8)),set_stream(user_output,encoding(utf8)),cargar_csv"};
    }
    for(const auto& ruta:{programa,haskell,prolog,home+L"/boot.prc",datos+L"/unidades.csv"}) {
        if(!archivo(ruta)) return error(L"Falta este archivo:\n"+ruta+L"\n\nExtraiga el ZIP completo y conserve sus carpetas.");
    }
    if(!SetEnvironmentVariableW(L"PP_DATOS",datos.c_str()) ||
       !SetEnvironmentVariableW(L"PP_HASKELL_EXE",haskell.c_str()) ||
       !SetEnvironmentVariableW(L"PP_SWIPL",prolog.c_str()) ||
       !SetEnvironmentVariableW(L"SWI_HOME_DIR",home.c_str())) {
        return error(L"Windows no pudo preparar las rutas del programa.");
    }

    // Mantiene los argumentos completos y conserva la entrada y salida de consola.
    std::wstring comando=consola::argumento(programa);
    for(const auto& valor:argumentos) comando+=L" "+consola::argumento(valor);
    STARTUPINFOW inicio={};inicio.cb=sizeof(inicio);
#ifdef ARRANQUE_CONSOLA
    inicio.dwFlags=STARTF_USESTDHANDLES;
    inicio.hStdInput=GetStdHandle(STD_INPUT_HANDLE);
    inicio.hStdOutput=GetStdHandle(STD_OUTPUT_HANDLE);
    inicio.hStdError=GetStdHandle(STD_ERROR_HANDLE);
#else
    STARTUPINFOW recibido={};GetStartupInfoW(&recibido);
    if(recibido.dwFlags&STARTF_USESHOWWINDOW) {
        inicio.dwFlags=STARTF_USESHOWWINDOW;inicio.wShowWindow=recibido.wShowWindow;
    }
#endif
    PROCESS_INFORMATION proceso={};
    if(!CreateProcessW(programa.c_str(),&comando[0],nullptr,nullptr,TRUE,0,nullptr,datos.c_str(),&inicio,&proceso)) {
        return error(L"No se pudo abrir el programa (Windows "+std::to_wstring(GetLastError())+L").");
    }
    CloseHandle(proceso.hThread);
    DWORD espera=WaitForSingleObject(proceso.hProcess,INFINITE),salida=1;
    bool resultado=espera==WAIT_OBJECT_0 && GetExitCodeProcess(proceso.hProcess,&salida);
    CloseHandle(proceso.hProcess);
    return resultado?static_cast<int>(salida):error(L"No se pudo comprobar el cierre del programa.");
}
}

#ifdef ARRANQUE_CONSOLA
int wmain(int argc,wchar_t* argv[]) {
    std::wstring modo=argc==2?argv[1]:L"cpp";
    if(!modo.empty()) CharLowerBuffW(&modo[0],static_cast<DWORD>(modo.size()));
    if(argc>2 || (modo!=L"cpp" && modo!=L"haskell" && modo!=L"prolog"))
        return arranque::error(L"Use ConsolaG5.exe o ConsolaG5.exe cpp, haskell o prolog.");
    return arranque::abrir(modo);
}
#else
int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR,int) {
    return arranque::abrir(L"interfaz");
}
#endif
