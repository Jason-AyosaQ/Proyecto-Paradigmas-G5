// Autor: Juan David Morales Rabelly
#ifndef CLASIFICACION_RESIDUOS_H
#define CLASIFICACION_RESIDUOS_H

// Clasifica camiones y pedidos y comprueba su especialidad antes de asignarlos.
std::string recortar(const std::string& texto) {
    std::size_t inicio = 0;
    while (inicio < texto.size() &&
           (texto[inicio] == ' ' || texto[inicio] == '\t' ||
            texto[inicio] == '\r' || texto[inicio] == '\n')) {
        ++inicio;
    }
    std::size_t fin = texto.size();
    while (fin > inicio &&
           (texto[fin - 1] == ' ' || texto[fin - 1] == '\t' ||
            texto[fin - 1] == '\r' || texto[fin - 1] == '\n')) {
        --fin;
    }
    return texto.substr(inicio, fin - inicio);
}

std::string aMinusculas(std::string texto) {
    for (char& ch : texto) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return texto;
}

int leerOpcionEntera(const std::string& prompt, int defecto = -1) {
    std::cout << prompt;
    std::string linea;
    if (!std::getline(std::cin, linea)) {
        return defecto;
    }
    linea = recortar(linea);
    if (linea.empty()) {
        return -1;
    }
    try {
        std::size_t procesados = 0;
        int valor = std::stoi(linea, &procesados);
        if (procesados != linea.size()) {
            return -1;
        }
        return valor;
    } catch (...) {
        return -1;
    }
}

bool esCategoriaResiduoValida(const std::string& categoria) {
    const std::string norm = aMinusculas(recortar(categoria));
    return norm == "domiciliario" || norm == "reciclable" || norm == "desmonte";
}

std::string leerTextoNoVacio(const std::string& prompt) {
    while (true) {
        std::cout << prompt;
        std::string linea;
        if (!std::getline(std::cin, linea)) {
            return "";
        }
        linea = recortar(linea);
        if (!linea.empty()) {
            return linea;
        }
        std::cout << "El valor no puede estar vacio. Intente nuevamente.\n";
    }
}

double leerDoublePositivo(const std::string& prompt) {
    while (true) {
        std::cout << prompt;
        std::string linea;
        if (!std::getline(std::cin, linea)) {
            return -1.0;
        }
        linea = recortar(linea);
        try {
            std::size_t procesados = 0;
            double valor = std::stod(linea, &procesados);
            if (procesados == linea.size() && std::isfinite(valor) && valor > 0.0) {
                return valor;
            }
        } catch (...) {
        }
        std::cout << "Ingrese un numero positivo valido.\n";
    }
}

std::string leerCategoriaResiduo(const std::string& prompt) {
    while (true) {
        std::cout << prompt << "\n"
                  << "  1. domiciliario\n"
                  << "  2. reciclable (Programa Bolsa Naranja)\n"
                  << "  3. desmonte\n"
                  << "Seleccione (1-3 o nombre): ";
        std::string entrada;
        if (!std::getline(std::cin, entrada)) {
            return "";
        }
        const std::string norm = aMinusculas(recortar(entrada));
        if (norm == "1" || norm == "domiciliario") {
            return "domiciliario";
        }
        if (norm == "2" || norm == "reciclable") {
            return "reciclable";
        }
        if (norm == "3" || norm == "desmonte") {
            return "desmonte";
        }
        std::cout << "Categoria invalida. Use domiciliario, reciclable o desmonte.\n";
    }
}

int buscarIndiceUnidad(const std::vector<Unidad>& unidades, const std::string& codigo) {
    const std::string buscado = aMinusculas(recortar(codigo));
    for (std::size_t i = 0; i < unidades.size(); ++i) {
        if (aMinusculas(recortar(unidades[i].codigo)) == buscado) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

int buscarIndicePedido(const std::vector<Pedido>& pedidos, const std::string& codigo) {
    const std::string buscado = aMinusculas(recortar(codigo));
    for (std::size_t i = 0; i < pedidos.size(); ++i) {
        if (aMinusculas(recortar(pedidos[i].codigo)) == buscado) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

bool validarCompatibilidadResiduo(const Pedido& pedido,
                                  const Unidad& unidad,
                                  std::string& motivoRechazo) {
    const std::string tipoPed = aMinusculas(recortar(pedido.tipo_residuo));
    const std::string espUni = aMinusculas(recortar(unidad.especialidad));

    if (!esCategoriaResiduoValida(tipoPed) || !esCategoriaResiduoValida(espUni)) {
        motivoRechazo = "El pedido o la unidad no tiene una categoria de residuo valida registrada.";
        return false;
    }
    if (tipoPed != espUni) {
        motivoRechazo = "Operacion rechazada: el pedido " + pedido.codigo +
                        " es de tipo '" + pedido.tipo_residuo +
                        "' y la unidad " + unidad.codigo +
                        " tiene especialidad '" + unidad.especialidad + "'.";
        return false;
    }
    if (aMinusculas(recortar(pedido.estado)) != "pendiente") {
        motivoRechazo = "El pedido " + pedido.codigo + " no esta pendiente (estado: '" +
                        pedido.estado + "').";
        return false;
    }
    if (aMinusculas(recortar(unidad.estado)) != "disponible") {
        motivoRechazo = "La unidad " + unidad.codigo + " no esta disponible (estado: '" +
                        unidad.estado + "').";
        return false;
    }
    if (unidad.capacidad_kg < pedido.carga_kg) {
        std::ostringstream oss;
        oss << "Capacidad insuficiente: el pedido " << pedido.codigo
            << " pesa " << pedido.carga_kg << " kg y " << unidad.codigo
            << " soporta " << unidad.capacidad_kg << " kg.";
        motivoRechazo = oss.str();
        return false;
    }
    return true;
}

void mostrarUnidadesEspecializadas(const std::vector<Unidad>& unidades) {
    std::cout << "\n-- Camiones recolectores --\n";
    for (const Unidad& u : unidades) {
        std::cout << "  " << u.codigo << " | " << u.tipo
                  << " | esp: " << (u.especialidad.empty() ? "(sin definir)" : u.especialidad)
                  << " | cap: " << u.capacidad_kg << " kg"
                  << " | estado: " << u.estado << "\n";
    }
}

void mostrarPedidosClasificados(const std::vector<Pedido>& pedidos) {
    std::cout << "\n-- Solicitudes de recojo --\n";
    for (const Pedido& p : pedidos) {
        std::cout << "  " << p.codigo << " (" << p.origen << " -> " << p.destino << ")"
                  << " | carga: " << p.carga_kg << " kg"
                  << " | tipo: " << (p.tipo_residuo.empty() ? "(sin definir)" : p.tipo_residuo)
                  << " | estado: " << p.estado;
        if (!p.unidad_asignada.empty()) {
            std::cout << " | unidad: " << p.unidad_asignada;
        }
        std::cout << "\n";
    }
}

void registrarUnidadEspecializada(std::vector<Unidad>& unidades) {
    const std::string codigo = leerTextoNoVacio("Codigo de unidad (ej. U04): ");
    if (codigo.empty()) {
        return;
    }
    if (buscarIndiceUnidad(unidades, codigo) != -1) {
        std::cout << "[ERROR] Ya existe una unidad con el codigo " << codigo << ".\n";
        return;
    }

    Unidad nueva;
    nueva.codigo = codigo;
    nueva.tipo = leerTextoNoVacio("Descripcion/tipo de camion (ej. Camion Bolsa Naranja): ");
    if (nueva.tipo.empty()) {
        return;
    }
    nueva.capacidad_kg = leerDoublePositivo("Capacidad maxima (kg): ");
    if (nueva.capacidad_kg <= 0.0) {
        return;
    }
    nueva.costo_km = leerDoublePositivo("Costo por kilometro (S/): ");
    if (nueva.costo_km <= 0.0) {
        return;
    }
    nueva.estado = "disponible";
    nueva.especialidad = leerCategoriaResiduo("Especialidad de la unidad:");
    if (nueva.especialidad.empty()) {
        return;
    }

    unidades.push_back(nueva);
    std::cout << "[PENDIENTE DE GUARDAR] Unidad " << nueva.codigo << " se registrara con especialidad '"
              << nueva.especialidad << "'.\n";
}

void actualizarEspecialidadUnidad(std::vector<Unidad>& unidades) {
    if (unidades.empty()) {
        std::cout << "No hay unidades registradas.\n";
        return;
    }
    mostrarUnidadesEspecializadas(unidades);
    const std::string codigo = leerTextoNoVacio("Codigo de la unidad a clasificar: ");
    const int idx = buscarIndiceUnidad(unidades, codigo);
    if (idx == -1) {
        std::cout << "[ERROR] No se encontro la unidad " << codigo << ".\n";
        return;
    }
    // Conserva la clasificacion de las asignaciones que ya estan en curso.
    if (aMinusculas(recortar(unidades[idx].estado)) != "disponible") {
        std::cout << "[ERROR] La unidad debe estar disponible para cambiar su especialidad.\n";
        return;
    }
    const std::string nuevaEsp = leerCategoriaResiduo("Nueva especialidad para " + unidades[idx].codigo + ":");
    if (nuevaEsp.empty()) {
        return;
    }
    unidades[idx].especialidad = nuevaEsp;
    std::cout << "[PENDIENTE DE GUARDAR] Especialidad de " << unidades[idx].codigo
              << " cambiara a '" << nuevaEsp << "' en unidades.csv.\n";
}

void actualizarTipoResiduoPedido(std::vector<Pedido>& pedidos) {
    if (pedidos.empty()) {
        std::cout << "No hay pedidos registrados.\n";
        return;
    }
    mostrarPedidosClasificados(pedidos);
    const std::string codigo = leerTextoNoVacio("Codigo del pedido a clasificar: ");
    const int idx = buscarIndicePedido(pedidos, codigo);
    if (idx == -1) {
        std::cout << "[ERROR] No se encontro el pedido " << codigo << ".\n";
        return;
    }
    // Conserva la clasificacion de las asignaciones que ya estan en curso.
    if (aMinusculas(recortar(pedidos[idx].estado)) != "pendiente") {
        std::cout << "[ERROR] El pedido debe estar pendiente para cambiar su tipo de residuo.\n";
        return;
    }
    const std::string nuevoTipo = leerCategoriaResiduo("Nuevo tipo de residuo para " + pedidos[idx].codigo + ":");
    if (nuevoTipo.empty()) {
        return;
    }
    pedidos[idx].tipo_residuo = nuevoTipo;
    std::cout << "[PENDIENTE DE GUARDAR] Tipo de residuo de " << pedidos[idx].codigo
              << " cambiara a '" << nuevoTipo << "' en pedidos.csv.\n";
}

void asignarPedidoEspecializado(std::vector<Pedido>& pedidos, std::vector<Unidad>& unidades) {
    if (pedidos.empty() || unidades.empty()) {
        std::cout << "Se requieren pedidos y unidades registradas para asignar.\n";
        return;
    }
    mostrarPedidosClasificados(pedidos);
    mostrarUnidadesEspecializadas(unidades);

    const std::string codPedido = leerTextoNoVacio("\nCodigo del pedido a asignar: ");
    const int idxPed = buscarIndicePedido(pedidos, codPedido);
    if (idxPed == -1) {
        std::cout << "[ERROR] No existe el pedido " << codPedido << ".\n";
        return;
    }

    const std::string codUnidad = leerTextoNoVacio("Codigo de la unidad a asignar: ");
    const int idxUni = buscarIndiceUnidad(unidades, codUnidad);
    if (idxUni == -1) {
        std::cout << "[ERROR] No existe la unidad " << codUnidad << ".\n";
        return;
    }

    std::string motivoRechazo;
    if (!validarCompatibilidadResiduo(pedidos[idxPed], unidades[idxUni], motivoRechazo)) {
        std::cout << "[RECHAZADO] " << motivoRechazo << "\n";
        return;
    }

    pedidos[idxPed].estado = "asignado";
    pedidos[idxPed].unidad_asignada = unidades[idxUni].codigo;
    unidades[idxUni].estado = "ocupada";

    std::cout << "[PENDIENTE DE GUARDAR] Pedido " << pedidos[idxPed].codigo << " (" << pedidos[idxPed].tipo_residuo
              << ") se asignara a la unidad " << unidades[idxUni].codigo
              << ".\n";
}

void mostrarResumenPorCategoria(const std::vector<Pedido>& pedidos) {
    const std::vector<std::string> categorias = {"domiciliario", "reciclable", "desmonte"};
    std::cout << "\n=== RESUMEN DE RESIDUOS POR CATEGORIA (SURCO) ===\n";
    for (const std::string& cat : categorias) {
        int cantidad = 0;
        double pesoTotal = 0.0;
        for (const Pedido& p : pedidos) {
            if (aMinusculas(recortar(p.tipo_residuo)) == cat) {
                ++cantidad;
                pesoTotal += p.carga_kg;
            }
        }
        std::cout << "Categoria " << cat << ": " << pesoTotal << " kg ("
                  << cantidad << (cantidad == 1 ? " pedido)" : " pedidos)");
        if (cat == "reciclable") {
            std::ostringstream bono;
            bono << std::fixed << std::setprecision(2) << (pesoTotal * 0.50);
            std::cout << " | Bono valorizacion (S/ 0.50/kg): S/ " << bono.str();
        }
        std::cout << "\n";
    }
}

// Comprueba si una operacion cambio los registros antes de guardar los archivos.
bool mismasUnidades(const std::vector<Unidad>& antes, const std::vector<Unidad>& despues) {
    if (antes.size() != despues.size()) return false;
    for (std::size_t i = 0; i < antes.size(); ++i) {
        if (antes[i].codigo != despues[i].codigo || antes[i].tipo != despues[i].tipo ||
            antes[i].capacidad_kg != despues[i].capacidad_kg || antes[i].costo_km != despues[i].costo_km ||
            antes[i].estado != despues[i].estado || antes[i].especialidad != despues[i].especialidad) return false;
    }
    return true;
}

bool mismosPedidos(const std::vector<Pedido>& antes, const std::vector<Pedido>& despues) {
    if (antes.size() != despues.size()) return false;
    for (std::size_t i = 0; i < antes.size(); ++i) {
        if (antes[i].codigo != despues[i].codigo || antes[i].origen != despues[i].origen ||
            antes[i].destino != despues[i].destino || antes[i].carga_kg != despues[i].carga_kg ||
            antes[i].prioridad != despues[i].prioridad || antes[i].estado != despues[i].estado ||
            antes[i].unidad_asignada != despues[i].unidad_asignada || antes[i].tipo_residuo != despues[i].tipo_residuo) return false;
    }
    return true;
}

// Reutiliza el registro validado de pedidos y guarda solo cuando hubo un cambio.
void menuClasificacionEspecializada(
    std::vector<Punto>& puntos, std::vector<Conexion>& conexiones,
    std::vector<Unidad>& unidades, std::vector<Pedido>& pedidos,
    std::vector<Combustible>& combustibles, std::vector<Mantenimiento>& mantenimientos,
    std::vector<HistorialMantenimiento>& historial) {
    int opcion = -1;
    do {
        std::cout << "\nClasificacion de residuos y asignacion especializada\n"
                  << "1. Registrar nueva unidad con especialidad\n"
                  << "2. Actualizar especialidad de una unidad existente\n"
                  << "3. Registrar nuevo pedido con tipo de residuo\n"
                  << "4. Actualizar tipo de residuo de un pedido pendiente\n"
                  << "5. Asignar pedido a un camion compatible\n"
                  << "6. Ver resumen de registros por categoria\n"
                  << "0. Volver al menu principal\n";
        opcion = leerOpcionEntera("Seleccione una opcion: ", 0);
        const std::vector<Unidad> anteriores = unidades;
        const std::vector<Pedido> pedidosAnteriores = pedidos;
        switch (opcion) {
            case 1: registrarUnidadEspecializada(unidades); break;
            case 2: actualizarEspecialidadUnidad(unidades); break;
            case 3: registrarPedido(puntos, conexiones, unidades, pedidos, combustibles, mantenimientos, historial); break;
            case 4: actualizarTipoResiduoPedido(pedidos); break;
            case 5: asignarPedidoEspecializado(pedidos, unidades); break;
            case 6: mostrarResumenPorCategoria(pedidos); break;
            case 0: break;
            default: std::cout << "Opcion invalida.\n"; break;
        }
        if (!mismasUnidades(anteriores, unidades) || !mismosPedidos(pedidosAnteriores, pedidos)) {
            guardarTodo(puntos, conexiones, unidades, pedidos, combustibles, mantenimientos, historial);
            std::cout << "Cambios guardados en los CSV.\n";
        }
    } while (opcion != 0);
}

#endif
