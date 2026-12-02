/* test_usuarios.c - prueba del modulo gestor_usuarios */
#include <stdio.h>
#include "gestor_usuarios.h"

static void check(const char *titulo, gu_resultado r)
{
    printf("  %-40s -> %s\n", titulo, gu_strerror(r));
}

int main(void)
{
    const char *RUTA = "usuarios_test.dat";

    printf("== 1. Carga inicial (fichero puede no existir) ==\n");
    check("gu_cargar", gu_cargar(RUTA));
    printf("  usuarios en memoria: %d\n\n", gu_num_usuarios());

    printf("== 2. Registro de usuarios ==\n");
    check("registrar enrique", gu_registrar("enrique", "1234", "Enrique Molina"));
    check("registrar ana",     gu_registrar("ana", "qwerty", "Ana Lopez"));
    check("registrar enrique (duplicado)", gu_registrar("enrique", "otra", "Otro"));
    check("registrar vacio",   gu_registrar("", "x", "Sin nombre"));
    printf("  usuarios en memoria: %d\n\n", gu_num_usuarios());

    printf("== 3. Login ==\n");
    check("login enrique / 1234 (ok)",  gu_login("enrique", "1234"));
    printf("  hay_sesion: %d\n", gu_hay_sesion());
    const Usuario *u = gu_usuario_actual();
    if (u) printf("  usuario actual: %s (%s), saldo %.2f\n", u->usuario, u->nombre, u->saldo);
    check("logout", gu_logout());
    check("login ana / mala (pass incorrecta)", gu_login("ana", "mala"));
    check("login fantasma (no existe)",         gu_login("fantasma", "x"));
    printf("\n");

    printf("== 4. Guardar y recargar ==\n");
    check("gu_guardar", gu_guardar(RUTA));
    check("gu_cargar de nuevo", gu_cargar(RUTA));
    printf("  usuarios tras recargar: %d\n", gu_num_usuarios());
    const Usuario *b = gu_buscar_usuario("ana");
    if (b) printf("  recuperado: %s -> %s\n", b->usuario, b->nombre);

    return 0;
}
