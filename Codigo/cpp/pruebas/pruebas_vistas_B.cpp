#define INTERFAZ_GRUPO_SIN_MAIN
#include "../interfaz_grupo.cpp"
#include <iterator>
using namespace escritorio;
int aprobadasB=0;
void comprobarB(bool c,const char* nombre){if(!c){std::cerr<<"FALLO: "<<nombre<<"\n"<<diseno.salidaTrabajo;std::exit(1);}++aprobadasB;std::cout<<"OK: "<<nombre<<'\n';}
std::vector<std::string> datosB(){std::vector<std::string> v;for(const char* n:{"puntos.csv","conexiones.csv","unidades.csv","pedidos.csv","combustible.csv","mantenimiento.csv","historial_mantenimiento.csv"}){std::ifstream f(n,std::ios::binary);v.push_back(std::string(std::istreambuf_iterator<char>(f),{}));}return v;}
void bombearB(){MSG m;while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageW(&m);}consultarVista();}
bool esperarB(){ULONGLONG t=GetTickCount64();while(diseno.trabajo!=SIN_TRABAJO&&GetTickCount64()-t<30000){bombearB();Sleep(20);}return diseno.trabajo==SIN_TRABAJO;}
void seleccionarB(HWND c,const wchar_t* texto){LRESULT i=SendMessageW(c,CB_FINDSTRINGEXACT,-1,reinterpret_cast<LPARAM>(texto));SendMessageW(c,CB_SETCURSEL,i,0);}
void campoB(size_t i,const wchar_t* valor){const auto& c=diseno.camposFormulario[i];if(c.opciones.empty())SetWindowTextW(diseno.campos[i],valor);else for(size_t j=0;j<c.opciones.size();++j)if(c.opciones[j].first==valor)SendMessageW(diseno.campos[i],CB_SETCURSEL,j,0);}
void filaB(const wchar_t* codigo){for(int i=0;i<ListView_GetItemCount(vista.tabla);++i)if(celdaVista(vista.tabla,i,0)==codigo){ListView_SetItemState(vista.tabla,i,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);actualizarSeleccionVista();return;}}
// Dibuja solo la ventana propia y sus controles, incluso cuando estan ocultos.
void renderizarB(HWND ventana,HDC dc){
    SendMessageW(ventana,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(dc),PRF_CLIENT|PRF_ERASEBKGND);
    for(HWND hijo=GetWindow(ventana,GW_CHILD);hijo;hijo=GetWindow(hijo,GW_HWNDNEXT)){
        if(!(GetWindowLongPtrW(hijo,GWL_STYLE)&WS_VISIBLE))continue;
        RECT r;GetWindowRect(hijo,&r);MapWindowPoints(nullptr,ventana,reinterpret_cast<POINT*>(&r),2);
        int anterior=SaveDC(dc);POINT origen;GetViewportOrgEx(dc,&origen);SetViewportOrgEx(dc,origen.x+r.left,origen.y+r.top,nullptr);IntersectClipRect(dc,0,0,r.right-r.left,r.bottom-r.top);
        if(hijo==vista.mantenimiento){renderizarB(hijo,dc);}
        else SendMessageW(hijo,WM_PRINT,reinterpret_cast<WPARAM>(dc),PRF_CLIENT|PRF_NONCLIENT|PRF_CHILDREN|PRF_ERASEBKGND);
        RestoreDC(dc,anterior);
    }
}
void capturarB(HWND ventana,const char* nombre){
    RECT r;GetClientRect(ventana,&r);HDC origen=GetDC(ventana),dc=CreateCompatibleDC(origen);BITMAPINFO info={};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=r.right;info.bmiHeader.biHeight=-r.bottom;info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;void* bits=nullptr;
    HBITMAP mapa=CreateDIBSection(origen,&info,DIB_RGB_COLORS,&bits,nullptr,0);HGDIOBJ anterior=SelectObject(dc,mapa);
    renderizarB(ventana,dc);
    BITMAPFILEHEADER cabecera={};cabecera.bfType=0x4d42;cabecera.bfOffBits=sizeof(cabecera)+sizeof(BITMAPINFOHEADER);cabecera.bfSize=cabecera.bfOffBits+r.right*r.bottom*4;
    std::ofstream f(nombre,std::ios::binary);f.write(reinterpret_cast<const char*>(&cabecera),sizeof(cabecera));f.write(reinterpret_cast<const char*>(&info.bmiHeader),sizeof(BITMAPINFOHEADER));f.write(static_cast<const char*>(bits),r.right*r.bottom*4);
    SelectObject(dc,anterior);DeleteObject(mapa);DeleteDC(dc);ReleaseDC(ventana,origen);
}
int wmain(int argc,wchar_t* argv[]){
    comprobarB(argc==5,"recibe rutas de datos, codigo y herramientas");vista.datos=argv[1];vista.codigo=argv[2];SetCurrentDirectoryW(vista.datos.c_str());SetEnvironmentVariableW(L"PP_DATOS",vista.datos.c_str());SetEnvironmentVariableW(L"PP_RUNGHC",argv[3]);SetEnvironmentVariableW(L"PP_GHC",(padre(argv[3])+L"/ghc.exe").c_str());SetEnvironmentVariableW(L"PP_SWIPL",argv[4]);
    preparar(GetModuleHandleW(nullptr));HWND ventana=CreateWindowExW(WS_EX_CONTROLPARENT,L"ProyectoG5",L"Revision del diseno B",WS_OVERLAPPEDWINDOW,0,0,1480,940,nullptr,nullptr,interfaz::app.instancia,nullptr);comprobarB(ventana!=nullptr,"crea la ventana B");
    auto inicial=datosB();capturarB(ventana,"01_resumen.bmp");comprobarB(diseno.registros[0].size()==8&&pendientesMantenimientoVista()==1&&riesgosAltosVista()==2,"indicadores reales del resumen");
    mostrarPagina(1);SetWindowTextW(diseno.buscar,L"Gardenias");comprobarB(ListView_GetItemCount(vista.tabla)==1&&celdaVista(vista.tabla,0,0)==L"P04","busqueda por nombre encuentra el punto exacto");SetWindowTextW(diseno.buscar,L"");capturarB(ventana,"02_puntos.bmp");
    mostrarPagina(3);filaB(L"U02");comandoVista(ACCION_EXTRA,0);comprobarB(ListView_GetNextItem(interfaz::app.tabla,-1,LVNI_SELECTED)==1,"el acceso a mantenimiento conserva el camion seleccionado");
    mostrarPagina(2);filaB(L"P04");capturarB(ventana,"03_conexiones.bmp");mostrarPagina(3);capturarB(ventana,"04_camiones.bmp");
    mostrarPagina(4);comandoVista(FILTRO_PEDIDOS+1,0);comprobarB(ListView_GetItemCount(vista.tabla)==3,"filtro de pedidos pendientes");filaB(L"R02");comprobarB(textoDe(diseno.camion)==L"U02","ofrece el camion compatible con el pedido");capturarB(ventana,"05_pedidos.bmp");
    comandoVista(FILTRO_PEDIDOS+2,0);comprobarB(ListView_GetItemCount(vista.tabla)==1&&celdaVista(vista.tabla,0,0)==L"R01","filtro de asignados");comandoVista(FILTRO_PEDIDOS+3,0);comprobarB(ListView_GetItemCount(vista.tabla)==2,"filtro de entregados");comandoVista(FILTRO_PEDIDOS,0);
    mostrarPagina(8);seleccionarB(diseno.origen,L"P04");seleccionarB(diseno.destino,L"P06");seleccionarB(diseno.camion,L"U02");iniciarConsultaVista(CONSULTA_RUTAS);comprobarB(esperarB()&&diseno.rutas.size()==2,"obtiene las dos rutas del Haskell real");comprobarB(diseno.rutas[0]==std::vector<std::string>({"P04 -> P08 -> P06","5.20","17","18.46"})&&diseno.rutas[1][1]=="30.35"&&diseno.rutas[1][3]=="107.74","rutas, distancias, tiempos y costos exactos");capturarB(ventana,"06_rutas.bmp");comandoVista(ORIGEN_RUTA,CBN_SELCHANGE);comprobarB(diseno.rutas.empty()&&!diseno.rutasConsultadas,"cambiar el recorrido retira el resultado anterior");
    seleccionarB(diseno.origen,L"P01");seleccionarB(diseno.destino,L"P01");iniciarConsultaVista(CONSULTA_RUTAS);comprobarB(esperarB()&&diseno.rutas.size()==1&&diseno.rutas[0][1]=="0.00"&&diseno.rutas[0][2]=="0"&&diseno.rutas[0][3]=="0.00","ruta de un punto sin distancia ni costo");
    mostrarPagina(5);iniciarConsultaVista(CONSULTA_FUEL);comprobarB(esperarB()&&diseno.calculos.size()==3,"consulta combustible mediante Haskell");bool faltante=false;for(const auto& c:diseno.calculos)if(c[0]=="U02")faltante=c[2]=="91.20"&&c[3]=="41.20"&&c[4]=="Faltante";comprobarB(faltante,"faltante exacto de U02 para 120 km");filaB(L"U02");capturarB(ventana,"11_combustible.bmp");
    SetWindowTextW(diseno.distancia,L"0");iniciarConsultaVista(CONSULTA_FUEL);comprobarB(esperarB()&&diseno.calculos.size()==3&&diseno.calculos[0][2]=="0.00"&&diseno.calculos[1][3]=="0.00","distancia cero es valida en la consulta de combustible");
    SetWindowTextW(diseno.distancia,L"+120");iniciarConsultaVista(CONSULTA_FUEL);comprobarB(esperarB()&&diseno.calculos.size()==3&&diseno.calculos[1][2]=="91.20","consulta convierte el numero validado sin perder su valor");
    mostrarPagina(9);capturarB(ventana,"12_riesgo.bmp");mostrarPagina(10);comprobarB(esperarB()&&diseno.cargas.size()==3&&diseno.prioridades.size()==3,"reportes cargan los resultados de Haskell");comprobarB(diseno.cargas[1]==std::vector<std::string>({"U02","0","1800"})&&diseno.resumenReciclaje.find(L"900.00")!=std::wstring::npos,"reporte separa carga actual y reciclaje entregado");capturarB(ventana,"13_reportes.bmp");
    mostrarPagina(6);capturarB(ventana,"07_mantenimiento.bmp");interfaz::abrirFormulario(false);capturarB(interfaz::app.dialogo,"08_actualizar_km.bmp");interfaz::cerrarFormulario();interfaz::abrirFormulario(true);capturarB(interfaz::app.dialogo,"09_registrar_servicio.bmp");interfaz::cerrarFormulario();interfaz::mostrarHistorial();capturarB(ventana,"10_historial.bmp");
    mostrarPagina(7);seleccionarLenguaje(1);comprobarB(iniciarSesion(),"abre Haskell desde la consola del diseno B");
    {ULONGLONG inicio=GetTickCount64();while(textoDe(vista.salida).find(L"Seleccione una opcion:")==std::wstring::npos&&GetTickCount64()-inicio<30000){bombearB();consultarSalida();Sleep(20);}}
    ponerEntrada(L"4");enviar();ponerEntrada(L"R02");enviar();
    {ULONGLONG inicio=GetTickCount64();while(textoDe(vista.salida).find(L"R02 (alta), R04 (alta), R05 (baja)")==std::wstring::npos&&GetTickCount64()-inicio<30000){bombearB();consultarSalida();Sleep(20);}}
    comprobarB(textoDe(vista.salida).find(L"S/ 18.46")!=std::wstring::npos,"resumen exigido aparece en la consola real");capturarB(ventana,"14_consola.bmp");ponerEntrada(L"0");enviar();
    {ULONGLONG inicio=GetTickCount64();while(vista.enCurso&&GetTickCount64()-inicio<30000){bombearB();consultarSalida();Sleep(20);}}
    comprobarB(datosB()==inicial,"navegacion, calculos y capturas conservan los siete CSV");
    mostrarPagina(1);
    for(OperacionVista o:{NUEVO_PUNTO,NUEVA_CONEXION,NUEVA_UNIDAD,NUEVO_PEDIDO,CAMBIAR_CONEXION,CAMBIAR_ESPECIALIDAD,CAMBIAR_RESIDUO,ASIGNAR_UNIDAD,ENTREGAR,ABASTECER,CONSUMIR,CONTROL_FUEL,CAMBIAR_DIAS,PRIORIZAR}){abrirOperacionVista(o);if(!diseno.camposFormulario.empty()&&diseno.camposFormulario[0].opciones.empty())campoB(0,L"Texto sin guardar");comprobarB(diseno.dialogo!=nullptr,"abre un formulario del programa existente");cerrarOperacionVista();comprobarB(datosB()==inicial&&diseno.trabajo==SIN_TRABAJO,"cancelar formulario conserva datos y no abre procesos");}
    abrirOperacionVista(NUEVO_PUNTO);campoB(0,L"p01");campoB(1,L"Duplicado");campoB(2,L"residencial");campoB(3,L"Surco");guardarOperacionVista();comprobarB(esperarB()&&diseno.dialogo&&textoDe(diseno.error).find(L"Ya existe")!=std::wstring::npos&&datosB()==inicial,"rechazo real de C++ conserva el formulario y todos los CSV");cerrarOperacionVista();
    abrirOperacionVista(NUEVO_PUNTO);campoB(0,L"P09");campoB(1,L"Zona con coma, prueba");campoB(2,L"residencial");campoB(3,L"Surco");guardarOperacionVista();comprobarB(esperarB()&&!diseno.dialogo&&diseno.registros[0].size()==9,"registra desde el formulario y recarga el punto guardado por C++");
    const auto antesBloqueo=datosB();abrirOperacionVista(NUEVO_PUNTO);campoB(0,L"P10");campoB(1,L"No debe guardarse");campoB(2,L"residencial");campoB(3,L"Surco");DWORD atributos=GetFileAttributesW(L"pedidos.csv");SetFileAttributesW(L"pedidos.csv",atributos|FILE_ATTRIBUTE_READONLY);guardarOperacionVista();bool termino=esperarB();SetFileAttributesW(L"pedidos.csv",atributos);comprobarB(termino&&diseno.dialogo&&textoDe(diseno.error).find(L"No se puede escribir")!=std::wstring::npos&&datosB()==antesBloqueo,"fallo de guardado muestra el motivo y conserva los siete CSV");cerrarOperacionVista();
    mostrarPagina(8);iniciarConsultaVista(CONSULTA_RUTAS);mostrarPagina(1);comprobarB(diseno.trabajo==SIN_TRABAJO&&datosB()==antesBloqueo,"cambiar de pantalla cancela la consulta sin escribir");
    mostrarPagina(8);SetEnvironmentVariableW(L"PP_GHC",L"herramienta_inexistente.exe");iniciarConsultaVista(CONSULTA_RUTAS);comprobarB(diseno.trabajo==SIN_TRABAJO&&vista.aviso.find(L"No se pudo abrir")!=std::wstring::npos&&datosB()==antesBloqueo,"una herramienta ausente se informa sin bloquear las otras pantallas");SetEnvironmentVariableW(L"PP_GHC",(padre(argv[3])+L"/ghc.exe").c_str());
    mostrarPagina(4);comandoVista(FILTRO_PEDIDOS+1,0);filaB(L"R02");abrirOperacionVista(ASIGNAR_UNIDAD);campoB(0,L"R02");campoB(1,L"U02");guardarOperacionVista();comprobarB(esperarB()&&!diseno.dialogo&&contarEstado(diseno.registros[3],5,"asignado")==2&&contarEstado(diseno.registros[2],4,"ocupada")==2,"asignacion del formulario guarda pedido y camion");
    comandoVista(FILTRO_PEDIDOS+2,0);filaB(L"R02");abrirOperacionVista(ENTREGAR);campoB(0,L"R02");guardarOperacionVista();comprobarB(esperarB()&&!diseno.dialogo&&contarEstado(diseno.registros[3],5,"entregado")==3&&contarEstado(diseno.registros[2],4,"disponible")==2,"entrega del formulario libera el camion");
    mostrarPagina(6);if(interfaz::app.historial)interfaz::mostrarHistorial();
    for(const wchar_t* unidad:{L"U02",L"U03"}){
        interfaz::abrirFormulario(true);seleccionarB(interfaz::app.campos[0],unidad);interfaz::adaptarUnidad();SetWindowTextW(interfaz::app.campos[4],std::wstring(unidad)==L"U02"?L"S01":L"S02");SetWindowTextW(interfaz::app.campos[5],L"2026-11-16");SetWindowTextW(interfaz::app.campos[6],L"Cambio de aceite y filtros, prueba");
        comprobarB(interfaz::guardarFormulario(),"registra el servicio desde su formulario existente");
    }
    interfaz::mostrarHistorial();comprobarB(ListView_GetItemCount(interfaz::app.tabla)==2,"historial recupera los dos servicios guardados");
    seleccionarB(interfaz::app.filtroHistorial,L"U02");SendMessageW(interfaz::app.ventana,WM_COMMAND,MAKEWPARAM(interfaz::FILTRO_HISTORIAL,CBN_SELCHANGE),0);comprobarB(ListView_GetItemCount(interfaz::app.tabla)==1&&celdaVista(interfaz::app.tabla,0,0)==L"S01","historial filtra por camion");
    const auto serviciosGuardados=datosB();SetWindowTextW(interfaz::app.buscarHistorial,L"S02");comprobarB(ListView_GetItemCount(interfaz::app.tabla)==0,"historial indica ausencia de coincidencias");seleccionarB(interfaz::app.filtroHistorial,L"Todos");interfaz::filasHistorial();comprobarB(ListView_GetItemCount(interfaz::app.tabla)==1&&celdaVista(interfaz::app.tabla,0,1)==L"U03","historial busca por codigo del servicio");
    SetWindowTextW(interfaz::app.buscarHistorial,L"");comprobarB(datosB()==serviciosGuardados,"filtrar historial no cambia ningun CSV");capturarB(ventana,"10_historial.bmp");
    for(int ancho:{1220,1480}){SetWindowPos(ventana,nullptr,0,0,px(ancho),px(780),SWP_NOMOVE|SWP_NOZORDER);mostrarPagina(8);RECT t;GetWindowRect(diseno.consultar,&t);RECT c;GetClientRect(ventana,&c);comprobarB(t.right-t.left>px(160)&&c.right>=px(1200),"controles de consulta conservan espacio al reducir la ventana");}
    DestroyWindow(ventana);interfaz::liberar();std::cout<<"Vistas B: "<<aprobadasB<<" comprobaciones aprobadas.\n";return 0;
}
