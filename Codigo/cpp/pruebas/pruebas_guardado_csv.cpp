#define PROGRAMA_GRUPO_SIN_MAIN
#include "../4.1.1-4.1.7 y Adicionales - Gestion del grupo.cpp"

// Provoca un fallo durante el reemplazo y comprueba que vuelvan los siete originales.
int main(int argc, char* argv[]) {
    using namespace ProgramaGrupo;
    if (argc != 2) return 2;
    const int posicion = std::atoi(argv[1]);
    if (posicion < 0 || posicion >= 7) return 2;
    vector<ProgramaGrupo::Punto> puntos;
    vector<ProgramaGrupo::Conexion> conexiones;
    vector<ProgramaGrupo::Unidad> unidades;
    vector<ProgramaGrupo::Pedido> pedidos;
    vector<Combustible> combustible;
    vector<Mantenimiento> mantenimiento;
    vector<HistorialMantenimiento> historial;
    EsquemaCSV esquema;
    cargarTodo(puntos, conexiones, unidades, pedidos, combustible, mantenimiento, historial, esquema);
    const string carpeta = detectarDirectorioDatos();
    const string nombres[7] = {"puntos.csv", "conexiones.csv", "unidades.csv", "pedidos.csv",
        "combustible.csv", "mantenimiento.csv", "historial_mantenimiento.csv"};
    string rutas[7];
    string anteriores[7];
    for (int i = 0; i < 7; ++i) {
        rutas[i] = carpeta + nombres[i];
        ifstream archivo(rutas[i], ios::binary);
        ostringstream contenido;
        contenido << archivo.rdbuf();
        anteriores[i] = contenido.str();
    }
    prepararGuardadoCSV(rutas);
    unidades[1].estado = "ocupada";
    pedidos[1].estado = "asignado";
    pedidos[1].unidad_asignada = unidades[1].codigo;
    escribirTemporalesCSV(carpeta, puntos, conexiones, unidades, pedidos, combustible, mantenimiento, historial);
    if (std::remove((rutas[posicion] + ".tmp").c_str()) != 0) return 3;
    bool rechazado = false;
    try { reemplazarCSV(rutas); }
    catch (const ErrorGuardadoCSV& error) { rechazado = error.recuperado; }
    if (!rechazado) return 4;
    for (int i = 0; i < 7; ++i) {
        ifstream archivo(rutas[i], ios::binary);
        ostringstream contenido;
        contenido << archivo.rdbuf();
        if (!archivo || contenido.str() != anteriores[i] ||
            estadoRutaCSV(rutas[i] + ".tmp") != 1 || estadoRutaCSV(rutas[i] + ".bak") != 1) return 5;
    }
    cout << "OK: siete originales recuperados tras fallar el reemplazo " << posicion << "\n";
    return 0;
}
