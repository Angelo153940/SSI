/* ============================================================
 *  interfaz_TUI.c
 *  Implementación del módulo de interfaz de texto (TUI).
 * ============================================================ */

#include <stdio.h>
#include <string.h>
#include "interfaz_TUI.h"

/* ---------- Limpieza y buffer ---------- */

void tui_limpiar_pantalla(void)
{
    /* Secuencia ANSI: mueve el cursor arriba-izquierda y borra pantalla. */
    printf("\x1b[2J\x1b[H");
}

void tui_limpiar_buffer_entrada(void)
{
    int c;
    /* Consume caracteres hasta el salto de línea o fin de fichero. */
    while ((c = getchar()) != '\n' && c != EOF)
        ;
}

/* ---------- Dibujo de marcos ---------- */

void tui_imprimir_linea(char c, int longitud)
{
    for (int i = 0; i < longitud; i++)
        putchar(c);
    putchar('\n');
}

void tui_imprimir_titulo(const char *titulo)
{
    int len = (int) strlen(titulo);
    int ancho = TUI_ANCHO;

    /* Si el título es más largo que el ancho, ampliamos el marco. */
    if (len + 4 > ancho)
        ancho = len + 4;

    int espacios = ancho - 2 - len;    /* huecos a repartir entre los lados */
    int izq = espacios / 2;
    int der = espacios - izq;

    tui_imprimir_linea('=', ancho);
    putchar('|');
    for (int i = 0; i < izq; i++) putchar(' ');
    printf(TUI_NEGRITA TUI_CYAN "%s" TUI_RESET, titulo);
    for (int i = 0; i < der; i++) putchar(' ');
    printf("|\n");
    tui_imprimir_linea('=', ancho);
}

/* ---------- Pantallas fijas ---------- */

void tui_bienvenida(void)
{
    tui_limpiar_pantalla();
    printf(TUI_ROSA TUI_NEGRITA);
    printf("\n");
    printf("   ____             _      ____              _    \n");
    printf("  | __ ) _   _  ___| | __ | __ )  __ _ _ __ | | __\n");
    printf("  |  _ \\| | | |/ __| |/ / |  _ \\ / _` | '_ \\| |/ /\n");
    printf("  | |_) | |_| | (__|   <  | |_) | (_| | | | |   < \n");
    printf("  |____/ \\__,_|\\___|_|\\_\\ |____/ \\__,_|_| |_|_|\\_\\\n");
    printf(TUI_RESET);
    printf("\n");
    tui_imprimir_linea('-', TUI_ANCHO);
    printf(TUI_CYAN "      Bienvenido a Buck Bank - Su dinero, seguro*\n" TUI_RESET);
    printf(TUI_AMARILLO "        (*seguridad no garantizada en SSI)\n" TUI_RESET);
    tui_imprimir_linea('-', TUI_ANCHO);
    printf("\n");
}

void tui_despedida(void)
{
    tui_limpiar_pantalla();
    printf("\n");
    tui_imprimir_linea('=', TUI_ANCHO);
    printf(TUI_CYAN TUI_NEGRITA
           "   Gracias por confiar en Buck Bank. Hasta pronto!\n"
           TUI_RESET);
    tui_imprimir_linea('=', TUI_ANCHO);
    printf("\n");
}

/* ---------- Menús ---------- */

int tui_mostrar_menu(const char *titulo, const char *opciones[],
                     int n, int incluir_volver)
{
    tui_limpiar_pantalla();
    tui_imprimir_titulo(titulo);

    for (int i = 0; i < n; i++)
        printf("  " TUI_NEGRITA "%d." TUI_RESET " %s\n", i + 1, opciones[i]);

    if (incluir_volver)
        printf("  " TUI_NEGRITA "0." TUI_RESET " Volver\n");

    tui_imprimir_linea('-', TUI_ANCHO);
    printf("Seleccione una opcion: ");

    int min = incluir_volver ? 0 : 1;
    return tui_leer_opcion(min, n);
}

int tui_leer_opcion(int min, int max)
{
    int opcion;
    int leidos;

    while (1) {
        leidos = scanf("%d", &opcion);

        if (leidos != 1) {
            /* Entrada no numérica: limpiamos y reintentamos. */
            tui_limpiar_buffer_entrada();
            tui_mensaje_error("Entrada no valida. Introduzca un numero.");
            printf("Seleccione una opcion: ");
            continue;
        }

        tui_limpiar_buffer_entrada();   /* descarta el resto de la línea */

        if (opcion < min || opcion > max) {
            tui_mensaje_error("Opcion fuera de rango. Intentelo de nuevo.");
            printf("Seleccione una opcion: ");
            continue;
        }

        return opcion;
    }
}

void tui_leer_cadena(const char *prompt, char *destino, int tam)
{
    if (destino == NULL || tam <= 0)
        return;
 
    printf("%s", prompt);
 
    if (fgets(destino, tam, stdin) == NULL) {
        destino[0] = '\0';
        return;
    }
 
    size_t len = strlen(destino);
    if (len > 0 && destino[len - 1] == '\n') {
        /* Caso normal: quitamos el salto de línea. */
        destino[len - 1] = '\0';
    } else {
        /* El usuario escribió más de lo que cabía: vaciamos el resto
         * de la línea para que no estorbe en la siguiente lectura. */
        tui_limpiar_buffer_entrada();
    }
}

/* ---------- Mensajes coloreados ---------- */

void tui_mensaje_info(const char *msg)
{
    printf(TUI_AZUL "[i] %s" TUI_RESET "\n", msg);
}

void tui_mensaje_error(const char *msg)
{
    printf(TUI_ROJO "[!] %s" TUI_RESET "\n", msg);
}

void tui_mensaje_exito(const char *msg)
{
    printf(TUI_VERDE "[OK] %s" TUI_RESET "\n", msg);
}

/* ---------- Utilidades ---------- */

void tui_pausar(void)
{
    printf("\n" TUI_AMARILLO "Pulse ENTER para continuar..." TUI_RESET);
    getchar();
}