/* ============================================================
 *  buck_bank_main.c
 *  Programa principal de Buck Bank.
 *  Enlaza la interfaz TUI con los módulos de funcionalidad.
 * ============================================================ */

#include <stdio.h>
#include "interfaz_TUI.h"
#include "gestor_usuarios.h"
#include "gestor_datos.h"
#include "gestor_ficheros.h"
#include "cajero.h"
#include "procesamiento.h"

int main(void)
{
    /* Lectura de datos al iniciar la aplicación (persistencia entre
     * ejecuciones). La gestión de errores de lectura se centraliza
     * en el módulo de ficheros. */
    gf_resultado carga = gf_cargar_todo();

    tui_bienvenida();
    if (carga != GF_OK) {
        tui_mensaje_error("Aviso al cargar datos:");
        tui_mensaje_error(gf_strerror(carga));
    }
    tui_pausar();

    /* El menú principal NO incluye "Volver": aquí la salida es "Salir". */
    const char *opciones[] = {
        "Gestionar usuarios",
        "Gestionar datos (cuentas)",
        "Gestionar ficheros",
        "Cajero (ingresar / retirar / transferir)",
        "Procesar informacion",
        "Salir"
    };
    const int N = 6;

    int salir = 0;
    while (!salir) {
        int op = tui_mostrar_menu("MENU PRINCIPAL", opciones, N, 0);

        switch (op) {
            case 1:
                gu_ejecutar_menu();
                break;

            case 2:
                gd_ejecutar_menu();
                break;

            case 3:
                gf_ejecutar_menu();
                break;

            case 4:
                cajero_ejecutar_menu();
                break;

            case 5:
                proc_ejecutar_menu();
                break;

            case 6:
                salir = 1;
                break;
        }
    }

    /* Escritura/actualización al salir: persistencia para la próxima vez. */
    gf_resultado guardado = gf_guardar_todo();
    if (guardado != GF_OK) {
        tui_mensaje_error("No se pudieron guardar todos los datos al salir:");
        tui_mensaje_error(gf_strerror(guardado));
        tui_pausar();
    }

    tui_despedida();
    return 0;
}
