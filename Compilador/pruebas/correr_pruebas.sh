#!/bin/bash
# ============================================================================
# correr_pruebas.sh
# Pruebas de todas las fases (no es parte del compilador)
#
# Qué hace:
#   Corre ./compilador sobre cada programa de prueba y dice OK o FALLA:
#   - 1_lexico_sintaxis/errores_lexicos/*.txt deben rechazarse con un "Error léxico";
#   - 1_lexico_sintaxis/errores_sintacticos/*.txt con un "Error sintáctico";
#   - 2_semantica/validos/*.txt deben aceptarse;
#   - 2_semantica/errores/*.txt con un "Error semántico";
#   - 3_codigo_intermedio/programas/*.txt: la salida de --tablas --cuadruplos debe
#     ser igual a su .esperado;
#   - 4_maquina_virtual/programas/*.txt: la salida de --ejecutar (con su .entrada
#     como entrada estándar, si existe) debe ser igual a su .esperado;
#   - 4_maquina_virtual/errores_ejecucion/*.txt deben compilar y fallar al
#     ejecutarse con un "Error de ejecución";
#   - 5_presentacion/*.txt: igual que 4_maquina_virtual/programas.
#
# Papel en el proceso:
#   Prueba el compilador completo, de punta a punta (todas las fases juntas), y
#   revisa que cada error lo detecte la fase correcta.
#   Lo corre `make test`. Termina con éxito solo si no hubo fallas.
# ============================================================================

# Se corre desde Compilador/, donde esta ./compilador
cd "$(dirname "$0")/.."
fallas=0

ok()    { echo "OK     $1"; }
falla() { echo "FALLA  $1 ($2)"; fallas=$((fallas + 1)); }

# rechazar <carpeta> <tipo de error esperado>: cada programa debe fallar en esa fase
rechazar() {
    for f in "$1"/*.txt; do
        if salida=$(./compilador "$f" 2>&1); then
            falla "$f" "debía rechazarse"
        elif ! grep -q "Error $2" <<< "$salida"; then
            falla "$f" "se rechazó, pero sin un error $2"
        else
            ok "$f"
        fi
    done
}

# entrada <programa>: su .entrada si existe, si no /dev/null
entrada() { if [ -f "${1%.txt}.entrada" ]; then echo "${1%.txt}.entrada"; else echo /dev/null; fi; }

# Fases 1 y 2: scanner y parser
rechazar pruebas/1_lexico_sintaxis/errores_lexicos léxico
rechazar pruebas/1_lexico_sintaxis/errores_sintacticos sintáctico

# Fase 3: semantica
for f in pruebas/2_semantica/validos/*.txt; do
    if ./compilador "$f" > /dev/null 2>&1; then ok "$f"; else falla "$f" "debía aceptarse"; fi
done
rechazar pruebas/2_semantica/errores semántico

# Fase 4: cuadruplos, se compara la salida completa con el .esperado
for f in pruebas/3_codigo_intermedio/programas/*.txt; do
    if ./compilador --tablas --cuadruplos "$f" 2>&1 | diff -u "${f%.txt}.esperado" - > /dev/null; then
        ok "$f"
    else
        falla "$f" "cuádruplos distintos a ${f%.txt}.esperado"
    fi
done

# ejecutar <carpeta>: la salida de cada programa debe ser igual a su .esperado
ejecutar() {
    for f in "$1"/*.txt; do
        if ./compilador --ejecutar "$f" < "$(entrada "$f")" 2>&1 | diff -u "${f%.txt}.esperado" - > /dev/null; then
            ok "$f"
        else
            falla "$f" "salida distinta a ${f%.txt}.esperado"
        fi
    done
}

# Fase 5: maquina virtual
ejecutar pruebas/4_maquina_virtual/programas

for f in pruebas/4_maquina_virtual/errores_ejecucion/*.txt; do
    if salida=$(./compilador --ejecutar "$f" < "$(entrada "$f")" 2>&1); then
        falla "$f" "debía fallar al ejecutarse"
    elif ! grep -q "Error de ejecución" <<< "$salida"; then
        falla "$f" "falló, pero sin un error de ejecución"
    else
        ok "$f"
    fi
done

# Programas de la presentacion (todas las fases juntas)
ejecutar pruebas/5_presentacion

echo "Fallas: $fallas"
[ "$fallas" -eq 0 ]
