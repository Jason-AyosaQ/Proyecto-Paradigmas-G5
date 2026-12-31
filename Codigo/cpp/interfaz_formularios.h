#ifndef INTERFAZ_FORMULARIOS_H
#define INTERFAZ_FORMULARIOS_H

bool hayFormularioVista() { return diseno.dialogo!=nullptr; }
HWND formularioVista() { return diseno.dialogo; }
CampoVista textoCampo(const wchar_t* titulo,const wchar_t* ejemplo,const std::wstring& valor=L"") { return {titulo,ejemplo,valor,{}}; }
CampoVista opcionCampo(const wchar_t* titulo,const wchar_t* ejemplo,const std::vector<std::pair<std::wstring,std::wstring>>& opciones,const std::wstring& valor=L"") { return {titulo,ejemplo,valor,opciones}; }
std::vector<std::pair<std::wstring,std::wstring>> codigosCampo(int archivo) {
    std::vector<std::pair<std::wstring,std::wstring>> valores;
    for(const auto& fila:diseno.registros[archivo]) if(!fila.empty()) valores.push_back({ancho(fila[0]),ancho(fila[0])+(fila.size()>1?L" - "+ancho(fila[1]):L"")});
    return valores;
}
std::vector<std::pair<std::wstring,std::wstring>> residuosCampo() { return {{L"domiciliario",L"Domiciliario"},{L"reciclable",L"Reciclable"},{L"desmonte",L"Desmonte"}}; }
std::wstring valorCampo(size_t i) {
    const CampoVista& c=diseno.camposFormulario[i];
    if(c.opciones.empty()) return textoDe(diseno.campos[i]);
    LRESULT seleccion=SendMessageW(diseno.campos[i],CB_GETCURSEL,0,0);
    return seleccion<0||static_cast<size_t>(seleccion)>=c.opciones.size()?L"":c.opciones[seleccion].first;
}
std::string secuenciaVista() {
    std::vector<std::wstring> v;for(size_t i=0;i<diseno.camposFormulario.size();++i)v.push_back(valorCampo(i));
    std::string entrada;
    switch(diseno.operacion) {
        case NUEVO_PUNTO: entrada="1\n1\n";break;
        case NUEVA_CONEXION: entrada="1\n2\n";break;
        case NUEVA_UNIDAD: entrada="1\n3\n";break;
        case NUEVO_PEDIDO: entrada="1\n4\n";break;
        case CAMBIAR_CONEXION: entrada="2\n1\n";break;
        case CAMBIAR_ESPECIALIDAD: entrada="5\n9\n2\n";break;
        case CAMBIAR_RESIDUO: entrada="5\n9\n4\n";break;
        case ASIGNAR_UNIDAD: entrada="2\n2\n";break;
        case ENTREGAR: entrada="2\n3\n";break;
        case ABASTECER: entrada="5\n5\n";break;
        case CONSUMIR: entrada="5\n6\n";break;
        case CONTROL_FUEL: entrada="5\n4\n";break;
        case CAMBIAR_DIAS: entrada="5\n1\n";break;
        case PRIORIZAR: entrada="5\n3\nno\n";break;
    }
    for(const auto& campo:v) entrada+=utf8(campo)+"\n";
    return entrada+"0\n0\n0\n";
}
void cerrarOperacionVista() {
    if(diseno.trabajo==GUARDADO_VISTA)return;
    HWND formulario=diseno.dialogo;diseno.dialogo=nullptr;
    if(formulario)DestroyWindow(formulario);
    EnableWindow(vista.principal,TRUE);SetActiveWindow(vista.principal);SetFocus(vista.tabla);
}
// El formulario solo envia datos cuando se confirma Guardar. Cancelar no abre el programa C++.
void guardarOperacionVista() {
    if(diseno.trabajo==GUARDADO_VISTA)return;
    for(size_t i=0;i<diseno.camposFormulario.size();++i) {
        std::string valor=utf8(valorCampo(i));
        if(ProgramaGrupo::limpiarTexto(valor).empty() || valor.find_first_of("\r\n")!=std::string::npos) { SetWindowTextW(diseno.error,(diseno.camposFormulario[i].titulo+L": complete un valor en una sola linea.").c_str());SetFocus(diseno.campos[i]);return; }
    }
    std::vector<int> numeros;
    switch(diseno.operacion) {
        case NUEVA_CONEXION:numeros={2,3};break;
        case NUEVA_UNIDAD:numeros={2,3};break;
        case NUEVO_PEDIDO:numeros={3};break;
        case ABASTECER:case CONSUMIR:case CAMBIAR_DIAS:numeros={1};break;
        case CONTROL_FUEL:numeros={1,2,3};break;
        default:break;
    }
    for(int i:numeros) {
        double numero=0;bool cero=(diseno.operacion==CAMBIAR_DIAS)||(diseno.operacion==CONTROL_FUEL&&i==2);
        if(!ProgramaGrupo::parsearDouble(utf8(valorCampo(i)),numero)||numero<0||(!cero&&numero==0)) { SetWindowTextW(diseno.error,(diseno.camposFormulario[i].titulo+L": escriba un numero "+(cero?L"mayor o igual que 0.":L"mayor que 0.")+L" Use punto para los decimales.").c_str());SetFocus(diseno.campos[i]);return; }
        if((diseno.operacion==NUEVA_CONEXION&&i==3)||diseno.operacion==CAMBIAR_DIAS) { int entero=0;if(!ProgramaGrupo::parsearInt(utf8(valorCampo(i)),entero)) { SetWindowTextW(diseno.error,(diseno.camposFormulario[i].titulo+L": escriba un numero entero dentro del rango admitido.").c_str());return; } }
    }
    std::wstring error;SetEnvironmentVariableW(L"PP_DATOS",vista.datos.c_str());
    if(!diseno.proceso.iniciar(vista.codigo+L"/cpp/build/programa_grupo.exe",{},vista.datos,error)) { SetWindowTextW(diseno.error,error.c_str());return; }
    diseno.trabajo=GUARDADO_VISTA;diseno.salidaTrabajo.clear();diseno.inicioTrabajo=GetTickCount64();
    if(!diseno.proceso.enviar(secuenciaVista())) { diseno.proceso.cerrar();diseno.trabajo=SIN_TRABAJO;SetWindowTextW(diseno.error,L"No se pudieron enviar los datos al programa C++.");return; }
    EnableWindow(diseno.guardar,FALSE);EnableWindow(GetDlgItem(diseno.dialogo,FORM_CANCELAR),FALSE);SetWindowTextW(diseno.error,L"Guardando. Espere la confirmacion antes de cerrar.");
}
LRESULT CALLBACK formularioVistaProcedimiento(HWND ventana,UINT mensaje,WPARAM w,LPARAM l) {
    if(mensaje==WM_PRINTCLIENT) { RECT r;GetClientRect(ventana,&r);interfaz::bloque(reinterpret_cast<HDC>(w),r,interfaz::FONDO);return 0; }
    if(mensaje==WM_PAINT) { PAINTSTRUCT p;HDC dc=BeginPaint(ventana,&p);RECT r;GetClientRect(ventana,&r);interfaz::bloque(dc,r,interfaz::FONDO);EndPaint(ventana,&p);return 0; }
    if(mensaje==WM_CTLCOLORSTATIC||mensaje==WM_CTLCOLOREDIT||mensaje==WM_CTLCOLORLISTBOX)return interfaz::colores(mensaje,w,l);
    if(mensaje==WM_MEASUREITEM){reinterpret_cast<MEASUREITEMSTRUCT*>(l)->itemHeight=px(30);return TRUE;}
    if(mensaje==WM_DRAWITEM) { dibujarBotonVista(*reinterpret_cast<DRAWITEMSTRUCT*>(l));return TRUE; }
    if(mensaje==WM_COMMAND) {
        if(LOWORD(w)==FORM_GUARDAR||LOWORD(w)==IDOK)guardarOperacionVista();
        if(LOWORD(w)==FORM_CANCELAR||LOWORD(w)==IDCANCEL)cerrarOperacionVista();
        return 0;
    }
    if(mensaje==WM_CLOSE) { cerrarOperacionVista();return 0; }
    return DefWindowProcW(ventana,mensaje,w,l);
}
void abrirOperacionVista(OperacionVista operacion) {
    if(diseno.dialogo || interfaz::app.dialogo)return;
    if(vista.enCurso || diseno.trabajo==GUARDADO_VISTA) { estado(L"Termine la sesion abierta antes de registrar cambios desde un formulario.");return; }
    terminarConsultaVista();leerModeloVista();
    if(diseno.filasInvalidas){estado(L"Corrija las filas incompletas de los CSV antes de registrar cambios.");return;}
    diseno.operacion=operacion;std::wstring seleccionado=ancho(codigoSeleccionado());
    diseno.camposFormulario.clear();auto& c=diseno.camposFormulario;
    auto puntos=codigosCampo(0),unidades=codigosCampo(2),pedidos=codigosCampo(3),residuos=residuosCampo();
    switch(operacion) {
        case NUEVO_PUNTO:
            diseno.tituloFormulario=L"Registrar punto";
            c={textoCampo(L"Codigo del punto",L"Ejemplo: P09. Debe ser unico."),textoCampo(L"Nombre del lugar",L"Ejemplo: Zona de recojo Los Alamos"),
                opcionCampo(L"Tipo de lugar",L"Se conserva el tipo que usan las reglas del proyecto.",{{L"mercado",L"Zona - mercado"},{L"residencial",L"Zona - residencial"},{L"comercial",L"Zona - comercial"},{L"recreativo",L"Zona - recreativo"},{L"centro_acopio",L"Punto de acopio"},{L"planta_transferencia",L"Planta"}}),textoCampo(L"Zona o sector",L"Ejemplo: Surco Centro")};break;
        case NUEVA_CONEXION:
            diseno.tituloFormulario=L"Registrar conexion";
            c={opcionCampo(L"Origen",L"Punto registrado en el catalogo.",puntos),opcionCampo(L"Destino",L"La conexion funciona en ambos sentidos.",puntos),textoCampo(L"Distancia (km)",L"Ejemplo: 2.5. Use punto para decimales."),textoCampo(L"Tiempo estimado (min)",L"Ejemplo: 10. Minutos enteros."),opcionCampo(L"Estado",L"Una conexion cerrada se excluye de las rutas.",{{L"habilitada",L"Habilitada"},{L"cerrada",L"Cerrada"}})};break;
        case NUEVA_UNIDAD:
            diseno.tituloFormulario=L"Registrar camion";
            c={textoCampo(L"Codigo del camion",L"Ejemplo: U04. Debe ser unico."),textoCampo(L"Tipo de camion",L"Ejemplo: Compactador"),textoCampo(L"Capacidad (kg)",L"Ejemplo: 5000"),textoCampo(L"Costo por km (S/)",L"Ejemplo: 4.44. Estimacion de combustible."),opcionCampo(L"Disponibilidad",L"Estado inicial de la unidad.",{{L"disponible",L"Disponible"},{L"ocupada",L"Ocupada"}}),opcionCampo(L"Especialidad",L"Tipo de residuo que puede atender.",residuos)};break;
        case NUEVO_PEDIDO:
            diseno.tituloFormulario=L"Registrar pedido";
            c={textoCampo(L"Codigo del pedido",L"Ejemplo: R07. Debe ser unico."),opcionCampo(L"Origen",L"Punto de recojo del catalogo.",puntos),opcionCampo(L"Destino",L"Punto de destino del catalogo.",puntos),textoCampo(L"Carga del pedido (kg)",L"Ejemplo: 950"),opcionCampo(L"Prioridad",L"Orden de atencion del pedido.",{{L"alta",L"Alta"},{L"media",L"Media"},{L"baja",L"Baja"}}),opcionCampo(L"Tipo de residuo",L"Se registra como pendiente y sin camion asignado.",residuos)};break;
        case CAMBIAR_CONEXION: {
            diseno.tituloFormulario=L"Cambiar estado de la conexion";int fila=ListView_GetNextItem(vista.tabla,-1,LVNI_SELECTED);
            c={opcionCampo(L"Origen",L"Se aplica tambien en el sentido inverso.",puntos,seleccionado),opcionCampo(L"Destino",L"Debe existir la conexion entre los dos puntos.",puntos,fila>=0?celdaVista(vista.tabla,fila,1):L""),opcionCampo(L"Accion",L"No cambia la distancia ni el tiempo.",{{L"cerrar",L"Cerrar conexion"},{L"habilitar",L"Habilitar conexion"}})};break; }
        case CAMBIAR_ESPECIALIDAD:
            diseno.tituloFormulario=L"Editar especialidad";c={opcionCampo(L"Camion",L"Debe estar disponible.",unidades,seleccionado),opcionCampo(L"Especialidad",L"Los pedidos asignados conservan su especialidad.",residuos)};break;
        case CAMBIAR_RESIDUO:
            diseno.tituloFormulario=L"Editar tipo de residuo";c={opcionCampo(L"Pedido",L"Debe seguir pendiente.",pedidos,seleccionado),opcionCampo(L"Tipo de residuo",L"No cambia la carga ni los puntos del pedido.",residuos)};break;
        case ASIGNAR_UNIDAD:
            diseno.tituloFormulario=L"Asignar camion al pedido";
            c={opcionCampo(L"Pedido",L"Debe estar pendiente.",pedidos,seleccionado),opcionCampo(L"Camion",L"Se comprueban disponibilidad, capacidad y especialidad.",unidades,textoDe(diseno.camion))};break;
        case ENTREGAR:
            diseno.tituloFormulario=L"Marcar pedido como entregado";c={opcionCampo(L"Pedido asignado",L"Al entregar se libera su camion.",pedidos,seleccionado)};break;
        case ABASTECER:case CONSUMIR:
            diseno.tituloFormulario=operacion==ABASTECER?L"Registrar abastecimiento":L"Registrar consumo";
            c={opcionCampo(L"Camion",L"Debe tener un control de combustible.",unidades,seleccionado),textoCampo(operacion==ABASTECER?L"Litros a abastecer":L"Distancia recorrida (km)",operacion==ABASTECER?L"Ejemplo: 30. No puede superar el tanque.":L"Ejemplo: 120. Se descuenta el consumo configurado.")};break;
        case CONTROL_FUEL:
            diseno.tituloFormulario=L"Registrar control de combustible";
            c={opcionCampo(L"Camion",L"El camion debe existir y no tener otro control.",unidades),textoCampo(L"Capacidad del tanque (L)",L"Ejemplo: 150"),textoCampo(L"Combustible actual (L)",L"Ejemplo: 50. Puede ser 0."),textoCampo(L"Consumo por kilometro (L/km)",L"Ejemplo: 0.76")};break;
        case CAMBIAR_DIAS:
            diseno.tituloFormulario=L"Actualizar dias sin recojo";c={opcionCampo(L"Punto",L"Punto de recojo registrado.",puntos,seleccionado),textoCampo(L"Dias sin recojo",L"Ejemplo: 4. Entero mayor o igual que 0.")};break;
        case PRIORIZAR:
            diseno.tituloFormulario=L"Priorizar pedidos por riesgo";break;
    }
    int filas=static_cast<int>((c.size()+1)/2);if(c.size()<=2)filas=static_cast<int>(c.size());
    int alto=220+filas*102,anchoFormulario=c.size()>2?800:650;
    RECT padre;GetWindowRect(vista.principal,&padre);RECT tam={0,0,px(anchoFormulario),px(alto)};AdjustWindowRectEx(&tam,WS_POPUP|WS_CAPTION|WS_SYSMENU,FALSE,WS_EX_DLGMODALFRAME);
    diseno.dialogo=CreateWindowExW(WS_EX_DLGMODALFRAME|WS_EX_CONTROLPARENT,L"OperacionG5",diseno.tituloFormulario.c_str(),WS_POPUP|WS_CAPTION|WS_SYSMENU,padre.left+(padre.right-padre.left-tam.right+tam.left)/2,padre.top+(padre.bottom-padre.top-tam.bottom+tam.top)/2,tam.right-tam.left,tam.bottom-tam.top,vista.principal,nullptr,interfaz::app.instancia,nullptr);
    if(!diseno.dialogo){estado(L"No se pudo abrir el formulario.");return;}
    HWND titulo=interfaz::control(diseno.dialogo,L"STATIC",diseno.tituloFormulario,0,0,24,15,anchoFormulario-48,38);SendMessageW(titulo,WM_SETFONT,reinterpret_cast<WPARAM>(diseno.titulo),TRUE);
    interfaz::control(diseno.dialogo,L"STATIC",L"Cancelar o Escape vuelve sin guardar cambios.",0,0,24,60,anchoFormulario-48,26);
    for(size_t i=0;i<c.size();++i) {
        bool dos=c.size()>2;int x=24+(dos?static_cast<int>(i%2)*(anchoFormulario/2):0),y=100+static_cast<int>(dos?i/2:i)*102,wcampo=dos?anchoFormulario/2-42:anchoFormulario-48;
        interfaz::control(diseno.dialogo,L"STATIC",c[i].titulo,0,0,x,y,wcampo,23);
        bool combo=!c[i].opciones.empty();diseno.campos[i]=interfaz::control(diseno.dialogo,combo?L"COMBOBOX":L"EDIT",combo?L"":c[i].valor,WS_TABSTOP|(combo?CBS_DROPDOWNLIST|CBS_OWNERDRAWFIXED|CBS_HASSTRINGS|WS_VSCROLL:WS_BORDER|ES_AUTOHSCROLL),FORM_CAMPO+static_cast<int>(i),x,y+27,wcampo,combo?220:35);
        if(combo) { prepararComboVista(diseno.campos[i]);int seleccion=0;for(size_t j=0;j<c[i].opciones.size();++j) { SendMessageW(diseno.campos[i],CB_ADDSTRING,0,reinterpret_cast<LPARAM>(c[i].opciones[j].second.c_str()));if(c[i].opciones[j].first==c[i].valor)seleccion=static_cast<int>(j); }SendMessageW(diseno.campos[i],CB_SETCURSEL,seleccion,0); }
        interfaz::control(diseno.dialogo,L"STATIC",c[i].ejemplo,0,0,x,y+67,wcampo,35);
    }
    diseno.error=interfaz::control(diseno.dialogo,L"STATIC",operacion==PRIORIZAR?L"Se elevaran las prioridades segun el riesgo. Esta accion no asigna camiones.":L"",0,0,24,alto-112,anchoFormulario-48,48);
    interfaz::boton(diseno.dialogo,L"Cancelar",FORM_CANCELAR,anchoFormulario-332,alto-55,124,38);
    diseno.guardar=interfaz::boton(diseno.dialogo,L"Confirmar y guardar",FORM_GUARDAR,anchoFormulario-192,alto-55,168,38);
    EnableWindow(vista.principal,FALSE);ShowWindow(diseno.dialogo,IsWindowVisible(vista.principal)?SW_SHOW:SW_HIDE);SetFocus(c.empty()?diseno.guardar:diseno.campos[0]);
}
#endif
