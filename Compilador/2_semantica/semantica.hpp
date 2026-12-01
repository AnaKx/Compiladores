// ============================================================================
// semantica.hpp
// Fase 3: análisis semántico
//
//   texto ─► scanner ─► tokens ─► parser ─► árbol ─► SEMÁNTICA ─► cuádruplos
//
// Qué hace:
//   Clase AnalizadorSemantico: un listener de ANTLR con los puntos neurálgicos
//   semánticos. Al recorrer el árbol llena el directorio con las declaraciones y
//   reporta errores como variable no declarada, nombre repetido, número de
//   argumentos incorrecto o return fuera de lugar.
//
// Papel en el proceso:
//   No se usa sola: GeneradorCuadruplos (generador.hpp) hereda de esta clase, así
//   que en el mismo recorrido del árbol se revisa (fase 3) y se traduce (fase 4).
//   Recibe: el árbol del parser.  Entrega: el directorio lleno y el número de
//   errores encontrados.
//   Usa: tablas.hpp y el listener/parser que genera ANTLR.
// ============================================================================

#pragma once

#include <iostream>
#include <string>
#include <vector>

#include "BabyDuckBaseListener.h"
#include "BabyDuckParser.h"
#include "tablas.hpp"

class AnalizadorSemantico : public BabyDuckBaseListener {
public:
    DirectorioFunciones directorio;
    int errores = 0;

    // PN1 program ID: se crea el directorio con el nombre del programa
    void enterPrograma(BabyDuckParser::ProgramaContext* ctx) override {
        if (ctx->ID()) directorio.iniciarPrograma(ctx->ID()->getText());
    }

    // PN2 var idlist : type ; : cada ID va a la tabla del ambito actual
    void exitVars(BabyDuckParser::VarsContext* ctx) override {
        if (omitirFuncion || !ctx->type()) return;
        Tipo tipo = tipoDe(ctx->type());
        for (auto* id : idsDe(ctx->idlist())) {
            intentar(id, [&] {
                if (directorio.enFuncion()) {
                    directorio.agregarLocal(id->getText(), tipo, linea(id));
                } else {
                    directorio.agregarGlobal(id->getText(), tipo, linea(id));
                }
            });
        }
    }

    // PN3 (void | type) ID: se da de alta la funcion con su tipo de retorno y se abre su tabla de variables
    void enterFuncs(BabyDuckParser::FuncsContext* ctx) override {
        auto* id = ctx->ID();
        if (!id) return;
        bool ok = intentar(id, [&] { directorio.agregarFuncion(id->getText(), linea(id)); });
        // Si la funcion esta repetida no se analiza su cuerpo, para no mezclar sus variables con las de la primera ni generar errores en cascada
        omitirFuncion = !ok;
        if (ok && ctx->type()) intentar(id, [&] { directorio.fijarRetorno(tipoDe(ctx->type()), linea(id)); });
    }

    // PN4 ID : type (cada parametro): va a la firma y a la tabla local
    void enterParams(BabyDuckParser::ParamsContext* ctx) override {
        agregarParametro(ctx->ID(), ctx->type());
    }
    void enterParamsTail(BabyDuckParser::ParamsTailContext* ctx) override {
        agregarParametro(ctx->ID(), ctx->type());
    }

    // PN5 ] ; (fin de la funcion): una funcion con tipo debe tener un return; se cierra su ambito y se regresa a las globales
    void exitFuncs(BabyDuckParser::FuncsContext* ctx) override {
        const Funcion* f = directorio.enFuncion();
        if (!omitirFuncion && f && !f->esVoid && !f->tieneReturn && ctx->ID()) {
            intentar(ctx->ID(), [&] {
                throw ErrorSemantico("la función '" + f->nombre + "' es " +
                                         nombreTipo(f->tipoRetorno) + " y no tiene return",
                                     linea(ctx->ID()));
            });
        }
        directorio.terminarFuncion();
        omitirFuncion = false;
    }

    // PN9 return: solo dentro de una funcion que no sea void
    void enterRetorno(BabyDuckParser::RetornoContext* ctx) override {
        auto* r = ctx->RETURN();
        if (omitirFuncion || !r) return;
        const Funcion* f = directorio.enFuncion();
        intentar(r, [&] {
            if (!f) throw ErrorSemantico("return fuera de una función", linea(r));
            if (f->esVoid) {
                throw ErrorSemantico("la función '" + f->nombre + "' es void y no puede regresar un valor",
                                     linea(r));
            }
        });
        directorio.marcarReturn();
    }

    // PN6 main: el cuerpo de main usa el ambito global
    void enterBody(BabyDuckParser::BodyContext* ctx) override {
        if (dynamic_cast<BabyDuckParser::ProgramaContext*>(ctx->parent)) {
            directorio.terminarFuncion();
        }
    }

    // PN7 uso de una variable (asignacion, factor y read): debe estar declarada
    void enterAssign(BabyDuckParser::AssignContext* ctx) override { usarVariable(ctx->ID()); }
    void enterFactor(BabyDuckParser::FactorContext* ctx) override { usarVariable(ctx->ID()); }
    void enterRead(BabyDuckParser::ReadContext* ctx) override { usarVariable(ctx->ID()); }

    // PN8 llamada ID (args): la funcion debe existir y recibir tantos argumentos como parametros tiene
    void enterLlamada(BabyDuckParser::LlamadaContext* ctx) override {
        auto* id = ctx->ID();
        if (omitirFuncion || !id) return;
        intentar(id, [&] {
            const Funcion* f = directorio.buscarFuncion(id->getText());
            if (!f) throw ErrorSemantico("función '" + id->getText() + "' no declarada", linea(id));
            std::size_t n = numArgumentos(ctx->arglist());
            if (n != f->parametros.size()) {
                throw ErrorSemantico("'" + f->nombre + "' espera " +
                                         std::to_string(f->parametros.size()) +
                                         " argumento(s) y recibió " + std::to_string(n),
                                     linea(id));
            }
        });
    }

protected:
    bool omitirFuncion = false;

    using Nodo = antlr4::tree::TerminalNode;

    static int linea(Nodo* n) { return static_cast<int>(n->getSymbol()->getLine()); }
    static int columna(Nodo* n) {
        return static_cast<int>(n->getSymbol()->getCharPositionInLine()) + 1;
    }

    // Ejecuta una accion sobre las tablas; si lanza ErrorSemantico lo reporta y regresa false
    template <typename F>
    bool intentar(Nodo* donde, F accion) {
        try {
            accion();
            return true;
        } catch (const ErrorSemantico& e) {
            std::cerr << "Error semántico [línea " << e.linea << ", columna " << columna(donde)
                      << "]: " << e.what() << "\n";
            errores++;
            return false;
        }
    }

    // Cuenta los argumentos de una llamada: arglist : expresion arglistTail | vacio ;  arglistTail : , expresion arglistTail | vacio
    static std::size_t numArgumentos(BabyDuckParser::ArglistContext* args) {
        if (!args || !args->expresion()) return 0;
        std::size_t n = 1;
        for (auto* t = args->arglistTail(); t && t->expresion(); t = t->arglistTail()) n++;
        return n;
    }

private:
    void agregarParametro(Nodo* id, BabyDuckParser::TypeContext* tipo) {
        if (omitirFuncion || !id || !tipo) return; // params vacio (funcion sin parametros)
        intentar(id, [&] { directorio.agregarParametro(id->getText(), tipoDe(tipo), linea(id)); });
    }

    void usarVariable(Nodo* id) {
        if (omitirFuncion || !id) return; // factor sin ID (constante, llamada o parentesis)
        intentar(id, [&] { directorio.variable(id->getText(), linea(id)); });
    }

    static Tipo tipoDe(BabyDuckParser::TypeContext* t) {
        return t->FLOAT() ? Tipo::FLOAT : Tipo::INT;
    }

    // IDs de una declaracion var: idlist : ID idlistElem ;  idlistElem : , ID idlistElem | vacio
    static std::vector<Nodo*> idsDe(BabyDuckParser::IdlistContext* lista) {
        std::vector<Nodo*> ids;
        if (!lista) return ids;
        if (lista->ID()) ids.push_back(lista->ID());
        for (auto* e = lista->idlistElem(); e && e->ID(); e = e->idlistElem()) {
            ids.push_back(e->ID());
        }
        return ids;
    }
};
