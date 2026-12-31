#define wmain pruebasVistasAnteriores
#include "pruebas_vistas_B.cpp"
#undef wmain

bool esperarTextoPaquete(const wchar_t* texto, bool salir=false) {
    ULONGLONG inicio=GetTickCount64();
    while(GetTickCount64()-inicio<15000) {
        bombearB();consultarSalida();
        if(textoDe(vista.salida).find(texto)!=std::wstring::npos&&(!salir||!vista.enCurso))return true;
        Sleep(20);
    }
    std::wcerr<<textoDe(vista.salida)<<L'\n';return false;
}
void respuestaPaquete(const wchar_t* texto){ponerEntrada(texto);enviar();}
int wmain(int argc,wchar_t* argv[]) {
    comprobarB(argc==3,"recibe paquete extraido y copia de sus CSV");
    std::wstring raiz=argv[1];vista.codigo=raiz+L"/Codigo";vista.datos=argv[2];
    SetCurrentDirectoryW(vista.datos.c_str());SetEnvironmentVariableW(L"PP_DATOS",vista.datos.c_str());
    SetEnvironmentVariableW(L"PP_HASKELL_EXE",(vista.codigo+L"/haskell/build/programa_haskell.exe").c_str());
    SetEnvironmentVariableW(L"PP_SWIPL",(raiz+L"/Herramientas/SWI-Prolog/bin/swipl.exe").c_str());
    SetEnvironmentVariableW(L"SWI_HOME_DIR",(raiz+L"/Herramientas/SWI-Prolog").c_str());
    SetEnvironmentVariableW(L"PP_GHC",L"no_instalado.exe");SetEnvironmentVariableW(L"PP_RUNGHC",L"no_instalado.exe");
    wchar_t sistema[MAX_PATH]={};GetSystemDirectoryW(sistema,MAX_PATH);SetEnvironmentVariableW(L"PATH",sistema);
    wchar_t hallada[MAX_PATH]={};comprobarB(!SearchPathW(nullptr,L"ghc.exe",nullptr,MAX_PATH,hallada,nullptr)&&!SearchPathW(nullptr,L"swipl.exe",nullptr,MAX_PATH,hallada,nullptr),"PATH de prueba no contiene GHC ni SWI-Prolog instalados");
    auto inicial=datosB();preparar(GetModuleHandleW(nullptr));
    HWND ventana=CreateWindowExW(WS_EX_CONTROLPARENT,L"ProyectoG5",L"Prueba del paquete",WS_OVERLAPPEDWINDOW,0,0,1480,940,nullptr,nullptr,interfaz::app.instancia,nullptr);
    comprobarB(ventana&&diseno.registros[0].size()==8&&diseno.registros[2].size()==3,"la interfaz carga los CSV del paquete trasladado");
    mostrarPagina(8);seleccionarB(diseno.origen,L"P04");seleccionarB(diseno.destino,L"P06");seleccionarB(diseno.camion,L"U02");iniciarConsultaVista(CONSULTA_RUTAS);
    comprobarB(esperarB()&&diseno.rutas.size()==2&&diseno.rutas[0]==std::vector<std::string>({"P04 -> P08 -> P06","5.20","17","18.46"}),"rutas y costos exactos con Haskell compilado sin GHC");
    mostrarPagina(5);comprobarB(esperarB()&&diseno.calculos.size()==3&&diseno.calculos[1][3]=="41.20","combustible del paquete conserva el faltante de 120 km");
    mostrarPagina(10);comprobarB(esperarB()&&diseno.cargas.size()==3&&diseno.cargas[1]==std::vector<std::string>({"U02","0","1800"}),"reporte del paquete distingue asignado y entregado");
    mostrarPagina(7);seleccionarLenguaje(0);comprobarB(iniciarSesion(),"abre consola C++ del paquete");
    respuestaPaquete(L"4");respuestaPaquete(L"0");comprobarB(esperarTextoPaquete(L"Unidad con mas pedidos",true),"el reporte general de Juan funciona desde consola");
    seleccionarLenguaje(1);comprobarB(iniciarSesion(),"abre consola Haskell sin runghc");
    respuestaPaquete(L"4");respuestaPaquete(L"R02");respuestaPaquete(L"0");comprobarB(esperarTextoPaquete(L"S/ 18.46",true),"la consola Haskell compilada conserva el resumen del pedido");
    seleccionarLenguaje(2);comprobarB(iniciarSesion(),"abre Prolog incluido en el paquete");
    respuestaPaquete(L"(current_prolog_flag(home,H),downcase_atom(H,L),sub_atom(L,_,_,_,'herramientas/swi-prolog')->(write(home_),writeln(correcto));writeln(fallo_home)).");
    comprobarB(esperarTextoPaquete(L"home_correcto"),"Prolog utiliza los recursos internos del paquete y no la instalacion local");
    respuestaPaquete(L"(alcanzable(p01,p08)->(write(conectividad_),writeln(correcta));writeln(fallo)).");
    comprobarB(esperarTextoPaquete(L"conectividad_correcta"),"Prolog consulta la conectividad con sus CSV");
    respuestaPaquete(L"requiere_mantenimiento(u02,K),write(K),nl.");comprobarB(esperarTextoPaquete(L"1500"),"Prolog obtiene los 1500 km excedidos de U02");
    respuestaPaquete(L"halt.");comprobarB(esperarTextoPaquete(L"1500",true),"la sesion Prolog cierra normalmente");
    comprobarB(datosB()==inicial,"consultas y tres consolas conservan los siete CSV");
    mostrarPagina(4);filaB(L"R02");abrirOperacionVista(ASIGNAR_UNIDAD);campoB(0,L"R02");campoB(1,L"U02");guardarOperacionVista();
    comprobarB(esperarB()&&!diseno.dialogo&&contarEstado(diseno.registros[3],5,"asignado")==2,"el paquete asigna y guarda pedido y camion");
    filaB(L"R02");abrirOperacionVista(ENTREGAR);campoB(0,L"R02");guardarOperacionVista();
    comprobarB(esperarB()&&!diseno.dialogo&&contarEstado(diseno.registros[2],4,"disponible")==2,"el paquete entrega el pedido y libera su camion");
    mostrarPagina(6);interfaz::abrirFormulario(true);seleccionarB(interfaz::app.campos[0],L"U02");interfaz::adaptarUnidad();
    SetWindowTextW(interfaz::app.campos[4],L"S01");SetWindowTextW(interfaz::app.campos[5],L"2026-11-16");SetWindowTextW(interfaz::app.campos[6],L"Cambio de aceite, prueba de paquete");
    comprobarB(interfaz::guardarFormulario(),"servicio del paquete guarda kilometraje e historial");
    mostrarPagina(7);seleccionarLenguaje(2);comprobarB(iniciarSesion(),"Prolog vuelve a cargar despues del servicio");
    respuestaPaquete(L"(requiere_mantenimiento(u02,_)->writeln(fallo_servicio);(write(servicio_),writeln(correcto))).");
    comprobarB(esperarTextoPaquete(L"servicio_correcto"),"el servicio guardado deja de estar pendiente al recargar Prolog");
    respuestaPaquete(L"halt.");esperarTextoPaquete(L"servicio_correcto",true);
    DestroyWindow(ventana);interfaz::liberar();
    std::cout<<"Paquete: "<<aprobadasB<<" comprobaciones aprobadas.\n";
    return 0;
}
