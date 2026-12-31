#include <windows.h>
#include <commctrl.h>
#include <iostream>
#include <vector>
#include "../consola_procesos.h"

struct VentanasPropias {
    std::vector<DWORD> procesos;
    HWND ventana=nullptr;
};
BOOL CALLBACK encontrarPropia(HWND ventana,LPARAM dato) {
    auto& prueba=*reinterpret_cast<VentanasPropias*>(dato);
    DWORD pid=0;GetWindowThreadProcessId(ventana,&pid);
    bool propio=false;for(DWORD id:prueba.procesos)if(id==pid)propio=true;
    if(!propio)return TRUE;
    wchar_t clase[80]={};GetClassNameW(ventana,clase,80);
    if(std::wstring(clase)==L"ProyectoG5")prueba.ventana=ventana;
    return TRUE;
}

// Examina y cierra solamente la ventana del proceso creado por esta prueba.
int wmain(int argc,wchar_t* argv[]) {
    if(argc!=3)return 1;
    wchar_t sistema[MAX_PATH]={};GetSystemDirectoryW(sistema,MAX_PATH);
    SetEnvironmentVariableW(L"PATH",sistema);
    SetEnvironmentVariableW(L"PP_GHC",L"no_instalado.exe");
    SetEnvironmentVariableW(L"PP_RUNGHC",L"no_instalado.exe");
    SetEnvironmentVariableW(L"PP_HASKELL_EXE",nullptr);
    SetEnvironmentVariableW(L"PP_SWIPL",nullptr);
    SetEnvironmentVariableW(L"SWI_HOME_DIR",nullptr);
    HANDLE grupo=CreateJobObjectW(nullptr,nullptr);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limites={};
    limites.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if(!grupo||!SetInformationJobObject(grupo,JobObjectExtendedLimitInformation,&limites,sizeof(limites)))return 2;
    STARTUPINFOW inicio={};inicio.cb=sizeof(inicio);inicio.dwFlags=STARTF_USESHOWWINDOW;inicio.wShowWindow=SW_HIDE;
    PROCESS_INFORMATION proceso={};std::wstring comando=consola::argumento(argv[1]);
    if(!CreateProcessW(argv[1],&comando[0],nullptr,nullptr,FALSE,CREATE_SUSPENDED,nullptr,argv[2],&inicio,&proceso)) {
        std::cerr<<"FALLO: no se abrio el acceso de la interfaz; Windows "<<GetLastError()<<'\n';CloseHandle(grupo);return 3;
    }
    if(!AssignProcessToJobObject(grupo,proceso.hProcess)) {
        TerminateProcess(proceso.hProcess,1);CloseHandle(proceso.hThread);CloseHandle(proceso.hProcess);CloseHandle(grupo);return 4;
    }
    ResumeThread(proceso.hThread);CloseHandle(proceso.hThread);
    VentanasPropias prueba;ULONGLONG inicioEspera=GetTickCount64();bool correcto=false;
    while(!correcto&&GetTickCount64()-inicioEspera<15000) {
        std::vector<ULONG_PTR> memoria(128);
        auto* ids=reinterpret_cast<JOBOBJECT_BASIC_PROCESS_ID_LIST*>(memoria.data());
        if(QueryInformationJobObject(grupo,JobObjectBasicProcessIdList,ids,static_cast<DWORD>(memoria.size()*sizeof(ULONG_PTR)),nullptr)) {
            prueba.procesos.clear();for(DWORD i=0;i<ids->NumberOfProcessIdsInList;++i)prueba.procesos.push_back(static_cast<DWORD>(ids->ProcessIdList[i]));
            EnumWindows(encontrarPropia,reinterpret_cast<LPARAM>(&prueba));
        }
        HWND tabla=prueba.ventana?GetDlgItem(prueba.ventana,600):nullptr;
        correcto=tabla&&SendMessageW(tabla,LVM_GETITEMCOUNT,0,0)==3;
        if(!correcto)Sleep(20);
    }
    if(prueba.ventana)PostMessageW(prueba.ventana,WM_CLOSE,0,0);
    DWORD salida=1;bool termino=WaitForSingleObject(proceso.hProcess,5000)==WAIT_OBJECT_0;
    if(termino)GetExitCodeProcess(proceso.hProcess,&salida);
    CloseHandle(proceso.hProcess);CloseHandle(grupo);
    if(!correcto||!termino||salida!=0) {
        std::cerr<<"FALLO: datos="<<correcto<<", cierre="<<termino<<", salida="<<salida<<".\n";return 5;
    }
    std::cout<<"OK: ProgramaG5.exe abre la interfaz desde otra carpeta y cierra sin guardar.\n";
    return 0;
}
