#ifndef GUARDADO_CSV_H
#define GUARDADO_CSV_H

// Detiene la operacion si no se pueden guardar juntos los siete archivos.
struct ErrorGuardadoCSV {
    std::string mensaje;
    bool recuperado;
};

int estadoRutaCSV(const std::string& ruta) {
    errno = 0;
    std::FILE* archivo = std::fopen(ruta.c_str(), "rb");
    if (archivo) { std::fclose(archivo); return 0; }
    return errno == ENOENT ? 1 : -1;
}

void quitarTemporalesCSV(const std::string rutas[]) {
    for (int i = 0; i < 7; ++i) std::remove((rutas[i] + ".tmp").c_str());
}

// Comprueba los permisos sin borrar contenido ni tocar respaldos existentes.
void prepararGuardadoCSV(const std::string rutas[]) {
    for (int i = 0; i < 7; ++i) {
        if (estadoRutaCSV(rutas[i] + ".bak") != 1 || estadoRutaCSV(rutas[i] + ".tmp") != 1)
            throw ErrorGuardadoCSV{"Hay un archivo .bak o .tmp pendiente; revise " + rutas[i], true};
        std::FILE* archivo = std::fopen(rutas[i].c_str(), "r+b");
        if (!archivo) throw ErrorGuardadoCSV{"No se puede escribir " + rutas[i], true};
        std::fclose(archivo);
    }
}

// Reemplaza las copias completas y recupera las anteriores ante un error.
void reemplazarCSV(const std::string rutas[]) {
    int respaldados = 0;
    while (respaldados < 7 &&
           std::rename(rutas[respaldados].c_str(), (rutas[respaldados] + ".bak").c_str()) == 0)
        ++respaldados;
    int reemplazados = 0;
    if (respaldados == 7) {
        while (reemplazados < 7 &&
               std::rename((rutas[reemplazados] + ".tmp").c_str(), rutas[reemplazados].c_str()) == 0)
            ++reemplazados;
    }
    if (reemplazados != 7) {
        bool recuperado = true;
        for (int i = 0; i < reemplazados; ++i)
            if (std::remove(rutas[i].c_str()) != 0) recuperado = false;
        for (int i = 0; i < respaldados; ++i)
            if (std::rename((rutas[i] + ".bak").c_str(), rutas[i].c_str()) != 0) recuperado = false;
        quitarTemporalesCSV(rutas);
        throw ErrorGuardadoCSV{"No se pudieron reemplazar los siete CSV.", recuperado};
    }
    for (int i = 0; i < 7; ++i) {
        if (std::remove((rutas[i] + ".bak").c_str()) != 0)
            std::cerr << "[AVISO] Los datos se guardaron; queda el respaldo " << rutas[i] << ".bak\n";
    }
}

#endif
