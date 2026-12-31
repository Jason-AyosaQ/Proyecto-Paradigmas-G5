#ifndef INTERFAZ_VISTAS_H
#define INTERFAZ_VISTAS_H

const COLORREF BORDE_B = RGB(62,108,137), VERDE_B = RGB(80,218,155);
enum { BUSCAR_VISTA=800, SUB_PUNTOS, SUB_CONEXIONES, SUB_RIESGO, IR_PEDIDOS,
       IR_RUTAS, IR_REPORTES, NUEVO_REGISTRO, ACCION_SELECCION, ACCION_EXTRA,
       FILTRO_PEDIDOS=850, ORIGEN_RUTA=860, DESTINO_RUTA, CAMION_RUTA, CONSULTAR_RUTA,
       DISTANCIA_FUEL, CONSULTAR_FUEL, INFO_DATOS, ASIGNAR_PEDIDO, ENTREGAR_PEDIDO,
       FORM_GUARDAR=900, FORM_CANCELAR, FORM_CAMPO=920 };
enum TrabajoVista { SIN_TRABAJO, CONSULTA_RUTAS, CONSULTA_FUEL, CONSULTA_REPORTE, GUARDADO_VISTA };
enum OperacionVista { NUEVO_PUNTO, NUEVA_CONEXION, NUEVA_UNIDAD, NUEVO_PEDIDO,
    CAMBIAR_CONEXION, CAMBIAR_ESPECIALIDAD, CAMBIAR_RESIDUO, ASIGNAR_UNIDAD,
    ENTREGAR, ABASTECER, CONSUMIR, CONTROL_FUEL, CAMBIAR_DIAS, PRIORIZAR };
struct CampoVista {
    std::wstring titulo, ejemplo, valor;
    std::vector<std::pair<std::wstring,std::wstring>> opciones;
};
struct DisenoVista {
    HWND buscar=nullptr, secundaria=nullptr, datos=nullptr, accesoConsola=nullptr, vacio=nullptr;
    HWND sub[3]={}, inicio[3]={}, nuevo=nullptr, accion=nullptr, extra=nullptr;
    HWND filtros[4]={}, origen=nullptr, destino=nullptr, camion=nullptr, consultar=nullptr;
    HWND distancia=nullptr, consultarFuel=nullptr, asignar=nullptr, entregar=nullptr;
    HWND dialogo=nullptr, error=nullptr, guardar=nullptr;
    HWND campos[8]={};
    HFONT titulo=nullptr, cifra=nullptr;
    HIMAGELIST filas=nullptr, compactas=nullptr;
    std::vector<std::vector<std::string>> registros[7], visibles, rutas, calculos, cargas, prioridades;
    std::vector<ProgramaGrupo::Punto> puntos;
    std::vector<ProgramaGrupo::Unidad> unidades;
    std::vector<ProgramaGrupo::Pedido> pedidos;
    std::vector<ProgramaGrupo::RiesgoPunto> riesgos;
    std::vector<CampoVista> camposFormulario;
    std::wstring tituloFormulario, resultado, resumenReciclaje, unidadSeleccionada, distanciaConsulta=L"120", ultimaAccion=L"Sin cambios";
    int filtro=0, filasInvalidas=0;
    bool faltan=false, llenando=false, rutasConsultadas=false;
    OperacionVista operacion=NUEVO_PUNTO;
    TrabajoVista trabajo=SIN_TRABAJO;
    consola::Sesion proceso;
    std::string salidaTrabajo;
    ULONGLONG inicioTrabajo=0;
};
DisenoVista diseno;
HWND disenoBuscar() { return diseno.buscar; }
void iniciarConsultaVista(TrabajoVista tipo);
void abrirOperacionVista(OperacionVista operacion);
void distribuirFormularioVista();
void dibujarBotonVista(const DRAWITEMSTRUCT& d);

std::wstring minusculasVista(std::wstring texto) { if (!texto.empty()) CharLowerBuffW(&texto[0],static_cast<DWORD>(texto.size())); return texto; }
std::wstring celdaVista(HWND tabla,int fila,int columna) {
    wchar_t texto[8192]={}; ListView_GetItemText(tabla,fila,columna,texto,8192); return texto;
}
std::string codigoSeleccionado() { int fila=ListView_GetNextItem(vista.tabla,-1,LVNI_SELECTED); return fila<0 ? "" : utf8(celdaVista(vista.tabla,fila,0)); }
std::wstring categoriaVisible(const std::string& valor) {
    std::string tipo=ProgramaGrupo::normalizarEspecialidad(valor);
    if (tipo=="centro_acopio" || tipo=="acopio") return L"Punto de acopio";
    if (tipo=="planta" || tipo=="planta_transferencia") return L"Planta";
    return L"Zona";
}
std::wstring tipoCamion(const std::string& valor) {
    std::wstring tipo=minusculasVista(interfaz::ancho(valor));
    if (tipo.find(L"compactador")!=std::wstring::npos) return L"Compactador";
    if (tipo.find(L"baranda")!=std::wstring::npos) return L"Baranda";
    if (tipo.find(L"volquete")!=std::wstring::npos) return L"Volquete";
    return interfaz::ancho(valor);
}
int contarEstado(const std::vector<std::vector<std::string>>& filas,int columna,const std::string& valor) {
    int n=0;for (const auto& fila:filas) if (fila.size()>static_cast<size_t>(columna) && fila[columna]==valor) ++n;return n;
}
std::wstring numeroVista(double numero) { return interfaz::numero(numero); }

// Lee para presentar los datos. Abrir una pantalla no crea ni guarda archivos.
void leerModeloVista() {
    const wchar_t* nombres[]={L"puntos.csv",L"conexiones.csv",L"unidades.csv",L"pedidos.csv",L"combustible.csv",L"mantenimiento.csv",L"historial_mantenimiento.csv"};
    const size_t minimos[]={4,5,5,7,4,4,5};
    diseno.faltan=false;diseno.filasInvalidas=0;
    for (int i=0;i<7;++i) {
        diseno.registros[i].clear();
        if (!leerTabla(nombres[i],diseno.registros[i])) diseno.faltan=true;
        for (const auto& r:diseno.registros[i]) if (r.size()<minimos[i]) ++diseno.filasInvalidas;
    }
    diseno.puntos.clear();diseno.unidades.clear();diseno.pedidos.clear();
    for (const auto& r:diseno.registros[0]) if (r.size()>=4) {
        ProgramaGrupo::Punto p;p.codigo=r[0];p.nombre=r[1];p.tipo_punto=r[2];p.zona=r[3];
        if (r.size()>4) ProgramaGrupo::parsearInt(r[4],p.dias_sin_recolectar);
        diseno.puntos.push_back(p);
    }
    for (const auto& r:diseno.registros[2]) if (r.size()>=5) {
        ProgramaGrupo::Unidad u;u.codigo=r[0];u.tipo=r[1];u.estado=r[4];
        ProgramaGrupo::parsearDouble(r[2],u.capacidad_kg);ProgramaGrupo::parsearDouble(r[3],u.costo_km);
        if (r.size()>5) u.especialidad=r[5];diseno.unidades.push_back(u);
    }
    for (const auto& r:diseno.registros[3]) if (r.size()>=7) {
        ProgramaGrupo::Pedido p;p.codigo=r[0];p.origen=r[1];p.destino=r[2];p.prioridad=r[4];p.estado=r[5];p.unidad_asignada=r[6];
        ProgramaGrupo::parsearDouble(r[3],p.carga_kg);if (r.size()>7) p.tipo_residuo=r[7];diseno.pedidos.push_back(p);
    }
    diseno.riesgos=ProgramaGrupo::calcularRiesgos(diseno.puntos);
    const wchar_t* etiquetas[]={L"Todos",L"Pendientes",L"Asignados",L"Entregados"};const char* estados[]={"","pendiente","asignado","entregado"};
    for(int i=0;i<4;++i){int cantidad=i?contarEstado(diseno.registros[3],5,estados[i]):static_cast<int>(diseno.registros[3].size());SetWindowTextW(diseno.filtros[i],(std::wstring(etiquetas[i])+L" ("+std::to_wstring(cantidad)+L")").c_str());}
}
void columnasVista(HWND tabla,const std::vector<std::wstring>& titulos) {
    ListView_DeleteAllItems(tabla);while (ListView_DeleteColumn(tabla,0)) {}
    for (size_t i=0;i<titulos.size();++i) {
        LVCOLUMNW c={};c.mask=LVCF_TEXT|LVCF_WIDTH;c.cx=px(160);c.pszText=const_cast<wchar_t*>(titulos[i].c_str());
        ListView_InsertColumn(tabla,static_cast<int>(i),&c);
    }
}
void filaVista(HWND tabla,int fila,const std::vector<std::string>& c) {
    for (size_t i=0;i<c.size();++i) {
        std::wstring valor=interfaz::ancho(c[i]);
        if (!i) { LVITEMW item={};item.mask=LVIF_TEXT;item.iItem=fila;item.pszText=const_cast<wchar_t*>(valor.c_str());ListView_InsertItem(tabla,&item); }
        else ListView_SetItemText(tabla,fila,static_cast<int>(i),const_cast<wchar_t*>(valor.c_str()));
    }
}
std::wstring camionCompatible(const ProgramaGrupo::Pedido& p) {
    std::wstring resultado;
    for (const auto& u:diseno.unidades) { std::string motivo;
        if (ProgramaGrupo::validarCompatibilidadResiduo(p,u,motivo)) { if (!resultado.empty()) resultado+=L", ";resultado+=interfaz::ancho(u.codigo); }
    }
    return resultado.empty()?L"Sin camion compatible disponible":resultado;
}
void llenarCombosRuta() {
    std::wstring anteriores[]={textoDe(diseno.origen),textoDe(diseno.destino),textoDe(diseno.camion)};
    for(HWND c:{diseno.origen,diseno.destino,diseno.camion})SendMessageW(c,CB_RESETCONTENT,0,0);
    for(const auto& r:diseno.registros[0])if(!r.empty()){std::wstring c=interfaz::ancho(r[0]);for(HWND control:{diseno.origen,diseno.destino})SendMessageW(control,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(c.c_str()));}
    for(const auto& r:diseno.registros[2])if(!r.empty()){std::wstring c=interfaz::ancho(r[0]);SendMessageW(diseno.camion,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(c.c_str()));}
    HWND controles[]={diseno.origen,diseno.destino,diseno.camion};
    for(int i=0;i<3;++i){LRESULT n=SendMessageW(controles[i],CB_FINDSTRINGEXACT,-1,reinterpret_cast<LPARAM>(anteriores[i].c_str()));if(n<0)n=(i==1&&SendMessageW(controles[i],CB_GETCOUNT,0,0)>1)?1:0;SendMessageW(controles[i],CB_SETCURSEL,n,0);}
}

void llenarTablaVista() {
    int pagina=vista.pagina;
    diseno.llenando=true;diseno.visibles.clear();
    std::wstring buscar=minusculasVista(textoDe(diseno.buscar));
    if (pagina==0) {
        columnasVista(vista.tabla,{L"Camion",L"Tipo",L"Estado"});
        for (const auto& u:diseno.unidades) diseno.visibles.push_back({u.codigo,utf8(tipoCamion(u.tipo)),u.estado});
    } else if (pagina>=1 && pagina<=5) {
        std::vector<std::wstring> titulos;
        for (int i=0;i<columnas[pagina];++i) titulos.push_back(cabeceras[pagina][i]);
        if (pagina==5) { titulos.push_back(L"Autonomia (km)");titulos.push_back(L"Resultado del recorrido"); }
        columnasVista(vista.tabla,titulos);
        for (auto r:diseno.registros[pagina-1]) {
            if (r.size()<static_cast<size_t>(columnas[pagina])) r.resize(columnas[pagina]);
            if (pagina==4 && diseno.filtro>0) { const char* f[]={"","pendiente","asignado","entregado"};if (r[5]!=f[diseno.filtro]) continue; }
            std::wstring conjunto;for (const auto& c:r) conjunto+=L" "+interfaz::ancho(c);
            if (!buscar.empty() && minusculasVista(conjunto).find(buscar)==std::wstring::npos) continue;
            if (pagina==1) r[2]=utf8(categoriaVisible(r[2]));
            if (pagina==3) r[1]=utf8(tipoCamion(r[1]));
            if (pagina==5) {
                r.resize(6);r[4]="Consultar";r[5]="Sin consulta";
                for (const auto& calculo:diseno.calculos) if (calculo.size()>=5 && calculo[0]==r[0]) { r[4]=calculo[1];r[5]=calculo[4]; }
            }
            diseno.visibles.push_back(r);
        }
    } else if (pagina==8) {
        columnasVista(vista.tabla,{L"Ruta",L"Distancia (km)",L"Tiempo (min)",L"Costo estimado (S/)"});diseno.visibles=diseno.rutas;
    } else if (pagina==9) {
        columnasVista(vista.tabla,{L"Punto",L"Zona de recojo",L"Dias sin recojo",L"Limite",L"Riesgo",L"Camion compatible"});
        for (const auto& r:diseno.riesgos) {
            std::wstring sugerencia=L"Sin pedido pendiente";
            for (const auto& p:diseno.pedidos) if (p.origen==r.codigo && p.estado=="pendiente") { sugerencia=camionCompatible(p);break; }
            diseno.visibles.push_back({r.codigo,r.nombre,std::to_string(r.dias),std::to_string(r.umbral),r.nivel,utf8(sugerencia)});
        }
    } else if (pagina==10) {
        columnasVista(vista.tabla,{L"Camion",L"Carga asignada (kg)",L"Entregada (kg)"});diseno.visibles=diseno.cargas;
        columnasVista(diseno.secundaria,{L"Pedido",L"Prioridad",L"Carga (kg)"});
        for (size_t i=0;i<diseno.prioridades.size();++i) filaVista(diseno.secundaria,static_cast<int>(i),diseno.prioridades[i]);
    }
    for (size_t i=0;i<diseno.visibles.size();++i) filaVista(vista.tabla,static_cast<int>(i),diseno.visibles[i]);
    if (!diseno.visibles.empty()) ListView_SetItemState(vista.tabla,0,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);
    ShowWindow(diseno.vacio,diseno.visibles.empty()&&pagina!=6&&pagina!=7?SW_SHOW:SW_HIDE);
    SetWindowTextW(diseno.vacio,pagina==8?(diseno.rutasConsultadas?L"No existe un camino habilitado entre esos puntos.":L"Seleccione origen, destino y camion. Pulse Buscar rutas."):L"No hay registros para mostrar con esta seleccion.");
    diseno.llenando=false;actualizarSeleccionVista();
}
void cargarVista() {
    if (vista.pagina==6 || vista.pagina==7) return;
    leerModeloVista();if(vista.pagina==8){diseno.rutas.clear();diseno.rutasConsultadas=false;}llenarTablaVista();
    estado(diseno.filasInvalidas?L"Hay filas incompletas en los CSV. Revise los datos antes de registrar cambios.":(diseno.faltan?L"Falta algun CSV. Las operaciones muestran el archivo necesario.":L"Datos cargados desde la carpeta seleccionada."));
    if (vista.pagina==8) llenarCombosRuta();
    if (vista.pagina==10) iniciarConsultaVista(CONSULTA_REPORTE);
    if (vista.pagina==5) iniciarConsultaVista(CONSULTA_FUEL);
}

// Las expresiones llaman a las funciones Haskell existentes; la ventana presenta sus resultados.
std::wstring literalHs(const std::wstring& texto) {
    std::wstring resultado=L"\"";for (wchar_t c:texto) { if (c==L'\\'||c==L'"') resultado+=L'\\';if (c==L'\n'||c==L'\r') continue;resultado+=c; }return resultado+L"\"";
}
std::wstring expresionVista(TrabajoVista tipo) {
    std::wstring inicio=L"do {dir<-buscarDirectorioData;d<-cargarDatos dir;";
    if(tipo==CONSULTA_RUTAS)return inicio+
        L"mapM_ (mapM_ putStrLn) [[\"RUTA\",formatearRuta r,formato2 km,show minutos,formato2(costoEnSoles u km)] | r<-rutasPosibles (dConexiones d) "+literalHs(textoDe(diseno.origen))+L" "+literalHs(textoDe(diseno.destino))+
        L",Right(km,minutos)<-[costoRuta (dConexiones d) r],u<-dUnidades d,uCodigo u=="+literalHs(textoDe(diseno.camion))+L"];putStrLn \"FIN\"}";
    if(tipo==CONSULTA_FUEL)return inicio+
        L"mapM_ (mapM_ putStrLn) [[\"FUEL\",cbUnidad c,formato2(autonomia c),formato2(litrosNecesarios "+diseno.distanciaConsulta+L" c),formato2(litrosFaltantes "+diseno.distanciaConsulta+
        L" c),if litrosFaltantes "+diseno.distanciaConsulta+L" c>0 then \"Faltante\" else \"Suficiente\"] | c<-dCombustibles d];putStrLn \"FIN\"}";
    return inicio+
        L"mapM_ (mapM_ putStrLn) [[\"CARGA\",u,mostrarNumero a,mostrarNumero e] | (u,a,e)<-cargaPorUnidad (dUnidades d) (dPedidos d)];"
        L"mapM_ (mapM_ putStrLn) [[\"PENDIENTE\",pCodigo p,pPrioridad p,mostrarNumero(pCarga p)] | p<-pendientesPorPrioridad(dPedidos d)];"
        L"mapM_ putStrLn [\"RECICLAJE\",mostrarNumero(sumarCargas(reciclablesEntregados(dPedidos d))),show(length(reciclablesEntregados(dPedidos d))),formato2(valorizacionTotal(reciclablesEntregados(dPedidos d)))];putStrLn \"FIN\"}";
}

std::wstring rutaGhcVista() {
    std::wstring ruta=herramienta(L"PP_GHC",L"ghc.exe");
    if (ruta.empty()) { std::wstring run=herramienta(L"PP_RUNGHC",L"runghc.exe");if (!run.empty()) { ruta=padre(run)+L"/ghc.exe";if (GetFileAttributesW(ruta.c_str())==INVALID_FILE_ATTRIBUTES) ruta.clear(); } }
    return ruta;
}
void iniciarConsultaVista(TrabajoVista tipo) {
    if (vista.enCurso || diseno.trabajo==GUARDADO_VISTA) { estado(L"Termine la sesion abierta antes de consultar o guardar desde esta pantalla.");return; }
    terminarConsultaVista();
    if (tipo==CONSULTA_FUEL) { double distancia=0;if (!ProgramaGrupo::parsearDouble(utf8(textoDe(diseno.distancia)),distancia)||distancia<0) { estado(L"Distancia: escriba un numero mayor o igual que 0, sin la palabra km.");return; } std::ostringstream texto;texto<<std::setprecision(17)<<distancia;diseno.distanciaConsulta=interfaz::ancho(texto.str()); }
    if (tipo==CONSULTA_RUTAS && (textoDe(diseno.origen).empty()||textoDe(diseno.destino).empty()||textoDe(diseno.camion).empty())) { estado(L"Seleccione origen, destino y camion del catalogo.");return; }
    std::wstring ghc=entorno(L"PP_HASKELL_EXE"),error;
    std::vector<std::wstring> argumentos;
    // El paquete utiliza Haskell ya compilado; al desarrollar se conserva GHC.
    if (!ghc.empty()) {
        if(tipo==CONSULTA_RUTAS) argumentos={L"rutas",textoDe(diseno.origen),textoDe(diseno.destino),textoDe(diseno.camion)};
        else if(tipo==CONSULTA_FUEL) argumentos={L"combustible",diseno.distanciaConsulta};
        else argumentos={L"reportes"};
    } else {
        ghc=rutaGhcVista();
        if (ghc.empty()) { estado(L"No se encontro GHC. Las rutas y los reportes necesitan la herramienta Haskell instalada.");return; }
        argumentos={L"-v0",L"-i"+vista.codigo+L"/haskell",vista.codigo+L"/haskell/4.2.1-4.2.2, 4.2.6-4.2.7 y Adicionales - Analisis del grupo.hs",L"-e",expresionVista(tipo)};
        auto fuentes=consola::fuentesHaskell(vista.codigo+L"/haskell");
        argumentos.insert(argumentos.end(),fuentes.begin(),fuentes.end());
    }
    SetEnvironmentVariableW(L"PP_DATOS",vista.datos.c_str());
    if (!diseno.proceso.iniciar(ghc,argumentos,vista.datos,error)) { estado(error);return; }
    diseno.trabajo=tipo;diseno.salidaTrabajo.clear();diseno.inicioTrabajo=GetTickCount64();
    if (tipo==CONSULTA_RUTAS) {diseno.rutas.clear();diseno.rutasConsultadas=false;}
    if (tipo==CONSULTA_FUEL) diseno.calculos.clear();
    if (tipo==CONSULTA_REPORTE) { diseno.cargas.clear();diseno.prioridades.clear();diseno.resumenReciclaje=L"Calculando con Haskell..."; }
    llenarTablaVista();estado(L"Consultando Haskell. Puede cambiar de seccion para cancelar la consulta.");InvalidateRect(vista.principal,nullptr,TRUE);
}
void terminarConsultaVista() {
    if (diseno.trabajo!=SIN_TRABAJO && diseno.trabajo!=GUARDADO_VISTA) { diseno.proceso.cerrar();diseno.trabajo=SIN_TRABAJO; }
}
// Algunos errores de Windows llegan con la codificacion local, en vez de UTF-8.
std::wstring textoErrorVista(const std::string& texto){
    if(MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,texto.c_str(),-1,nullptr,0))return interfaz::ancho(texto);
    int n=MultiByteToWideChar(CP_ACP,0,texto.c_str(),-1,nullptr,0);if(!n)return L"No se pudo leer el motivo del error de Windows.";
    std::wstring salida(n,L'\0');MultiByteToWideChar(CP_ACP,0,texto.c_str(),-1,&salida[0],n);salida.pop_back();return salida;
}
std::string ultimoErrorVista(const std::string& salida) {
    size_t i=salida.find("[ERROR]");if(i==std::string::npos)i=salida.find("[RECHAZADO]");
    if (i==std::string::npos) return "No se pudo completar la operacion. Revise los datos y los archivos de la carpeta seleccionada.";
    size_t fin=salida.find('\n',i);return salida.substr(i,fin==std::string::npos?std::string::npos:fin-i);
}
void cerrarOperacionVista();
void consultarVista() {
    if (diseno.trabajo==SIN_TRABAJO) return;
    std::string nuevos=diseno.proceso.leer();diseno.salidaTrabajo+=nuevos;
    if (GetTickCount64()-diseno.inicioTrabajo>60000 && diseno.trabajo!=GUARDADO_VISTA) { terminarConsultaVista();estado(L"La consulta tardo demasiado. Revise Haskell y vuelva a intentarlo.");return; }
    if (diseno.proceso.activa() || nuevos.size()>=65536) return;
    DWORD codigo=diseno.proceso.codigoSalida();diseno.proceso.cerrar();TrabajoVista tipo=diseno.trabajo;diseno.trabajo=SIN_TRABAJO;
    if (tipo==GUARDADO_VISTA) {
        bool sinCambios=(diseno.operacion==PRIORIZAR&&diseno.salidaTrabajo.find("Cambios realizados: 0")!=std::string::npos)||((diseno.operacion==CAMBIAR_ESPECIALIDAD||diseno.operacion==CAMBIAR_RESIDUO)&&diseno.salidaTrabajo.find("PENDIENTE DE GUARDAR")!=std::string::npos);
        bool guardado=codigo==0 && diseno.salidaTrabajo.find("[ERROR]")==std::string::npos && diseno.salidaTrabajo.find("[RECHAZADO]")==std::string::npos && (diseno.salidaTrabajo.find("Los siete archivos CSV fueron guardados")!=std::string::npos||sinCambios);
        if (guardado) { std::wstring aviso=diseno.tituloFormulario+(sinCambios&&diseno.salidaTrabajo.find("Los siete archivos CSV fueron guardados")==std::string::npos?L": no habia cambios que guardar.":L": cambios guardados.");cerrarOperacionVista();cargarPagina();diseno.ultimaAccion=aviso;estado(aviso); }
        else { SetWindowTextW(diseno.error,textoErrorVista(ultimoErrorVista(diseno.salidaTrabajo)).c_str());EnableWindow(diseno.guardar,TRUE);EnableWindow(GetDlgItem(diseno.dialogo,FORM_CANCELAR),TRUE); }
        InvalidateRect(vista.principal,nullptr,TRUE);return;
    }
    if (codigo!=0 || diseno.salidaTrabajo.find("FIN")==std::string::npos) { estado(L"Haskell no pudo completar la consulta. Revise la herramienta y los CSV; no se modificaron datos.");return; }
    std::istringstream lineas(diseno.salidaTrabajo);std::string linea;std::vector<std::string> lineasDatos;
    while(std::getline(lineas,linea)){while(!linea.empty()&&linea.back()=='\r')linea.pop_back();if(!linea.empty())lineasDatos.push_back(linea);}
    for(size_t i=0;i<lineasDatos.size();){
        std::string etiqueta=lineasDatos[i++];size_t cantidad=etiqueta=="RUTA"?4:(etiqueta=="FUEL"?5:3);
        if(etiqueta=="FIN")break;
        if(etiqueta!="RUTA"&&etiqueta!="FUEL"&&etiqueta!="CARGA"&&etiqueta!="PENDIENTE"&&etiqueta!="RECICLAJE")continue;
        if(i+cantidad>lineasDatos.size()){estado(L"La consulta no devolvio todos los campos. Vuelva a intentarlo.");return;}
        std::vector<std::string> campos(lineasDatos.begin()+i,lineasDatos.begin()+i+cantidad);i+=cantidad;
        if(etiqueta=="RUTA")diseno.rutas.push_back(campos);
        if(etiqueta=="FUEL")diseno.calculos.push_back(campos);
        if(etiqueta=="CARGA")diseno.cargas.push_back(campos);
        if(etiqueta=="PENDIENTE")diseno.prioridades.push_back(campos);
        if(etiqueta=="RECICLAJE")diseno.resumenReciclaje=interfaz::ancho(campos[0])+L" kg\n"+interfaz::ancho(campos[1])+L" pedidos entregados\nValorizacion estimada: S/ "+interfaz::ancho(campos[2])+L"\nReferencia: S/ 0.50 por kg";
    }
    if (tipo==CONSULTA_RUTAS) diseno.rutasConsultadas=true;
    if (tipo==CONSULTA_RUTAS) std::stable_sort(diseno.rutas.begin(),diseno.rutas.end(),[](const std::vector<std::string>& a,const std::vector<std::string>& b){double ka=0,kb=0;ProgramaGrupo::parsearDouble(a[1],ka);ProgramaGrupo::parsearDouble(b[1],kb);return ka<kb;});
    llenarTablaVista();distribuir();estado(tipo==CONSULTA_RUTAS && diseno.rutas.empty()?L"No existe un camino habilitado entre esos puntos.":L"Consulta completada con los datos actuales. No se modificaron los CSV.");InvalidateRect(vista.principal,nullptr,TRUE);
}

void prepararComboVista(HWND ventana);
#include "interfaz_formularios.h"

void panelVista(HDC dc,RECT caja,COLORREF fondo=interfaz::PANEL,COLORREF borde=BORDE_B) {
    HBRUSH brocha=CreateSolidBrush(fondo);HPEN lapiz=CreatePen(PS_SOLID,1,borde);
    HGDIOBJ b=SelectObject(dc,brocha),p=SelectObject(dc,lapiz);RoundRect(dc,caja.left,caja.top,caja.right,caja.bottom,px(9),px(9));SelectObject(dc,b);SelectObject(dc,p);DeleteObject(brocha);DeleteObject(lapiz);
}
void textoVista(HDC dc,const std::wstring& texto,int x,int y,int w,int h,HFONT fuente=nullptr,COLORREF color=interfaz::TEXTO,UINT formato=DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS) {
    RECT r={px(x),px(y),px(x+w),px(y+h)};interfaz::dibujarTexto(dc,texto,r,fuente?fuente:interfaz::app.normal,color,formato);
}
void lineaVista(HDC dc,int x,int y,int w,COLORREF color=BORDE_B) { RECT r={px(x),px(y),px(x+w),px(y)+1};interfaz::bloque(dc,r,color); }
void moverVista(HWND control,int x,int y,int w,int h) { MoveWindow(control,px(x),px(y),px(w>0?w:1),px(h>0?h:1),TRUE); }
void mostrarControl(HWND control,bool visible) { ShowWindow(control,visible?SW_SHOW:SW_HIDE); }
void tarjetaVista(HDC dc,int x,int y,int w,int h,const std::wstring& valor,const wchar_t* etiqueta,COLORREF color=interfaz::CELESTE) {
    panelVista(dc,{px(x),px(y),px(x+w),px(y+h)});
    textoVista(dc,valor,x+20,y+8,w-40,h-40,diseno.cifra,color);
    textoVista(dc,etiqueta,x+20,y+h-36,w-40,28,nullptr,interfaz::SUAVE);
}
int pendientesMantenimientoVista() {
    int n=0;
    for(const auto& r:diseno.registros[5])if(r.size()>=4){double a=0,u=0,i=0;if(ProgramaGrupo::parsearDouble(r[1],a)&&ProgramaGrupo::parsearDouble(r[2],u)&&ProgramaGrupo::parsearDouble(r[3],i)&&a>=u&&i>0&&saldoMantenimiento(a,u,i)<=0)++n;}
    return n;
}
int riesgosAltosVista(){int n=0;for(const auto& r:diseno.riesgos)if(r.nivel=="alto")++n;return n;}
void dibujarBotonVista(const DRAWITEMSTRUCT& d) {
    if(d.CtlType==ODT_COMBOBOX){
        std::wstring texto;if(d.itemID!=static_cast<UINT>(-1)){LRESULT n=SendMessageW(d.hwndItem,CB_GETLBTEXTLEN,d.itemID,0);if(n>=0){texto.resize(n+1);SendMessageW(d.hwndItem,CB_GETLBTEXT,d.itemID,reinterpret_cast<LPARAM>(&texto[0]));texto.resize(n);}}
        interfaz::bloque(d.hDC,d.rcItem,interfaz::CAMPO);RECT r=d.rcItem;r.left+=px(10);interfaz::dibujarTexto(d.hDC,texto,r,interfaz::app.normal,d.itemState&ODS_SELECTED?interfaz::CELESTE:interfaz::TEXTO);return;
    }
    bool navegacion=d.CtlID>=NAVEGAR&&d.CtlID<NAVEGAR+11;
    int activa=vista.pagina==2||vista.pagina==9?1:(vista.pagina==10?0:vista.pagina);
    bool seleccionado=navegacion&&d.CtlID==static_cast<UINT>(NAVEGAR+activa);
    seleccionado=seleccionado||(d.CtlID==SUB_PUNTOS&&vista.pagina==1)||(d.CtlID==SUB_CONEXIONES&&vista.pagina==2)||(d.CtlID==SUB_RIESGO&&vista.pagina==9);
    seleccionado=seleccionado||(d.CtlID>=FILTRO_PEDIDOS&&d.CtlID<FILTRO_PEDIDOS+4&&static_cast<int>(d.CtlID-FILTRO_PEDIDOS)==diseno.filtro);
    seleccionado=seleccionado||(vista.pagina==7&&d.CtlID==static_cast<UINT>(PESTANA_CPP+lenguajeActual()))||(d.CtlID==AYUDA&&!vista.viendoHistorial)||(d.CtlID==HISTORIAL_CONSOLA&&vista.viendoHistorial);
    bool primario=d.CtlID==NUEVO_REGISTRO||d.CtlID==CONSULTAR_RUTA||d.CtlID==FORM_GUARDAR||d.CtlID==ASIGNAR_PEDIDO||d.CtlID==IR_PEDIDOS;
    COLORREF fondo=(primario||(!navegacion&&seleccionado))?interfaz::CELESTE:interfaz::PANEL;
    if(navegacion)fondo=interfaz::FONDO;
    if(d.itemState&ODS_SELECTED)fondo=interfaz::CAMPO;
    if(d.itemState&ODS_DISABLED)fondo=interfaz::CAMPO;
    interfaz::bloque(d.hDC,d.rcItem,interfaz::FONDO);
    if(navegacion)interfaz::bloque(d.hDC,d.rcItem,fondo);else panelVista(d.hDC,d.rcItem,fondo,primario||seleccionado?interfaz::CELESTE:BORDE_B);
    RECT texto=d.rcItem;InflateRect(&texto,-px(8),0);
    COLORREF color=(primario||(!navegacion&&seleccionado))?interfaz::FONDO:interfaz::TEXTO;
    if(navegacion&&seleccionado)color=interfaz::CELESTE;
    if(d.itemState&ODS_DISABLED)color=interfaz::SUAVE;
    interfaz::dibujarTexto(d.hDC,textoDe(d.hwndItem),texto,interfaz::app.negrita,color,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    if(navegacion&&seleccionado){RECT raya=d.rcItem;raya.top=raya.bottom-px(4);interfaz::bloque(d.hDC,raya,interfaz::CELESTE);}
    if(d.itemState&ODS_FOCUS){RECT foco=d.rcItem;InflateRect(&foco,-px(4),-px(4));DrawFocusRect(d.hDC,&foco);}
}
LRESULT pintarTablaVista(NMLVCUSTOMDRAW* d) {
    if(d->nmcd.dwDrawStage==CDDS_PREPAINT)return CDRF_NOTIFYITEMDRAW;
    if(d->nmcd.dwDrawStage==CDDS_ITEMPREPAINT)return CDRF_NOTIFYSUBITEMDRAW;
    if(d->nmcd.dwDrawStage!=(CDDS_ITEMPREPAINT|CDDS_SUBITEM))return CDRF_DODEFAULT;
    HWND tabla=d->nmcd.hdr.hwndFrom;int fila=static_cast<int>(d->nmcd.dwItemSpec);
    RECT caja;ListView_GetSubItemRect(tabla,fila,d->iSubItem,LVIR_BOUNDS,&caja);if(!d->iSubItem)caja.right=caja.left+ListView_GetColumnWidth(tabla,0);
    bool seleccionado=(ListView_GetItemState(tabla,fila,LVIS_SELECTED)&LVIS_SELECTED)!=0;
    interfaz::bloque(d->nmcd.hdc,caja,seleccionado?RGB(16,65,81):(fila%2?RGB(12,30,48):interfaz::FONDO));
    RECT linea=caja;linea.top=linea.bottom-1;interfaz::bloque(d->nmcd.hdc,linea,BORDE_B);
    if(seleccionado){linea=caja;linea.bottom=linea.top+1;interfaz::bloque(d->nmcd.hdc,linea,interfaz::CELESTE);linea=caja;linea.top=linea.bottom-1;interfaz::bloque(d->nmcd.hdc,linea,interfaz::CELESTE);}
    std::wstring texto=celdaVista(tabla,fila,d->iSubItem),norm=minusculasVista(texto);
    bool verde=norm==L"disponible"||norm==L"habilitada"||norm==L"entregado"||norm==L"suficiente"||norm==L"al dia"||norm==L"bajo";
    bool ambar=norm==L"ocupada"||norm==L"cerrada"||norm==L"asignado"||norm==L"pendiente"||norm==L"faltante"||norm==L"alto"||norm==L"alta"||norm==L"medio"||norm==L"media"||norm==L"baja";
    caja.left+=px(12);caja.right-=px(8);
    if(verde||ambar){RECT badge=caja;badge.top+=px(6);badge.bottom-=px(6);badge.right=badge.left+px(norm.size()>10?160:115);if(badge.right>caja.right)badge.right=caja.right;panelVista(d->nmcd.hdc,badge,verde?RGB(20,83,60):RGB(94,68,18),verde?RGB(40,133,89):RGB(155,112,28));if(!texto.empty())CharUpperBuffW(&texto[0],1);interfaz::dibujarTexto(d->nmcd.hdc,texto,badge,interfaz::app.negrita,verde?RGB(133,247,190):RGB(255,214,109),DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);}
    else interfaz::dibujarTexto(d->nmcd.hdc,texto,caja,d->iSubItem?interfaz::app.normal:interfaz::app.negrita,interfaz::TEXTO);
    return CDRF_SKIPDEFAULT;
}
void ajustarColumnasVista(HWND tabla,const std::vector<int>& pesos) {
    RECT r;GetClientRect(tabla,&r);int suma=0;for(int p:pesos)suma+=p;int usado=0;
    for(size_t i=0;i<pesos.size();++i){int ancho=i+1==pesos.size()?r.right-usado-1:r.right*pesos[i]/suma;ListView_SetColumnWidth(tabla,static_cast<int>(i),ancho);usado+=ancho;}
}
void actualizarSeleccionVista() {
    if(diseno.llenando)return;
    if(vista.pagina==4){
        std::string codigo=codigoSeleccionado();std::wstring actual=textoDe(diseno.camion);SendMessageW(diseno.camion,CB_RESETCONTENT,0,0);int seleccion=0,n=0;
        for(const auto& p:diseno.pedidos)if(p.codigo==codigo)for(const auto& u:diseno.unidades){std::string motivo;if(ProgramaGrupo::validarCompatibilidadResiduo(p,u,motivo)){std::wstring c=interfaz::ancho(u.codigo);SendMessageW(diseno.camion,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(c.c_str()));if(c==actual)seleccion=n;++n;}}
        SendMessageW(diseno.camion,CB_SETCURSEL,seleccion,0);EnableWindow(diseno.asignar,n>0);
        bool asignado=false;for(const auto& p:diseno.pedidos)if(p.codigo==codigo)asignado=p.estado=="asignado";EnableWindow(diseno.entregar,asignado);
    }
    InvalidateRect(vista.principal,nullptr,FALSE);
}
void distribuirVista() {
    if(!vista.principal)return;RECT r;GetClientRect(vista.principal,&r);int w=MulDiv(r.right,96,interfaz::app.escala),h=MulDiv(r.bottom,96,interfaz::app.escala),m=24,ancho=w-48;
    const int indices[]={0,1,3,4,8,6,5};const int pesos[]={145,260,160,150,210,215,190};int x=m;
    for(HWND b:vista.navegacion)mostrarControl(b,false);
    for(int i=0;i<7;++i){int a=ancho*pesos[i]/1330;moverVista(vista.navegacion[indices[i]],x,88,a,46);mostrarControl(vista.navegacion[indices[i]],true);x+=a;}
    moverVista(diseno.datos,w-438,20,260,42);moverVista(vista.navegacion[7],w-160,20,136,42);mostrarControl(vista.navegacion[7],true);
    bool red=vista.pagina==1||vista.pagina==2||vista.pagina==9,consola=vista.pagina==7;
    mostrarControl(diseno.vacio,diseno.visibles.empty()&&vista.pagina!=6&&vista.pagina!=7);
    for(int i=0;i<3;++i){mostrarControl(diseno.sub[i],red);moverVista(diseno.sub[i],m+i*180,154,168,38);}
    for(int i=0;i<3;++i){mostrarControl(diseno.inicio[i],vista.pagina==0);moverVista(diseno.inicio[i],m+40+i*(ancho-80)/3,h-111,(ancho-110)/3,45);}
    mostrarControl(diseno.buscar,vista.pagina==1||vista.pagina==3);mostrarControl(diseno.nuevo,(vista.pagina>=1&&vista.pagina<=5));
    mostrarControl(diseno.accion,vista.pagina==1||vista.pagina==2||vista.pagina==3||vista.pagina==4||vista.pagina==5||vista.pagina==9);
    mostrarControl(diseno.extra,vista.pagina==3||vista.pagina==5||vista.pagina==9);
    mostrarControl(vista.recargar,vista.pagina!=6&&vista.pagina!=7);
    for(int i=0;i<4;++i){mostrarControl(diseno.filtros[i],vista.pagina==4);moverVista(diseno.filtros[i],m+i*155,231,143,40);}
    for(HWND c:{diseno.origen,diseno.destino})mostrarControl(c,vista.pagina==8);
    mostrarControl(diseno.camion,vista.pagina==8||vista.pagina==4);mostrarControl(diseno.consultar,vista.pagina==8);
    for(HWND c:{diseno.distancia,diseno.consultarFuel})mostrarControl(c,vista.pagina==5);
    mostrarControl(diseno.secundaria,vista.pagina==10);mostrarControl(diseno.asignar,vista.pagina==4);mostrarControl(diseno.entregar,vista.pagina==4);
    int tablaY=red?315:340,tablaH=h-tablaY-220,tablaW=ancho;
    if(vista.pagina==0){tablaY=379;tablaW=(ancho-24)/2-32;tablaH=h-534;moverVista(vista.tabla,w/2+24,tablaY,tablaW,tablaH);}
    else if(vista.pagina==4){tablaY=294;tablaW=ancho*65/100;tablaH=h-tablaY-66;moverVista(vista.tabla,m,tablaY,tablaW,tablaH);int der=m+tablaW+22,aw=w-der-m;moverVista(diseno.camion,der+20,355,aw-40,230);moverVista(diseno.asignar,der+20,445,aw-40,44);moverVista(diseno.entregar,der+20,505,aw-40,42);}
    else if(vista.pagina==8){tablaY=348;tablaH=h-tablaY-230;moverVista(vista.tabla,m,tablaY,ancho,tablaH);int a=(ancho-240)/3;moverVista(diseno.origen,m+16,252,a-18,250);moverVista(diseno.destino,m+16+a,252,a-18,250);moverVista(diseno.camion,m+16+2*a,252,a-18,250);moverVista(diseno.consultar,w-232,251,192,44);}
    else if(vista.pagina==5){tablaY=319;tablaH=h-tablaY-215;moverVista(vista.tabla,m,tablaY,ancho,tablaH);moverVista(diseno.distancia,m+330,238,150,38);moverVista(diseno.consultarFuel,m+500,235,172,42);}
    else if(vista.pagina==10){tablaY=365;tablaW=ancho/2-28;bool compacta=h<780;tablaH=h-(compacta?567:615);if(tablaH<105)tablaH=105;moverVista(vista.tabla,m+16,tablaY,tablaW,tablaH);moverVista(diseno.secundaria,m+16,h-(compacta?164:212),ancho-32,compacta?108:156);}
    else { if(vista.pagina==1){tablaY=336;tablaH=h-tablaY-78;}if(vista.pagina==3){tablaY=330;tablaH=h-tablaY-205;}moverVista(vista.tabla,m,tablaY,ancho,tablaH); }
    if(vista.pagina==1){moverVista(diseno.buscar,m+16,284,ancho-32,36);moverVista(diseno.nuevo,w-460,211,212,40);moverVista(diseno.accion,w-230,211,190,40);}
    if(vista.pagina==2){moverVista(diseno.nuevo,w-277,248,237,42);moverVista(diseno.accion,w-285,h-155,245,42);}
    if(vista.pagina==3){moverVista(diseno.nuevo,w-474,229,210,42);moverVista(diseno.accion,w-248,229,224,42);moverVista(diseno.buscar,m,286,ancho/2,36);moverVista(diseno.extra,w-290,h-145,250,42);}
    if(vista.pagina==4){moverVista(diseno.nuevo,m+tablaW-210,165,210,42);moverVista(diseno.accion,m+tablaW-190,h-118,190,40);}
    if(vista.pagina==5){moverVista(diseno.nuevo,w-285,165,260,42);moverVista(diseno.accion,w-500,h-130,240,44);moverVista(diseno.extra,w-240,h-130,214,44);}
    if(vista.pagina==9){moverVista(diseno.accion,m+20,h-139,280,44);moverVista(diseno.extra,m+320,h-139,240,44);}
    moverVista(vista.recargar,w-170,h-43,146,30);
    if(vista.pagina==10)moverVista(vista.recargar,w-260,155,236,40);
    SetWindowTextW(vista.recargar,vista.pagina==10?L"Actualizar reporte":L"Recargar CSV");
    const wchar_t* registrar[]={L"",L"Registrar punto",L"Registrar conexion",L"Registrar camion",L"Registrar pedido",L"Registrar control"};if(vista.pagina<=5)SetWindowTextW(diseno.nuevo,registrar[vista.pagina]);
    const wchar_t* acciones[]={L"",L"Actualizar dias",L"Cambiar estado",L"Editar especialidad",L"Editar residuo",L"Registrar abastecimiento",L"",L"",L"",L"Actualizar dias sin recojo"};if(vista.pagina<10)SetWindowTextW(diseno.accion,acciones[vista.pagina]);
    SetWindowTextW(diseno.extra,vista.pagina==3?L"Ver mantenimiento":(vista.pagina==9?L"Priorizar pedidos":L"Registrar consumo"));
    if(consola){
        int ayuda=330,terminal=ancho-ayuda-18;
        for(int i=0;i<3;++i)moverVista(vista.lenguajes[i],m+i*145,207,138,40);
        moverVista(vista.iniciar,m+terminal-258,258,142,34);moverVista(vista.terminar,m+terminal-107,258,107,34);
        vista.cajaTerminal={px(m),px(306),px(m+terminal),px(h-88)};vista.cajaAyuda={px(m+terminal+18),px(306),px(w-m),px(h-88)};
        moverVista(vista.salida,m+12,316,terminal-24,h-416);
        int ax=m+terminal+18;moverVista(vista.ayuda,ax,258,ayuda/2-4,36);moverVista(vista.historial,ax+ayuda/2+4,258,ayuda/2-4,36);
        for(HWND c:{vista.referencia,vista.listaHistorial})moverVista(c,ax+16,322,ayuda-32,h-478);
        for(HWND c:{vista.codigos,vista.usarHistorial})moverVista(c,ax+16,h-142,ayuda-32,38);
        moverVista(vista.ejemplo,m,h-76,ancho,26);
    }
    moverVista(vista.estado,m,h-43,ancho*60/100,30);
    if(vista.mantenimiento)moverVista(vista.mantenimiento,0,145,w,h-145);
    RECT cajaTabla;GetWindowRect(vista.tabla,&cajaTabla);MapWindowPoints(nullptr,vista.principal,reinterpret_cast<POINT*>(&cajaTabla),2);
    MoveWindow(diseno.vacio,cajaTabla.left+px(16),cajaTabla.top+px(44),std::max(px(80),static_cast<int>(cajaTabla.right-cajaTabla.left)-px(32)),px(48),TRUE);
    ListView_SetImageList(vista.tabla,vista.pagina==10&&h<780?diseno.compactas:diseno.filas,LVSIL_SMALL);
    ListView_SetImageList(diseno.secundaria,h<780?diseno.compactas:diseno.filas,LVSIL_SMALL);
    if(vista.pagina==0)ajustarColumnasVista(vista.tabla,{20,40,40});
    if(vista.pagina==1)ajustarColumnasVista(vista.tabla,{10,34,20,24,12});
    if(vista.pagina==2)ajustarColumnasVista(vista.tabla,{20,20,20,20,20});
    if(vista.pagina==3)ajustarColumnasVista(vista.tabla,{9,17,14,24,18,18});
    if(vista.pagina==4)ajustarColumnasVista(vista.tabla,{11,10,10,13,13,13,15,15});
    if(vista.pagina==5)ajustarColumnasVista(vista.tabla,{12,17,17,17,17,20});
    if(vista.pagina==8)ajustarColumnasVista(vista.tabla,{55,15,13,17});
    if(vista.pagina==9)ajustarColumnasVista(vista.tabla,{9,30,13,13,13,22});
    if(vista.pagina==10){ajustarColumnasVista(vista.tabla,{25,40,35});ajustarColumnasVista(diseno.secundaria,{35,30,35});}
    for(HWND b:vista.navegacion)InvalidateRect(b,nullptr,TRUE);
}

void pintarDetalleRuta(HDC dc,int w,int h) {
    int fila=ListView_GetNextItem(vista.tabla,-1,LVNI_SELECTED),y=h-221;
    panelVista(dc,{px(24),px(y),px(w-24),px(h-59)});
    textoVista(dc,L"Detalle de la ruta seleccionada",40,y+8,w-80,30,interfaz::app.titulo);
    if(fila<0||static_cast<size_t>(fila)>=diseno.rutas.size()){textoVista(dc,L"Busque un recorrido para ver todos sus tramos.",40,y+55,w-80,32,nullptr,interfaz::SUAVE);return;}
    std::vector<std::wstring> nodos;std::wstring ruta=interfaz::ancho(diseno.rutas[fila][0]);size_t inicio=0,fin;
    while((fin=ruta.find(L" -> ",inicio))!=std::wstring::npos){nodos.push_back(ruta.substr(inicio,fin-inicio));inicio=fin+4;}nodos.push_back(ruta.substr(inicio));
    int paso=(w-130)/static_cast<int>(nodos.size()),centroY=y+79;
    for(size_t i=0;i<nodos.size();++i){int x=60+static_cast<int>(i)*paso;
        if(i+1<nodos.size()){lineaVista(dc,x+68,centroY+17,paso-70,interfaz::SUAVE);std::wstring detalle;
            for(const auto& c:diseno.registros[1])if(c.size()>=5&&((interfaz::ancho(c[0])==nodos[i]&&interfaz::ancho(c[1])==nodos[i+1])||(interfaz::ancho(c[1])==nodos[i]&&interfaz::ancho(c[0])==nodos[i+1])))detalle=interfaz::ancho(c[2])+L" km / "+interfaz::ancho(c[3])+L" min";
            textoVista(dc,detalle,x+71,centroY-15,paso-75,28,nullptr,interfaz::SUAVE,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        }
        panelVista(dc,{px(x),px(centroY),px(x+68),px(centroY+35)},interfaz::CELESTE,interfaz::CELESTE);textoVista(dc,nodos[i],x,centroY,68,35,interfaz::app.negrita,interfaz::FONDO,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    }
    std::wstring aviso=L"Costo estimado de combustible. Se usan solo conexiones habilitadas, sin repetir puntos.";
    for(const auto& c:diseno.registros[1])if(c.size()>=5&&c[4]=="cerrada"&&((interfaz::ancho(c[0])==textoDe(diseno.origen)&&interfaz::ancho(c[1])==textoDe(diseno.destino))||(interfaz::ancho(c[1])==textoDe(diseno.origen)&&interfaz::ancho(c[0])==textoDe(diseno.destino))))aviso=L"La conexion directa esta cerrada. La ruta seleccionada utiliza un camino alternativo.";
    textoVista(dc,aviso,40,y+123,w-80,28,nullptr,interfaz::SUAVE);
}
void pintarVista(HDC dc,RECT r) {
    int w=MulDiv(r.right,96,interfaz::app.escala),h=MulDiv(r.bottom,96,interfaz::app.escala),ancho=w-48,pagina=vista.pagina;
    interfaz::bloque(dc,r,interfaz::FONDO);interfaz::bloque(dc,{0,0,r.right,px(80)},RGB(10,28,46));
    textoVista(dc,L"Proyecto Paradigmas G5",26,10,w-500,38,diseno.titulo);textoVista(dc,L"Gestion de residuos - Santiago de Surco",26,48,w-500,27,nullptr,interfaz::SUAVE);
    lineaVista(dc,24,137,ancho);lineaVista(dc,24,h-49,ancho);
    if(pagina==6)return;
    textoVista(dc,L"Ultima accion: "+diseno.ultimaAccion,ancho*63/100,h-43,ancho*37/100-175,30,nullptr,interfaz::SUAVE);
    bool red=pagina==1||pagina==2||pagina==9;
    const wchar_t* titulos[]={L"Resumen general",L"Puntos de la red",L"Conexiones de doble sentido",L"Camiones de la flota",L"Pedidos de recojo",L"Combustible y autonomia",L"",L"Consola",L"Rutas y costos",L"Riesgo sanitario",L"Reportes de pedidos"};
    textoVista(dc,titulos[pagina],28,red?209:153,ancho-40,46,diseno.titulo);
    if(pagina==0){
        textoVista(dc,L"Vista de los datos cargados",28,198,ancho,30,nullptr,interfaz::SUAVE);
        const wchar_t* nombres[]={L"Puntos",L"Conexiones",L"Camiones",L"Pedidos"};int a=(ancho-54)/4;
        for(int i=0;i<4;++i)tarjetaVista(dc,24+i*(a+18),228,a,88,std::to_wstring(diseno.registros[i].size()),nombres[i]);
        int mitad=(ancho-24)/2,abajo=h-143;panelVista(dc,{px(24),px(334),px(24+mitad),px(abajo)});panelVista(dc,{px(48+mitad),px(334),px(w-24),px(abajo)});
        textoVista(dc,L"Atencion pendiente",42,342,mitad-36,37,interfaz::app.titulo);lineaVista(dc,42,386,mitad-36);
        int paso=std::min(65,std::max(37,(abajo-400)/3));int ys[]={397,397+paso,397+2*paso};
        std::wstring mensajes[]={std::to_wstring(contarEstado(diseno.registros[3],5,"pendiente"))+L" pedidos pendientes",std::to_wstring(pendientesMantenimientoVista())+(pendientesMantenimientoVista()==1?L" camion requiere mantenimiento":L" camiones requieren mantenimiento"),std::to_wstring(riesgosAltosVista())+L" zonas con riesgo alto"};
        for(int i=0;i<3;++i){textoVista(dc,mensajes[i],43,ys[i],mitad-48,36,interfaz::app.negrita,i?interfaz::AMBAR:interfaz::TEXTO);if(i<2)lineaVista(dc,43,ys[i]+45,mitad-46);}
        textoVista(dc,L"Estado de los camiones",64+mitad,342,mitad-32,32,interfaz::app.titulo);
        panelVista(dc,{px(24),px(h-126),px(w-24),px(h-61)});
    }else if(pagina==1){
        textoVista(dc,L"Zonas, puntos de acopio y planta",28,251,ancho-510,27,nullptr,interfaz::SUAVE);
    }else if(pagina==2||pagina==3){
        int total=static_cast<int>(diseno.registros[pagina==2?1:2].size());std::wstring resumen;
        if(pagina==2)resumen=std::to_wstring(total)+L" conexiones     "+std::to_wstring(contarEstado(diseno.registros[1],4,"habilitada"))+L" habilitadas     "+std::to_wstring(contarEstado(diseno.registros[1],4,"cerrada"))+L" cerradas";
        else {int ocupados=contarEstado(diseno.registros[2],4,"ocupada");resumen=std::to_wstring(total)+L" registrados     "+std::to_wstring(contarEstado(diseno.registros[2],4,"disponible"))+L" disponibles     "+std::to_wstring(ocupados)+(ocupados==1?L" ocupado":L" ocupados");}
        textoVista(dc,resumen,28,pagina==2?267:229,ancho-520,34,interfaz::app.negrita,interfaz::SUAVE);
        panelVista(dc,{px(24),px(h-192),px(w-24),px(h-64)});
        int fila=ListView_GetNextItem(vista.tabla,-1,LVNI_SELECTED);
        if(fila>=0&&pagina==2){std::wstring origen=celdaVista(vista.tabla,fila,0),destino=celdaVista(vista.tabla,fila,1),estadoConexion=celdaVista(vista.tabla,fila,4);
            textoVista(dc,origen+L" - "+destino+L": "+estadoConexion,43,h-178,ancho-330,35,interfaz::app.titulo,estadoConexion==L"cerrada"?interfaz::AMBAR:VERDE_B);textoVista(dc,L"El cambio de estado se aplica a ambos sentidos.",43,h-133,ancho-330,27,nullptr,interfaz::SUAVE);
        }else if(fila>=0){textoVista(dc,L"Camion "+celdaVista(vista.tabla,fila,0),43,h-178,ancho-330,35,interfaz::app.titulo);textoVista(dc,L"Capacidad: "+celdaVista(vista.tabla,fila,2)+L" kg     Especialidad: "+celdaVista(vista.tabla,fila,5),43,h-137,ancho-330,30);textoVista(dc,L"El costo por km estima solo combustible.",43,h-101,ancho-330,26,nullptr,interfaz::SUAVE);}
    }else if(pagina==4){
        int izquierda=ancho*65/100,der=24+izquierda+22,aw=w-der-24;
        panelVista(dc,{px(der),px(165),px(w-24),px(h-65)});
        std::string codigo=codigoSeleccionado();const ProgramaGrupo::Pedido* p=nullptr;for(const auto& pedido:diseno.pedidos)if(pedido.codigo==codigo)p=&pedido;
        textoVista(dc,p?L"Pedido "+interfaz::ancho(p->codigo):L"Seleccione un pedido",der+20,180,aw-40,38,interfaz::app.titulo);
        if(p){textoVista(dc,L"Carga del pedido: "+numeroVista(p->carga_kg)+L" kg",der+20,235,aw-40,31);textoVista(dc,L"Tipo de residuo: "+interfaz::ancho(p->tipo_residuo),der+20,274,aw-40,31);textoVista(dc,L"Camion compatible",der+20,318,aw-40,28,interfaz::app.negrita);textoVista(dc,camionCompatible(*p),der+20,402,aw-40,28,nullptr,interfaz::SUAVE);}
        textoVista(dc,L"La asignacion cambia el pedido a asignado y el camion a ocupada. La entrega libera el camion.",der+20,556,aw-40,std::max(48,h-625),nullptr,interfaz::SUAVE,DT_LEFT|DT_WORDBREAK|DT_NOPREFIX);
    }else if(pagina==5){
        panelVista(dc,{px(24),px(221),px(w-24),px(291)});textoVista(dc,L"Distancia del recorrido (km)",44,237,300,37,interfaz::app.negrita);
        panelVista(dc,{px(24),px(h-211),px(w-24),px(h-63)});std::string codigo=codigoSeleccionado();textoVista(dc,L"Camion "+interfaz::ancho(codigo),44,h-202,ancho-40,36,interfaz::app.titulo);
        for(const auto& c:diseno.calculos)if(c.size()==5&&c[0]==codigo){textoVista(dc,L"Necesita: "+interfaz::ancho(c[2])+L" L     Faltan: "+interfaz::ancho(c[3])+L" L",44,h-153,ancho-560,34,interfaz::app.negrita,c[4]=="Faltante"?interfaz::AMBAR:VERDE_B);}
        textoVista(dc,L"El abastecimiento no puede superar la capacidad del tanque.",44,h-105,ancho-560,30,nullptr,interfaz::SUAVE);
    }else if(pagina==7){
        RECT barra={vista.cajaTerminal.left,px(252),vista.cajaTerminal.right,px(298)};panelVista(dc,barra);
        textoVista(dc,std::wstring(nombreLenguaje())+(vista.enCurso?L" en ejecucion":L" - sesion cerrada"),36,255,MulDiv(vista.cajaTerminal.right-vista.cajaTerminal.left,96,interfaz::app.escala)-290,38,interfaz::app.negrita,vista.enCurso?interfaz::CELESTE:interfaz::SUAVE);
        panelVista(dc,vista.cajaTerminal,RGB(5,15,26));panelVista(dc,vista.cajaAyuda);
    }else if(pagina==8){
        panelVista(dc,{px(24),px(214),px(w-24),px(308)});int a=(ancho-240)/3;
        textoVista(dc,L"Origen",40,217,a,28,interfaz::app.negrita);textoVista(dc,L"Destino",40+a,217,a,28,interfaz::app.negrita);textoVista(dc,L"Camion",40+2*a,217,a,28,interfaz::app.negrita);
        textoVista(dc,diseno.trabajo==CONSULTA_RUTAS?L"Buscando rutas con Haskell...":(diseno.rutasConsultadas?std::to_wstring(diseno.rutas.size())+L" rutas encontradas":L"Seleccione los datos del recorrido"),28,312,ancho-40,30,interfaz::app.titulo);pintarDetalleRuta(dc,w,h);
    }else if(pagina==9){
        textoVista(dc,L"Reglas configuradas en el proyecto. "+std::to_wstring(riesgosAltosVista())+L" zonas con riesgo alto.",28,262,ancho,30,nullptr,interfaz::SUAVE);
        panelVista(dc,{px(24),px(h-192),px(w-24),px(h-64)});textoVista(dc,L"La sugerencia no asigna automaticamente un camion.",44,h-182,ancho-40,30,interfaz::app.negrita);textoVista(dc,L"Priorizar eleva la prioridad de los pedidos; la asignacion se confirma en Pedidos.",44,h-91,ancho-40,25,nullptr,interfaz::SUAVE);
    }else if(pagina==10){
        const wchar_t* etiquetas[]={L"Pendientes",L"Asignados",L"Entregados"};const char* estados[]={"pendiente","asignado","entregado"};int a=(ancho-36)/3;
        for(int i=0;i<3;++i)tarjetaVista(dc,24+i*(a+18),217,a,93,std::to_wstring(contarEstado(diseno.registros[3],5,estados[i])),etiquetas[i],i==2?VERDE_B:interfaz::AMBAR);
        int mitad=ancho/2;panelVista(dc,{px(24),px(325),px(24+mitad),px(h-(h<780?202:250))});panelVista(dc,{px(42+mitad),px(325),px(w-24),px(h-(h<780?202:250))});
        textoVista(dc,L"Carga actualmente asignada",40,327,mitad-30,34,interfaz::app.titulo);textoVista(dc,L"Reciclaje entregado",60+mitad,335,mitad-50,37,interfaz::app.titulo);
        textoVista(dc,diseno.resumenReciclaje.empty()?L"Actualice el reporte para consultar Haskell.":diseno.resumenReciclaje,60+mitad,385,mitad-50,h-615,interfaz::app.negrita,interfaz::CELESTE,DT_LEFT|DT_WORDBREAK|DT_NOPREFIX);
        textoVista(dc,L"Pendientes por prioridad",40,h-(h<780?198:248),ancho-30,32,interfaz::app.titulo);
    }
}

bool comandoVista(int id,int aviso) {
    if((id==ORIGEN_RUTA||id==DESTINO_RUTA||id==CAMION_RUTA)&&aviso==CBN_SELCHANGE&&vista.pagina==8){terminarConsultaVista();diseno.rutas.clear();diseno.rutasConsultadas=false;llenarTablaVista();distribuir();return true;}
    if(id==DISTANCIA_FUEL&&aviso==EN_CHANGE&&vista.pagina==5){terminarConsultaVista();diseno.calculos.clear();llenarTablaVista();return true;}
    if(id==BUSCAR_VISTA&&aviso==EN_CHANGE){llenarTablaVista();distribuir();return true;}
    if(id==SUB_PUNTOS||id==SUB_CONEXIONES||id==SUB_RIESGO){mostrarPagina(id==SUB_PUNTOS?1:(id==SUB_CONEXIONES?2:9));return true;}
    if(id==IR_PEDIDOS||id==IR_RUTAS||id==IR_REPORTES){mostrarPagina(id==IR_PEDIDOS?4:(id==IR_RUTAS?8:10));return true;}
    if(id==INFO_DATOS){MessageBoxW(vista.principal,(L"Carpeta de datos en uso:\n"+vista.datos+L"\n\nC++ guarda los cambios en sus CSV. Haskell y Prolog leen los mismos archivos. Recargar CSV actualiza las pantallas.").c_str(),L"Datos del proyecto",MB_OK|MB_ICONINFORMATION);return true;}
    if(id>=FILTRO_PEDIDOS&&id<FILTRO_PEDIDOS+4){diseno.filtro=id-FILTRO_PEDIDOS;llenarTablaVista();distribuir();return true;}
    if(id==CONSULTAR_RUTA){iniciarConsultaVista(CONSULTA_RUTAS);return true;}
    if(id==CONSULTAR_FUEL){iniciarConsultaVista(CONSULTA_FUEL);return true;}
    if(id==NUEVO_REGISTRO){const OperacionVista o[]={NUEVO_PUNTO,NUEVO_PUNTO,NUEVA_CONEXION,NUEVA_UNIDAD,NUEVO_PEDIDO,CONTROL_FUEL};if(vista.pagina<=5)abrirOperacionVista(o[vista.pagina]);return true;}
    if(id==ACCION_SELECCION){const OperacionVista o[]={CAMBIAR_DIAS,CAMBIAR_DIAS,CAMBIAR_CONEXION,CAMBIAR_ESPECIALIDAD,CAMBIAR_RESIDUO,ABASTECER};abrirOperacionVista(vista.pagina==9?CAMBIAR_DIAS:o[vista.pagina]);return true;}
    if(id==ACCION_EXTRA){if(vista.pagina==3){std::string codigo=codigoSeleccionado();mostrarPagina(6);for(int i=0;i<interfaz::app.catalogo.cantidad;++i)if(interfaz::app.catalogo.codigos[i]==codigo){ListView_SetItemState(interfaz::app.tabla,i,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);ListView_EnsureVisible(interfaz::app.tabla,i,FALSE);}}else abrirOperacionVista(vista.pagina==9?PRIORIZAR:CONSUMIR);return true;}
    if(id==ASIGNAR_PEDIDO){abrirOperacionVista(ASIGNAR_UNIDAD);return true;}
    if(id==ENTREGAR_PEDIDO){abrirOperacionVista(ENTREGAR);return true;}
    return false;
}
void pintarComboVista(HWND ventana,HDC dc){
    RECT r;GetClientRect(ventana,&r);panelVista(dc,r,interfaz::CAMPO,GetFocus()==ventana?interfaz::CELESTE:BORDE_B);
    RECT t=r;t.left+=px(12);t.right-=px(30);interfaz::dibujarTexto(dc,textoDe(ventana),t,interfaz::app.normal,interfaz::TEXTO);
    HPEN lapiz=CreatePen(PS_SOLID,2,interfaz::SUAVE);HGDIOBJ anterior=SelectObject(dc,lapiz);int x=r.right-px(19),y=(r.bottom-r.top)/2;MoveToEx(dc,x-px(5),y-px(2),nullptr);LineTo(dc,x,y+px(3));LineTo(dc,x+px(5),y-px(2));SelectObject(dc,anterior);DeleteObject(lapiz);
}
LRESULT CALLBACK comboVistaProcedimiento(HWND ventana,UINT msj,WPARAM w,LPARAM l,UINT_PTR,DWORD_PTR){
    if(msj==WM_PAINT){LRESULT resultado=DefSubclassProc(ventana,msj,w,l);HDC dc=GetDC(ventana);pintarComboVista(ventana,dc);ReleaseDC(ventana,dc);return resultado;}
    if(msj==WM_PRINTCLIENT||msj==WM_PRINT){pintarComboVista(ventana,reinterpret_cast<HDC>(w));return 0;}
    if(msj==WM_SETFOCUS||msj==WM_KILLFOCUS)InvalidateRect(ventana,nullptr,TRUE);
    return DefSubclassProc(ventana,msj,w,l);
}
void prepararComboVista(HWND ventana){SendMessageW(ventana,CB_SETITEMHEIGHT,-1,px(32));SendMessageW(ventana,CB_SETITEMHEIGHT,0,px(30));SetWindowSubclass(ventana,comboVistaProcedimiento,5,0);}
void prepararVista() {
    diseno.titulo=CreateFontW(-px(34),0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
    diseno.cifra=CreateFontW(-px(42),0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
    WNDCLASSW clase={};clase.hInstance=interfaz::app.instancia;clase.hCursor=LoadCursorW(nullptr,IDC_ARROW);clase.lpszClassName=L"OperacionG5";clase.lpfnWndProc=formularioVistaProcedimiento;RegisterClassW(&clase);
    diseno.vacio=crear(L"STATIC",L"No hay registros para mostrar.",SS_CENTER,883);
    diseno.buscar=crear(L"EDIT",L"",WS_BORDER|ES_AUTOHSCROLL|WS_TABSTOP,BUSCAR_VISTA);SendMessageW(diseno.buscar,EM_SETCUEBANNER,TRUE,reinterpret_cast<LPARAM>(L"Buscar por codigo, nombre o zona"));
    diseno.datos=boton((L"Datos: "+vista.datos.substr(vista.datos.find_last_of(L"\\/")+1)).c_str(),INFO_DATOS);
    const wchar_t* subtitulos[]={L"Puntos",L"Conexiones",L"Riesgo sanitario"};for(int i=0;i<3;++i)diseno.sub[i]=boton(subtitulos[i],SUB_PUNTOS+i);
    const wchar_t* accesos[]={L"Ver pedidos",L"Consultar rutas",L"Ver reportes"};for(int i=0;i<3;++i)diseno.inicio[i]=boton(accesos[i],IR_PEDIDOS+i);
    diseno.nuevo=boton(L"Registrar",NUEVO_REGISTRO);diseno.accion=boton(L"Modificar",ACCION_SELECCION);diseno.extra=boton(L"Ver detalle",ACCION_EXTRA);
    const wchar_t* filtros[]={L"Todos",L"Pendientes",L"Asignados",L"Entregados"};for(int i=0;i<4;++i)diseno.filtros[i]=boton(filtros[i],FILTRO_PEDIDOS+i);
    diseno.origen=crear(L"COMBOBOX",L"",CBS_DROPDOWNLIST|CBS_OWNERDRAWFIXED|CBS_HASSTRINGS|WS_TABSTOP|WS_VSCROLL,ORIGEN_RUTA);diseno.destino=crear(L"COMBOBOX",L"",CBS_DROPDOWNLIST|CBS_OWNERDRAWFIXED|CBS_HASSTRINGS|WS_TABSTOP|WS_VSCROLL,DESTINO_RUTA);diseno.camion=crear(L"COMBOBOX",L"",CBS_DROPDOWNLIST|CBS_OWNERDRAWFIXED|CBS_HASSTRINGS|WS_TABSTOP|WS_VSCROLL,CAMION_RUTA);
    for(HWND c:{diseno.origen,diseno.destino,diseno.camion})prepararComboVista(c);
    diseno.consultar=boton(L"Buscar rutas",CONSULTAR_RUTA);diseno.distancia=crear(L"EDIT",L"120",WS_BORDER|ES_AUTOHSCROLL|WS_TABSTOP,DISTANCIA_FUEL);diseno.consultarFuel=boton(L"Consultar",CONSULTAR_FUEL);
    diseno.asignar=boton(L"Confirmar asignacion",ASIGNAR_PEDIDO);diseno.entregar=boton(L"Marcar como entregado",ENTREGAR_PEDIDO);
    diseno.secundaria=crear(WC_LISTVIEWW,L"Pedidos pendientes por prioridad",LVS_REPORT|LVS_SINGLESEL|LVS_SHOWSELALWAYS|WS_TABSTOP,882);
    ListView_SetExtendedListViewStyle(diseno.secundaria,LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER|LVS_EX_LABELTIP);
    diseno.filas=ImageList_Create(1,px(42),ILC_COLOR32,1,1);diseno.compactas=ImageList_Create(1,px(24),ILC_COLOR32,1,1);
    for(HWND t:{vista.tabla,diseno.secundaria}){ListView_SetImageList(t,diseno.filas,LVSIL_SMALL);ListView_SetBkColor(t,interfaz::FONDO);ListView_SetTextBkColor(t,interfaz::FONDO);ListView_SetTextColor(t,interfaz::TEXTO);}
    SetWindowSubclass(diseno.secundaria,interfaz::tablaProcedimiento,1,0);
    diseno.resumenReciclaje=L"Seleccione Reportes para consultar Haskell.";
}
void liberarVista() {
    diseno.proceso.cerrar();if(diseno.dialogo)DestroyWindow(diseno.dialogo);
    if(diseno.compactas)ImageList_Destroy(diseno.compactas);
    if(diseno.filas)ImageList_Destroy(diseno.filas);if(diseno.titulo)DeleteObject(diseno.titulo);if(diseno.cifra)DeleteObject(diseno.cifra);
}
#endif

