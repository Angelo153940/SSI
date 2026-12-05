#include <stdio.h>
#include <string.h>
#include "interfaz_TUI.h"

/* ---------- Limpieza y buffer ---------- */

void limpiar_pantalla(void)
{
    /* Secuencia ANSI que se envía a una terminal para indicarle que realice una acción: 
        \x1b: indica que inicia una secuencia ANSI
        [2J: ordena borrar lo que haya en pantalla.
        [3J: ordena borrar el historial de desplazamiento (scrollback) de la terminal.
        [H: mueve el cursor arriba-izquierda (posición inicial). 
    */
    printf("\x1b[2J\x1b[3J\x1b[H");
    fflush(stdout); // forzamos el vaciado del buffer de salida (el printf no tiene \n y puede quedarse en espera)
}

void limpiar_buffer_entrada(void)
{
    int c;
    /* Consume caracteres hasta el salto de línea o fin de fichero. */
    while ((c = getchar()) != '\n' && c != EOF);
}

/* ---------- Mensajes coloreados ---------- */

void mensaje_info(const char *msg)
{
    printf(TUI_NARANJA "[i] %s" TUI_RESET_COLOR "\n", msg);
}

void mensaje_error(const char *msg)
{
    printf(TUI_ROJO "[!] %s" TUI_RESET_COLOR "\n", msg);
}

void mensaje_exito(const char *msg)
{
    printf(TUI_VERDE "[OK] %s" TUI_RESET_COLOR "\n", msg);
}

/* ---------- Utilidades ---------- */

#include <termios.h>
#include <unistd.h>

void pausar(void)
{
    struct termios config_actual, config_nueva;
    printf("\n" TUI_AMARILLO "Pulse ENTER para continuar..." TUI_RESET_COLOR);
    fflush(stdout);

    // Obtenemos la configuración actual de la terminal.
    tcgetattr(STDIN_FILENO, &config_actual);

    config_nueva = config_actual;

    // Desactivamos la escritura automática de los caracteres.
    config_nueva.c_lflag &= ~ECHO;

    // Aplicamos la nueva configuración.
    tcsetattr(STDIN_FILENO, TCSANOW, &config_nueva);

    // Leemos caracteres hasta recibir ENTER.
    int caracter;
    do
    {
        caracter = getchar();
    } while (caracter != '\n' && caracter != EOF);

    // Restauramos la configuración original.
    tcsetattr(STDIN_FILENO, TCSANOW, &config_actual);
    printf("\n");
}

int cancelar(const char *texto)
{
    const size_t LONG_CANCELAR = 8;
    /* Ignoramos los espacios en blanco del final. */
    size_t longitud = strlen(texto);
    while (longitud > 0 &&
          (texto[longitud - 1] == ' ' ||
           texto[longitud - 1] == '\t' ||
           texto[longitud - 1] == '\n')) {
        longitud--;
    }

    if (longitud == LONG_CANCELAR && 
             strncasecmp(texto, "cancelar", longitud) == 0) {// strncasecmp compara cadenas ignorando mayúsculas y minúsculas
        mensaje_info("Operacion cancelada."); 
        pausar(); 
        return 1;
    }
    return 0;
}

/* ---------- Dibujo de marcos ---------- */

void imprimir_linea(char c, int longitud)
{
    for (int i = 0; i < longitud; i++)
        putchar(c);
    putchar('\n');
}

void imprimir_titulo(const char *titulo)
{
    int len = (int) strlen(titulo);
    int ancho = TUI_ANCHO;

    /* Si el título es más largo que el ancho, ampliamos el marco. */
    if (len + 4 > ancho) // + 4 representa los dos bordes "|" y el espacio que se deja con cada borde
        ancho = len + 4;

    int espacios = ancho - 2 - len;    /* huecos a repartir entre los lados. El -2 es por los bordes "|" que ya ocupan un espacio*/
    int izq = espacios / 2;
    int der = espacios - izq;

    imprimir_linea('=', ancho);
    putchar('|'); // borde izq
    for (int i = 0; i < izq; i++) putchar(' ');
    printf(TUI_NEGRITA TUI_CYAN "%s" TUI_RESET_COLOR, titulo);
    for (int i = 0; i < der; i++) putchar(' ');
    printf("|\n"); // borde der
    imprimir_linea('=', ancho);
}

/* ---------- Pantallas fijas ---------- */

void dar_bienvenida(void)
{
    limpiar_pantalla();
    printf(TUI_NEGRITA TUI_ROSA);
    printf("\n");
    printf("   ____             _      ____              _    \n");
    printf("  | __ ) _   _  ___| | __ | __ )  __ _ _ __ | | __\n");
    printf("  |  _ \\| | | |/ __| |/ / |  _ \\ / _` | '_ \\| |/ /\n");
    printf("  | |_) | |_| | (__|   <  | |_) | (_| | | | |   < \n");
    printf("  |____/ \\__,_|\\___|_|\\_\\ |____/ \\__,_|_| |_|_|\\_\\\n");
    printf(TUI_RESET_COLOR);
    printf("\n");
    imprimir_linea('-', TUI_ANCHO);
    printf(TUI_CYAN "      Bienvenido a Buck Bank - Su dinero seguro*\n" TUI_RESET_COLOR);
    printf(TUI_AMARILLO "        (Seguridad no garantizada en SSI)\n" TUI_RESET_COLOR);
    imprimir_linea('-', TUI_ANCHO);
    printf("\n");
}

void despedir(void)
{
    limpiar_pantalla();
    printf("\n");
    imprimir_linea('=', TUI_ANCHO);
    printf(TUI_CYAN TUI_NEGRITA "   Gracias por confiar en Buck Bank. Hasta pronto!\n" TUI_RESET_COLOR);
    imprimir_linea('=', TUI_ANCHO);
    printf("\n");
}

/* ---------- Menús ---------- */

int mostrar_menu(const char *titulo, const char *opciones[], int num_opciones, int incluir_volver)
{
    limpiar_pantalla();
    imprimir_titulo(titulo);

    for (int i = 0; i < num_opciones; i++)
        printf("  " TUI_NEGRITA "%d." TUI_RESET_COLOR " %s\n", i + 1, opciones[i]);

    if (incluir_volver)
        printf("  " TUI_NEGRITA "0." TUI_RESET_COLOR " Volver\n");

    imprimir_linea('-', TUI_ANCHO);
    printf("Seleccione una opcion: ");

    int min = incluir_volver ? 0 : 1;
    return leer_opcion(min, num_opciones);
}

int leer_opcion(int min, int max)
{
    int opcion;
    int leidos;

    while (1) {
        leidos = scanf("%d", &opcion); 

        if (leidos == EOF) {
            /* No queda mas entrada que leer */
            return -1;
        }

        if (leidos != 1) { // Si scanf lee el formato que esperamos devuelve 1, sino, el formato es incorrecto
            /* Entrada no numérica: limpiamos y reintentamos. */
            limpiar_buffer_entrada();
            mensaje_error("Entrada no válida: Introduzca un numero.");
            printf("Seleccione una opcion: ");
            continue;
        }

        limpiar_buffer_entrada();   /* descarta el resto de la línea */

        if (opcion < min || opcion > max) {
            mensaje_error("Opcion fuera de rango: Inténtelo de nuevo.");
            printf("Seleccione una opcion: ");
            continue;
        }

        return opcion;
    }
}

void leer_cadena(const char *prompt, char *destino, int tamano)
{
    if (destino == NULL || tamano <= 0)
        return;
 
    printf("%s", prompt);
 
    if (fgets(destino, tamano, stdin) == NULL) {
        destino[0] = '\0'; // ponemos caracter nulo en la primera posición para dejar destino vacío
        return;
    }
 
    size_t len = strlen(destino);
    if (len > 0 && destino[len - 1] == '\n') {
        /* Caso normal: quitamos el salto de línea. */
        destino[len - 1] = '\0';
    } else {
        /* El usuario escribió más de lo que cabía: vaciamos el resto
         * de la línea para que no estorbe en la siguiente lectura. */
        limpiar_buffer_entrada();
    }
}
