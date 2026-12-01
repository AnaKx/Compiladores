// ============================================================================
// reporte_errores.hpp
// Fases 1 y 2: análisis léxico (scanner) y sintáctico (parser)
//
//   texto ─► SCANNER ─► tokens ─► PARSER ─► árbol ─► semántica ─► cuádruplos
//
// Qué hace:
//   Clase ReporteErrores: sustituye el reporte de errores que trae ANTLR. Cada
//   error se imprime como "Error léxico/sintáctico [línea L, columna C]: ..."
//   y se cuenta.
//
// Papel en el proceso:
//   main.cpp pone una instancia en el scanner ("léxico") y otra en el parser
//   ("sintáctico"); si alguna cuenta errores, no se corre la semántica.
//   Recibe: los errores que detecta ANTLR.  Entrega: el mensaje y el conteo.
//   Usa: el runtime de ANTLR.
// ============================================================================

#pragma once

#include <iostream>
#include <string>

#include "antlr4-runtime.h"

class ReporteErrores : public antlr4::BaseErrorListener {
public:
    explicit ReporteErrores(const std::string& tipo) : tipo(tipo) {}

    // ANTLR cuenta las columnas desde 0; se reportan desde 1
    void syntaxError(antlr4::Recognizer*, antlr4::Token*, size_t linea, size_t columna,
                     const std::string& mensaje, std::exception_ptr) override {
        std::cerr << "Error " << tipo << " [línea " << linea << ", columna "
                  << columna + 1 << "]: " << mensaje << "\n";
        errores++;
    }

    std::string tipo; // fase que reporta: lexico o sintactico
    int errores = 0;
};
