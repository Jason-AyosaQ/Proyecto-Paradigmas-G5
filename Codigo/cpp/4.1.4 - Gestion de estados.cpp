// Autor: Jason Ayosa
#include "4.1.4 - Gestion de estados.h"

// Busca el pedido por su codigo; devuelve -1 si no existe.
int buscarIndicePedido(Pedido pedidos[], int cantidad, std::string codigo) {
    for (int i = 0; i < cantidad; i++) {
        if (pedidos[i].codigo == codigo) {
            return i;
        }
    }
    return -1;
}

// Busca la unidad por su codigo; devuelve -1 si no existe.
int buscarIndiceUnidad(Unidad unidades[], int cantidad, std::string codigo) {
    for (int i = 0; i < cantidad; i++) {
        if (unidades[i].codigo == codigo) {
            return i;
        }
    }
    return -1;
}

// Comprueba si la unidad ya tiene otro pedido asignado.
bool unidadConAsignacion(Pedido pedidos[], int cantidad,
                              std::string codigoUnidad, int excluirPedido) {
    for (int i = 0; i < cantidad; i++) {
        if (i != excluirPedido && pedidos[i].estado == EstadoPedido::Asignado &&
            pedidos[i].unidadAsignada == codigoUnidad) {
            return true;
        }
    }
    return false;
}

// Busca el tramo en ambos sentidos y cambia su estado.
bool cambiarEstadoConexion(Conexion conexiones[], int cantidad,
                                std::string origen, std::string destino,
                                EstadoConexion nuevoEstado) {
    for (int i = 0; i < cantidad; i++) {
        if ((conexiones[i].origen == origen && conexiones[i].destino == destino) ||
            (conexiones[i].origen == destino && conexiones[i].destino == origen)) {
            // El mismo registro sirve para los dos sentidos.
            conexiones[i].estado = nuevoEstado;
            return true;
        }
    }
    return false;
}

bool cerrarConexion(Conexion conexiones[], int cantidad,
                    std::string origen, std::string destino) {
    return cambiarEstadoConexion(conexiones, cantidad, origen, destino,
                                     EstadoConexion::Cerrada);
}

bool habilitarConexion(Conexion conexiones[], int cantidad,
                       std::string origen, std::string destino) {
    return cambiarEstadoConexion(conexiones, cantidad, origen, destino,
                                     EstadoConexion::Habilitada);
}

// Revisa el pedido, la unidad y su capacidad antes de asignar.
bool asignarPedido(Pedido pedidos[], int cantidadPedidos,
                   Unidad unidades[], int cantidadUnidades,
                   std::string codigoPedido, std::string codigoUnidad) {
    int indicePedido = buscarIndicePedido(pedidos, cantidadPedidos, codigoPedido);
    int indiceUnidad = buscarIndiceUnidad(unidades, cantidadUnidades, codigoUnidad);

    // Si algo no cumple las condiciones, termina sin cambiar datos.
    if (indicePedido == -1 || indiceUnidad == -1) {
        return false;
    }
    if (pedidos[indicePedido].estado != EstadoPedido::Pendiente ||
        pedidos[indicePedido].unidadAsignada != "") {
        return false;
    }
    if (unidades[indiceUnidad].estado != EstadoUnidad::Disponible) {
        return false;
    }
    if (pedidos[indicePedido].carga <= 0 ||
        unidades[indiceUnidad].capacidad < pedidos[indicePedido].carga) {
        return false;
    }
    if (unidadConAsignacion(pedidos, cantidadPedidos, codigoUnidad, -1)) {
        return false;
    }

    pedidos[indicePedido].unidadAsignada = codigoUnidad;
    pedidos[indicePedido].estado = EstadoPedido::Asignado;
    unidades[indiceUnidad].estado = EstadoUnidad::Ocupada;
    return true;
}

// Comprueba la asignacion antes de entregar el pedido y liberar su unidad.
bool entregarPedido(Pedido pedidos[], int cantidadPedidos,
                    Unidad unidades[], int cantidadUnidades,
                    std::string codigoPedido) {
    int indicePedido = buscarIndicePedido(pedidos, cantidadPedidos, codigoPedido);
    if (indicePedido == -1) {
        return false;
    }
    if (pedidos[indicePedido].estado != EstadoPedido::Asignado ||
        pedidos[indicePedido].unidadAsignada == "") {
        return false;
    }
    int indiceUnidad = buscarIndiceUnidad(unidades, cantidadUnidades,
                                         pedidos[indicePedido].unidadAsignada);
    if (indiceUnidad == -1 ||
        unidades[indiceUnidad].estado != EstadoUnidad::Ocupada) {
        return false;
    }
    if (unidadConAsignacion(pedidos, cantidadPedidos,
                                pedidos[indicePedido].unidadAsignada, indicePedido)) {
        return false;
    }

    // El pedido conserva que unidad lo atendio.
    pedidos[indicePedido].estado = EstadoPedido::Entregado;
    unidades[indiceUnidad].estado = EstadoUnidad::Disponible;
    return true;
}
