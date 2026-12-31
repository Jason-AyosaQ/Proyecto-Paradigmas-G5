#include "../4.1.4 - Gestion de estados.h"
#include <iostream>

// Estos datos permiten probar cambios aceptados y rechazados.
struct Escenario {
    Conexion conexiones[3];
    Pedido pedidos[4];
    Unidad unidades[3];
};

Escenario crearEscenario() {
    Escenario datos = {
        {{"p01", "p02", EstadoConexion::Habilitada},
         {"p02", "p03", EstadoConexion::Cerrada},
         {"p03", "p04", EstadoConexion::Habilitada}},
        {{"d01", 100.0, EstadoPedido::Pendiente, ""},
         {"d02", 200.0, EstadoPedido::Pendiente, ""},
         {"d03", 30.0, EstadoPedido::Asignado, "u03"},
         {"d04", 40.0, EstadoPedido::Entregado, "u02"}},
        {{"u01", 100.0, EstadoUnidad::Disponible},
         {"u02", 150.0, EstadoUnidad::Disponible},
         {"u03", 80.0, EstadoUnidad::Ocupada}}
    };
    return datos;
}

// Comprueba todos los registros, incluso los que no debian cambiar.
bool mismosDatos(Escenario izquierda, Escenario derecha) {
    for (int i = 0; i < 3; i++) {
        if (izquierda.conexiones[i].origen != derecha.conexiones[i].origen ||
            izquierda.conexiones[i].destino != derecha.conexiones[i].destino ||
            izquierda.conexiones[i].estado != derecha.conexiones[i].estado ||
            izquierda.unidades[i].codigo != derecha.unidades[i].codigo ||
            izquierda.unidades[i].capacidad != derecha.unidades[i].capacidad ||
            izquierda.unidades[i].estado != derecha.unidades[i].estado) {
            return false;
        }
    }
    for (int i = 0; i < 4; i++) {
        if (izquierda.pedidos[i].codigo != derecha.pedidos[i].codigo ||
            izquierda.pedidos[i].carga != derecha.pedidos[i].carga ||
            izquierda.pedidos[i].estado != derecha.pedidos[i].estado ||
            izquierda.pedidos[i].unidadAsignada != derecha.pedidos[i].unidadAsignada) {
            return false;
        }
    }
    return true;
}

// Muestra el resultado de cada caso y cuenta los fallos.
void comprobar(std::string caso, bool correcto, int& casos, int& fallos) {
    casos++;
    if (correcto) {
        std::cout << "OK: " << caso << "\n";
    } else {
        std::cout << "FALLO: " << caso << "\n";
        fallos++;
    }
}

int main() {
    int casos = 0;
    int fallos = 0;
    Escenario datos = crearEscenario();
    Escenario esperado = datos;
    bool aceptada = false;

    esperado.conexiones[0].estado = EstadoConexion::Cerrada;
    aceptada = cerrarConexion(datos.conexiones, 3, "p01", "p02");
    comprobar("cerrar conexion directa", aceptada && mismosDatos(datos, esperado), casos, fallos);

    datos = crearEscenario();
    aceptada = cerrarConexion(datos.conexiones, 3, "p02", "p01");
    comprobar("cerrar conexion en sentido inverso", aceptada && mismosDatos(datos, esperado), casos, fallos);

    datos = crearEscenario();
    esperado = datos;
    esperado.conexiones[1].estado = EstadoConexion::Habilitada;
    aceptada = habilitarConexion(datos.conexiones, 3, "p03", "p02");
    comprobar("habilitar conexion en sentido inverso", aceptada && mismosDatos(datos, esperado), casos, fallos);

    datos = crearEscenario();
    aceptada = habilitarConexion(datos.conexiones, 3, "p02", "p03");
    comprobar("habilitar conexion directa", aceptada && mismosDatos(datos, esperado), casos, fallos);

    datos = crearEscenario();
    esperado = datos;
    aceptada = cerrarConexion(datos.conexiones, 3, "p02", "p03");
    comprobar("cerrar de nuevo conserva los datos", aceptada && mismosDatos(datos, esperado), casos, fallos);
    aceptada = habilitarConexion(datos.conexiones, 3, "p01", "p02");
    comprobar("habilitar de nuevo conserva los datos", aceptada && mismosDatos(datos, esperado), casos, fallos);

    aceptada = cerrarConexion(datos.conexiones, 3, "p99", "p02");
    comprobar("rechazar origen inexistente sin cambios", !aceptada && mismosDatos(datos, esperado), casos, fallos);
    aceptada = habilitarConexion(datos.conexiones, 3, "p02", "p99");
    comprobar("rechazar destino inexistente sin cambios", !aceptada && mismosDatos(datos, esperado), casos, fallos);
    aceptada = cerrarConexion(datos.conexiones, 3, "p01", "p03");
    comprobar("rechazar tramo no registrado sin cambios", !aceptada && mismosDatos(datos, esperado), casos, fallos);
    aceptada = cerrarConexion(datos.conexiones, 0, "p01", "p02");
    comprobar("rechazar lista vacia de conexiones", !aceptada && mismosDatos(datos, esperado), casos, fallos);

    datos = crearEscenario();
    esperado = datos;
    esperado.pedidos[0].estado = EstadoPedido::Asignado;
    esperado.pedidos[0].unidadAsignada = "u01";
    esperado.unidades[0].estado = EstadoUnidad::Ocupada;
    aceptada = asignarPedido(datos.pedidos, 4, datos.unidades, 3, "d01", "u01");
    comprobar("asignar con capacidad exactamente suficiente", aceptada && mismosDatos(datos, esperado), casos, fallos);

    datos = crearEscenario();
    esperado = datos;
    esperado.pedidos[0].estado = EstadoPedido::Asignado;
    esperado.pedidos[0].unidadAsignada = "u02";
    esperado.unidades[1].estado = EstadoUnidad::Ocupada;
    aceptada = asignarPedido(datos.pedidos, 4, datos.unidades, 3, "d01", "u02");
    comprobar("asignar con capacidad superior a la carga", aceptada && mismosDatos(datos, esperado), casos, fallos);

    datos = crearEscenario();
    esperado = datos;
    aceptada = asignarPedido(datos.pedidos, 4, datos.unidades, 3, "d99", "u01");
    comprobar("rechazar pedido inexistente sin cambios", !aceptada && mismosDatos(datos, esperado), casos, fallos);
    aceptada = asignarPedido(datos.pedidos, 4, datos.unidades, 3, "d01", "u99");
    comprobar("rechazar unidad inexistente sin cambios", !aceptada && mismosDatos(datos, esperado), casos, fallos);
    aceptada = asignarPedido(datos.pedidos, 4, datos.unidades, 3, "d02", "u02");
    comprobar("rechazar capacidad insuficiente sin cambios", !aceptada && mismosDatos(datos, esperado), casos, fallos);

    datos.pedidos[0].carga = 50;
    esperado = datos;
    aceptada = asignarPedido(datos.pedidos, 4, datos.unidades, 3, "d01", "u03");
    comprobar("rechazar unidad ocupada sin cambios", !aceptada && mismosDatos(datos, esperado), casos, fallos);

    datos = crearEscenario();
    esperado = datos;
    aceptada = asignarPedido(datos.pedidos, 4, datos.unidades, 3, "d03", "u02");
    comprobar("rechazar pedido ya asignado sin cambios", !aceptada && mismosDatos(datos, esperado), casos, fallos);
    aceptada = asignarPedido(datos.pedidos, 4, datos.unidades, 3, "d04", "u01");
    comprobar("rechazar pedido entregado sin cambios", !aceptada && mismosDatos(datos, esperado), casos, fallos);

    datos = crearEscenario();
    datos.pedidos[0].unidadAsignada = "u02";
    esperado = datos;
    aceptada = asignarPedido(datos.pedidos, 4, datos.unidades, 3, "d01", "u01");
    comprobar("rechazar pendiente con asociacion previa", !aceptada && mismosDatos(datos, esperado), casos, fallos);

    datos = crearEscenario();
    datos.pedidos[0].carga = 50;
    datos.unidades[2].estado = EstadoUnidad::Disponible;
    esperado = datos;
    aceptada = asignarPedido(datos.pedidos, 4, datos.unidades, 3, "d01", "u03");
    comprobar("rechazar unidad con otro pedido activo", !aceptada && mismosDatos(datos, esperado), casos, fallos);

    datos = crearEscenario();
    datos.pedidos[0].carga = 0;
    esperado = datos;
    aceptada = asignarPedido(datos.pedidos, 4, datos.unidades, 3, "d01", "u01");
    comprobar("rechazar carga cero sin cambios", !aceptada && mismosDatos(datos, esperado), casos, fallos);
    datos.pedidos[0].carga = -10;
    esperado = datos;
    aceptada = asignarPedido(datos.pedidos, 4, datos.unidades, 3, "d01", "u01");
    comprobar("rechazar carga negativa sin cambios", !aceptada && mismosDatos(datos, esperado), casos, fallos);

    datos = crearEscenario();
    esperado = datos;
    aceptada = asignarPedido(datos.pedidos, 0, datos.unidades, 3, "d01", "u01");
    comprobar("rechazar lista vacia de pedidos al asignar", !aceptada && mismosDatos(datos, esperado), casos, fallos);
    aceptada = asignarPedido(datos.pedidos, 4, datos.unidades, 0, "d01", "u01");
    comprobar("rechazar lista vacia de unidades al asignar", !aceptada && mismosDatos(datos, esperado), casos, fallos);

    datos = crearEscenario();
    esperado = datos;
    esperado.pedidos[2].estado = EstadoPedido::Entregado;
    esperado.unidades[2].estado = EstadoUnidad::Disponible;
    aceptada = entregarPedido(datos.pedidos, 4, datos.unidades, 3, "d03");
    comprobar("entregar y liberar la unidad correspondiente", aceptada && mismosDatos(datos, esperado), casos, fallos);

    datos = crearEscenario();
    esperado = datos;
    aceptada = entregarPedido(datos.pedidos, 4, datos.unidades, 3, "d99");
    comprobar("rechazar entrega de pedido inexistente", !aceptada && mismosDatos(datos, esperado), casos, fallos);
    aceptada = entregarPedido(datos.pedidos, 4, datos.unidades, 3, "d01");
    comprobar("rechazar entrega de pedido pendiente", !aceptada && mismosDatos(datos, esperado), casos, fallos);
    aceptada = entregarPedido(datos.pedidos, 4, datos.unidades, 3, "d04");
    comprobar("rechazar entrega de pedido ya entregado", !aceptada && mismosDatos(datos, esperado), casos, fallos);

    datos = crearEscenario();
    datos.pedidos[2].unidadAsignada = "";
    esperado = datos;
    aceptada = entregarPedido(datos.pedidos, 4, datos.unidades, 3, "d03");
    comprobar("rechazar entrega sin unidad asociada", !aceptada && mismosDatos(datos, esperado), casos, fallos);

    datos = crearEscenario();
    datos.pedidos[2].unidadAsignada = "u99";
    esperado = datos;
    aceptada = entregarPedido(datos.pedidos, 4, datos.unidades, 3, "d03");
    comprobar("rechazar entrega con unidad inexistente", !aceptada && mismosDatos(datos, esperado), casos, fallos);

    datos = crearEscenario();
    datos.unidades[2].estado = EstadoUnidad::Disponible;
    esperado = datos;
    aceptada = entregarPedido(datos.pedidos, 4, datos.unidades, 3, "d03");
    comprobar("rechazar entrega con unidad no ocupada", !aceptada && mismosDatos(datos, esperado), casos, fallos);

    datos = crearEscenario();
    datos.pedidos[0].estado = EstadoPedido::Asignado;
    datos.pedidos[0].unidadAsignada = "u03";
    esperado = datos;
    aceptada = entregarPedido(datos.pedidos, 4, datos.unidades, 3, "d03");
    comprobar("rechazar liberacion de unidad compartida", !aceptada && mismosDatos(datos, esperado), casos, fallos);

    datos = crearEscenario();
    esperado = datos;
    aceptada = entregarPedido(datos.pedidos, 0, datos.unidades, 3, "d03");
    comprobar("rechazar entrega sin lista de pedidos", !aceptada && mismosDatos(datos, esperado), casos, fallos);
    aceptada = entregarPedido(datos.pedidos, 4, datos.unidades, 0, "d03");
    comprobar("rechazar entrega sin lista de unidades", !aceptada && mismosDatos(datos, esperado), casos, fallos);

    // Comprueba que la unidad liberada pueda atender otro pedido.
    datos = crearEscenario();
    esperado = datos;
    esperado.pedidos[0].estado = EstadoPedido::Asignado;
    esperado.pedidos[0].unidadAsignada = "u01";
    esperado.unidades[0].estado = EstadoUnidad::Ocupada;
    aceptada = asignarPedido(datos.pedidos, 4, datos.unidades, 3, "d01", "u01");
    comprobar("secuencia: asociacion y ambos estados", aceptada && mismosDatos(datos, esperado), casos, fallos);

    esperado.pedidos[0].estado = EstadoPedido::Entregado;
    esperado.unidades[0].estado = EstadoUnidad::Disponible;
    aceptada = entregarPedido(datos.pedidos, 4, datos.unidades, 3, "d01");
    comprobar("secuencia: entrega conserva la asociacion historica", aceptada && mismosDatos(datos, esperado), casos, fallos);
    aceptada = entregarPedido(datos.pedidos, 4, datos.unidades, 3, "d01");
    comprobar("secuencia: segunda entrega no cambia datos", !aceptada && mismosDatos(datos, esperado), casos, fallos);

    datos.pedidos[1].carga = 50;
    esperado = datos;
    esperado.pedidos[1].estado = EstadoPedido::Asignado;
    esperado.pedidos[1].unidadAsignada = "u01";
    esperado.unidades[0].estado = EstadoUnidad::Ocupada;
    aceptada = asignarPedido(datos.pedidos, 4, datos.unidades, 3, "d02", "u01");
    comprobar("secuencia: reutilizar unidad sin borrar historial", aceptada && mismosDatos(datos, esperado), casos, fallos);
    aceptada = asignarPedido(datos.pedidos, 4, datos.unidades, 3, "d01", "u02");
    comprobar("secuencia: no reasignar el pedido entregado", !aceptada && mismosDatos(datos, esperado), casos, fallos);

    std::cout << "TOTAL: " << casos - fallos << "/" << casos << " comprobaciones aprobadas.\n";
    if (fallos > 0) {
        return 1;
    }
    return 0;
}
