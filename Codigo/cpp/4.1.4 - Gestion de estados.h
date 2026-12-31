// Autor: Jason Ayosa
#ifndef GESTION_ESTADOS_H
#define GESTION_ESTADOS_H

#include <string>

// Cada grupo de estados corresponde a un tipo de registro.
enum class EstadoConexion { Habilitada, Cerrada };
enum class EstadoPedido { Pendiente, Asignado, Entregado };
enum class EstadoUnidad { Disponible, Ocupada };

// Guarda los extremos y el estado de un tramo.
struct Conexion {
    std::string origen;
    std::string destino;
    EstadoConexion estado;
};

// Guarda la carga, el estado y la unidad que atiende el pedido.
struct Pedido {
    std::string codigo;
    double carga;
    EstadoPedido estado;
    std::string unidadAsignada;
};

// Guarda la capacidad de la unidad y si esta libre u ocupada.
struct Unidad {
    std::string codigo;
    double capacidad;
    EstadoUnidad estado;
};

// Devuelven true si se acepta la operacion; un rechazo no cambia los datos.
bool cerrarConexion(Conexion conexiones[], int cantidad,
                    std::string origen, std::string destino);
bool habilitarConexion(Conexion conexiones[], int cantidad,
                       std::string origen, std::string destino);
bool asignarPedido(Pedido pedidos[], int cantidadPedidos,
                   Unidad unidades[], int cantidadUnidades,
                   std::string codigoPedido, std::string codigoUnidad);
bool entregarPedido(Pedido pedidos[], int cantidadPedidos,
                    Unidad unidades[], int cantidadUnidades,
                    std::string codigoPedido);

#endif
