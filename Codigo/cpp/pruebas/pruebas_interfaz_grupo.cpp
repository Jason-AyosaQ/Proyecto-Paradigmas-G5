#define INTERFAZ_GRUPO_SIN_MAIN
#include "../interfaz_grupo.cpp"
#include <cstdlib>
#include <iterator>

using namespace escritorio;
int aprobadas = 0;
void comprobar(bool condicion, const char* nombre) {
    if (!condicion) { std::cerr << "FALLO: " << nombre << '\n'; cerrarSesion(); std::exit(1); }
    ++aprobadas; std::cout << "OK: " << nombre << '\n';
}
std::string archivo(const char* nombre) {
    std::ifstream f(nombre,std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(f),std::istreambuf_iterator<char>());
}
std::vector<std::string> datos() {
    std::vector<std::string> valores;
    for (const char* nombre : {"puntos.csv","conexiones.csv","unidades.csv","pedidos.csv","combustible.csv","mantenimiento.csv","historial_mantenimiento.csv"}) valores.push_back(archivo(nombre));
    return valores;
}
std::wstring celda(int fila,int columna) {
    wchar_t valor[4096]={};ListView_GetItemText(vista.tabla,fila,columna,valor,4096);return valor;
}
void responder(const wchar_t* respuesta) { ponerEntrada(respuesta); SendMessageW(vista.salida, WM_KEYDOWN, VK_RETURN, 0); }
void bombear() {
    MSG msj;
    while (PeekMessageW(&msj,nullptr,0,0,PM_REMOVE)) { TranslateMessage(&msj);DispatchMessageW(&msj); }
    consultarSalida();
}
bool esperar(const std::wstring& esperado,bool terminar=false) {
    ULONGLONG inicio=GetTickCount64();
    while (GetTickCount64()-inicio<30000) {
        bombear();
        if (textoDe(vista.salida).find(esperado)!=std::wstring::npos && (!terminar || !vista.enCurso)) return true;
        Sleep(20);
    }
    std::wcerr << textoDe(vista.salida) << L'\n';return false;
}
void abrir(int lenguaje) {
    mostrarPagina(7);seleccionarLenguaje(lenguaje);
    comprobar(iniciarSesion(),"abre el programa real en la consola integrada");
}
int wmain(int argc,wchar_t* argv[]) {
    comprobar(argc==5,"recibe rutas de datos, codigo y herramientas");
    vista.datos=argv[1];vista.codigo=argv[2];
    SetEnvironmentVariableW(L"PP_RUNGHC",argv[3]);SetEnvironmentVariableW(L"PP_SWIPL",argv[4]);
    comprobar(SetCurrentDirectoryW(vista.datos.c_str())!=FALSE,"abre copia de prueba con ruta Unicode y espacios");
    const auto originales=datos();
    preparar(GetModuleHandleW(nullptr));
    HWND ventana=CreateWindowExW(WS_EX_CONTROLPARENT,L"ProyectoG5",L"Pruebas del grupo",WS_OVERLAPPEDWINDOW,
        0,0,1360,840,nullptr,nullptr,interfaz::app.instancia,nullptr);
    comprobar(ventana && vista.pagina==0 && ListView_GetItemCount(vista.tabla)==3,"resumen muestra el estado de los tres camiones");
    comprobar(diseno.registros[0].size()==8 && diseno.registros[2].size()==3 && diseno.registros[6].empty() && celda(0,2)==L"ocupada","resumen usa cantidades reales, estados e historial vacio");
    for (int i=0;i<8;++i) comprobar(textoDe(vista.navegacion[i])==(i==1?L"Puntos y conexiones":secciones[i]),"nombre visible de cada seccion");
    mostrarPagina(1);comprobar(ListView_GetItemCount(vista.tabla)==8 && celda(0,1)==L"Mercado Jorge Chavez","tabla de puntos conserva los lugares");
    mostrarPagina(2);comprobar(ListView_GetItemCount(vista.tabla)==12 && celda(3,4)==L"cerrada","tabla conserva conexiones y cierres");
    mostrarPagina(3);comprobar(ListView_GetItemCount(vista.tabla)==3 && celda(0,3)==L"4.44" && celda(1,3)==L"3.55","camiones muestran costos actualizados sin cambiar campos");
    mostrarPagina(4);comprobar(ListView_GetItemCount(vista.tabla)==6 && celda(1,7)==L"reciclable","pedidos conservan tipo de residuo");
    mostrarPagina(5);comprobar(ListView_GetItemCount(vista.tabla)==3 && celda(2,3)==L"0.76","combustible muestra consumo corregido");
    comprobar(datos()==originales,"navegar y consultar tablas no cambia ningun CSV");
    mostrarPagina(6);
    comprobar(vista.mantenimiento && interfaz::app.integrada && ListView_GetItemCount(interfaz::app.tabla)==3,"mantenimiento aparece dentro de la ventana del grupo");
    interfaz::abrirFormulario(false);
    mostrarPagina(7);comprobar(vista.pagina==6 && interfaz::app.dialogo,"un formulario abierto impide cambiar de seccion");
    interfaz::cerrarFormulario();comprobar(datos()==originales,"cancelar formulario integrado conserva los siete CSV");
    mostrarPagina(7);
    comprobar(textoDe(vista.lenguajes[0])==L"C++" && textoDe(vista.lenguajes[1])==L"Haskell" && textoDe(vista.lenguajes[2])==L"Prolog","pestanas identifican los tres programas");
    comprobar(vista.respuesta==vista.salida && !(GetWindowLongPtrW(vista.salida,GWL_STYLE)&ES_READONLY),"la escritura ocurre dentro de la terminal");
    comprobar(!(GetWindowLongPtrW(vista.selector,GWL_STYLE)&WS_VISIBLE),"el selector antiguo no aparece junto a las pestanas");
    comprobar(SendMessageW(vista.salida,WM_GETFONT,0,0)==reinterpret_cast<LRESULT>(vista.monoespaciada),"terminal usa una fuente de ancho fijo");
    for (int ancho : {1220,1680}) {
        SetWindowPos(ventana,nullptr,0,0,px(ancho),px(840),SWP_NOMOVE|SWP_NOZORDER);
        comprobar(vista.cajaTerminal.right<vista.cajaAyuda.left && vista.cajaTerminal.bottom==vista.cajaAyuda.bottom && vista.cajaTerminal.right-vista.cajaTerminal.left>px(700),"terminal y ayuda se adaptan sin superponerse");
    }
    seleccionarLenguaje(2);
    comprobar(textoDe(vista.referencia).find(L"alcanzable(p01,p08).")!=std::wstring::npos && textoDe(vista.referencia).find(L"Variables")==std::wstring::npos,"ayuda Prolog muestra consultas ejecutables con los codigos correctos");
    SendMessageW(ventana,WM_COMMAND,CODIGOS,0);
    comprobar(textoDe(vista.referencia).find(L"p08  Base Marzano Petramas")!=std::wstring::npos && textoDe(vista.referencia).find(L"u03")!=std::wstring::npos && textoDe(vista.referencia).find(L"r06")!=std::wstring::npos,"referencia recupera todos los codigos desde los CSV");
    seleccionarLenguaje(1);
    comprobar(textoDe(vista.referencia).find(L"4.2.7")!=std::wstring::npos && textoDe(vista.referencia).find(L"U03")!=std::wstring::npos,"ayuda Haskell explica el resumen y conserva las mayusculas");
    abrir(0);comprobar(esperar(L"Seleccione una opcion:"),"C++ muestra preguntas antes de recibir la respuesta");
    seleccionarLenguaje(2);
    comprobar(lenguajeActual()==0 && vista.sesion.activa(),"cambiar de pestana no interrumpe una sesion abierta");
    const std::wstring salidaInicial=textoDe(vista.salida);
    SendMessageW(vista.salida,EM_SETSEL,0,1);SendMessageW(vista.salida,WM_CLEAR,0,0);
    SendMessageW(vista.salida,WM_KEYDOWN,VK_DELETE,0);SendMessageW(vista.salida,WM_CUT,0,0);
    comprobar(textoDe(vista.salida)==salidaInicial,"cortar y borrar no modifican la salida anterior");
    SendMessageW(vista.salida,EM_SETSEL,vista.limiteEntrada,vista.limiteEntrada);
    SendMessageW(vista.salida,WM_CHAR,VK_BACK,0);
    comprobar(textoDe(vista.salida)==salidaInicial,"retroceso no borra el indicador del programa");
    SendMessageW(vista.salida,WM_CHAR,L'4',0);
    comprobar(entradaActual()==L"4" && textoDe(vista.salida)==salidaInicial+L"4","se puede escribir una opcion al final del texto real");
    SendMessageW(vista.salida,WM_KEYDOWN,VK_RETURN,0);
    comprobar(esperar(L"Puntos registrados: 8"),"Enter envia lo escrito dentro de la terminal");
    responder(L"4");comprobar(esperar(L"Unidades disponibles: 2 de 3"),"reporte C++ funciona dentro de la ventana");
    mostrarAyuda(true);
    comprobar(SendMessageW(vista.listaHistorial,LB_GETCOUNT,0,0)==2,"historial conserva las respuestas de esta sesion");
    SendMessageW(vista.listaHistorial,LB_SETCURSEL,0,0);usarHistorial();
    comprobar(entradaActual()==L"4" && datos()==originales,"recuperar historial solo escribe el borrador y no ejecuta");
    ponerEntrada(L"borrador");recorrerHistorial(true);
    comprobar(entradaActual()==L"4","flecha arriba recupera una respuesta anterior");
    recorrerHistorial(false);comprobar(entradaActual()==L"borrador","flecha abajo recupera el borrador sin enviarlo");
    ponerEntrada(L"");mostrarAyuda(false);
    responder(L"0");comprobar(esperar(L"Codigo de salida: 0",true),"0 termina C++ sin bloquear la interfaz");
    comprobar(datos()==originales,"consulta C++ conserva los CSV");
    abrir(1);comprobar(esperar(L"Seleccione una opcion:"),"Haskell muestra su menu sin esperar al cierre");
    comprobar(SendMessageW(vista.listaHistorial,LB_GETCOUNT,0,0)==0,"Haskell tiene un historial separado de C++");
    responder(L"4");responder(L"R02");
    // Espera la ultima linea del resumen antes de comprobar todo su contenido.
    comprobar(esperar(L"R02 (alta), R04 (alta), R05 (baja)") && textoDe(vista.salida).find(L"Rutas posibles: 2")!=std::wstring::npos && textoDe(vista.salida).find(L"Costo de ruta P04 -> P08 -> P06 (Camion Baranda Reciclaje U02): S/ 18.46")!=std::wstring::npos,"terminal muestra el resumen Haskell 4.2.7 con resultados exactos");
    responder(L"2");responder(L"2");responder(L"P01");responder(L"P01");responder(L"0");responder(L"0");
    comprobar(esperar(L"Codigo de salida: 0",true) && textoDe(vista.salida).find(L"Rutas posibles de P01 a P01: 1")!=std::wstring::npos,"Haskell calcula la ruta de un punto en su programa real");
    comprobar(datos()==originales,"Haskell no escribe CSV desde la interfaz");
    abrir(2);responder(L"findall(U-K,requiere_mantenimiento(U,K),Lista),writeln(Lista).");
    comprobar(esperar(L"[u02-1500]"),"Prolog consulta las variables sobre los CSV actuales");
    responder(L"combustible_suficiente(u02,120).");
    comprobar(esperar(L"false."),"Prolog devuelve false para combustible insuficiente");
    responder(L"findall(P-D,evaluar_riesgo_sanitario(P,D),Lista),writeln(Lista).");
    comprobar(esperar(L"[p02-3,p04-4]"),"Prolog muestra los puntos exactos de riesgo alto");
    responder(L"halt.");comprobar(esperar(L"Codigo de salida: 0",true),"halt termina Prolog");
    comprobar(datos()==originales,"consultar Prolog conserva los siete CSV");

    // Guarda mediante el formulario existente y comprueba la lectura en ambos lenguajes.
    mostrarPagina(6);interfaz::abrirFormulario(true);
    LRESULT posicion=SendMessageW(interfaz::app.campos[0],CB_FINDSTRINGEXACT,-1,reinterpret_cast<LPARAM>(L"U02"));
    SendMessageW(interfaz::app.campos[0],CB_SETCURSEL,posicion,0);interfaz::adaptarUnidad();
    SetWindowTextW(interfaz::app.campos[4],L"S_GUI_01");SetWindowTextW(interfaz::app.campos[5],L"2026-11-15");
    SetWindowTextW(interfaz::app.campos[1],L"86500");SetWindowTextW(interfaz::app.campos[6],L"Aceite, revisión y piñón");
    comprobar(interfaz::guardarFormulario(),"formulario integrado guarda un mantenimiento con texto Unicode");
    comprobar(archivo("unidades.csv")==originales[2] && archivo("combustible.csv")==originales[4],"servicio no cambia disponibilidad ni combustible");
    abrir(1);responder(L"5");responder(L"1");responder(L"0");responder(L"0");
    comprobar(esperar(L"Codigo de salida: 0",true) && textoDe(vista.salida).find(L"U02: le faltan 5000 km")!=std::wstring::npos,"Haskell recupera el servicio guardado desde el formulario");
    abrir(2);responder(L"findall(U-K,requiere_mantenimiento(U,K),Lista),writeln(Lista).");
    comprobar(esperar(L"[]"),"Prolog deja de marcar U02 tras el servicio");
    responder(L"halt.");comprobar(esperar(L"Codigo de salida: 0",true),"la segunda sesion Prolog termina normalmente");

    // La asignacion utiliza el menu C++ recibido, con su guardado habitual.
    abrir(0);for(const wchar_t* texto:{L"2",L"2",L"R02",L"U02",L"0",L"0"}) responder(texto);
    comprobar(esperar(L"Codigo de salida: 0",true) && textoDe(vista.salida).find(L"Pedido asignado correctamente")!=std::wstring::npos,"asignacion del grupo funciona desde la consola integrada");
    mostrarPagina(4);comprobar(celda(1,5)==L"asignado" && celda(1,6)==L"U02","tabla relee la asignacion guardada");
    mostrarPagina(3);comprobar(celda(1,4)==L"ocupada","tabla relee la nueva disponibilidad");
    mostrarPagina(6);interfaz::mostrarHistorial();
    comprobar(interfaz::app.historial && ListView_GetItemCount(interfaz::app.tabla)==1,"historial integrado conserva el servicio guardado");
    mostrarPagina(0);mostrarPagina(6);
    comprobar(interfaz::app.historial && ListView_GetItemCount(interfaz::app.tabla)==1,"volver a mantenimiento mantiene columnas y filas del historial");
    interfaz::mostrarHistorial();
    const auto asignados=datos();
    abrir(0);for(const wchar_t* texto:{L"2",L"2",L"R05",L"U02",L"0",L"0"}) responder(texto);
    comprobar(esperar(L"Codigo de salida: 0",true) && textoDe(vista.salida).find(L"[ERROR]")!=std::wstring::npos,"asignacion invalida muestra el motivo");
    comprobar(datos()==asignados,"rechazo desde la interfaz conserva los siete archivos");
    mostrarPagina(7);SetEnvironmentVariableW(L"PP_RUNGHC",L"Z:/no_existe/runghc.exe");SendMessageW(vista.selector,CB_SETCURSEL,1,0);
    comprobar(!iniciarSesion() && !vista.enCurso && vista.aviso.find(L"No se pudo abrir")!=std::wstring::npos,"herramienta inexistente produce un mensaje concreto sin bloquear");
    SetEnvironmentVariableW(L"PP_RUNGHC",argv[3]);
    abrir(2);responder(L"repeat,fail.");bombear();cerrarSesion();
    comprobar(!vista.sesion.activa() && datos()==asignados,"interrumpir una consulta infinita cierra el proceso sin cambiar datos");
    SetWindowTextW(vista.salida,L"");vista.incompleto.clear();vista.limiteEntrada=0;agregarSalida("pi\xc3");agregarSalida("\xb1\xc3\xb3n\n");
    comprobar(textoDe(vista.salida)==L"piñón\r\n","salida UTF-8 repartida conserva el texto completo");
    ponerEntrada(L"descripción sin enviar");agregarSalida("Nuevo resultado\n");
    comprobar(entradaActual()==L"descripción sin enviar" && textoDe(vista.salida)==L"piñón\r\nNuevo resultado\r\ndescripción sin enviar","salida nueva conserva el borrador Unicode sin mezclarlo");
    SendMessageW(vista.salida,WM_UNDO,0,0);
    comprobar(entradaActual()==L"descripción sin enviar","deshacer no elimina la salida ni el borrador");
    comprobar(datos()==asignados,"ayuda, historial y escritura sin enviar conservan todos los CSV");
    DestroyWindow(ventana);interfaz::liberar();
    std::cout << "Interfaz del grupo: " << aprobadas << " comprobaciones aprobadas.\n";
}
