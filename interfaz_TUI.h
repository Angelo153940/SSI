#ifndef INTERFAZ_TUI_H
#define INTERFAZ_TUI_H

/* ============================================================
 *  interfaz_TUI.h
 *  Módulo de interfaz de texto (TUI) para Buck Bank.
 *
 *  Contiene funciones genéricas y reutilizables para pintar
 *  menús, títulos, marcos y mensajes. El resto de módulos
 *  (cuentas, clientes, transacciones...) las usarán para no
 *  repetir código de presentación.
 * ============================================================ */

/* ---------- Códigos de color ANSI ---------- */
#define TUI_RESET   "\x1b[0m"
#define TUI_ROJO    "\x1b[31m"
#define TUI_VERDE   "\x1b[32m"
#define TUI_AMARILLO "\x1b[93m"
#define TUI_AZUL    "\x1b[34m"
#define TUI_CYAN    "\x1b[36m"
#define TUI_ROSA "\x1b[95m"
#define TUI_NEGRITA "\x1b[1m"

/* Ancho por defecto de los marcos/menús */
#define TUI_ANCHO 50

/* ---------- Limpieza y buffer ---------- */

/* Limpia la pantalla de la terminal. */
void tui_limpiar_pantalla(void);

/* Vacía el buffer de stdin (evita bugs al mezclar scanf/fgets). */
void tui_limpiar_buffer_entrada(void);

/* ---------- Pantallas fijas ---------- */

/* Pantalla de bienvenida con el logo de Buck Bank. */
void tui_bienvenida(void);

/* Mensaje de cierre al salir. */
void tui_despedida(void);

/* ---------- Dibujo de marcos ---------- */

/* Dibuja una línea separadora de 'longitud' caracteres 'c'. */
void tui_imprimir_linea(char c, int longitud);

/* Dibuja un título centrado dentro de un marco. */
void tui_imprimir_titulo(const char *titulo);

/* ---------- Menús ---------- */

/*
 * Pinta un menú numerado y devuelve la opción elegida (ya validada).
 *   titulo         -> título que aparece en el marco superior
 *   opciones       -> array de cadenas con el texto de cada opción
 *   n              -> número de opciones del array
 *   incluir_volver -> si es distinto de 0, añade "0. Volver"
 *
 * Devuelve el número de la opción seleccionada (0..n si incluir_volver).
 */
int tui_mostrar_menu(const char *titulo, const char *opciones[],
                     int n, int incluir_volver);

/*
 * Lee un número entero por teclado validando que esté en [min, max]
 * y gestionando entradas no numéricas. Repite hasta obtener algo válido.
 */
int tui_leer_opcion(int min, int max);

/*
 * Lee una línea de texto por teclado de forma segura.
 *   prompt  -> texto a mostrar antes de leer (p. ej. "Usuario: ")
 *   destino -> buffer donde guardar lo leído
 *   tam     -> tamaño del buffer (incluye el '\0')
 * Elimina el salto de línea final y nunca desborda el buffer.
 */
void tui_leer_cadena(const char *prompt, char *destino, int tam);

/* ---------- Mensajes coloreados ---------- */

void tui_mensaje_info(const char *msg);    /* azul  */
void tui_mensaje_error(const char *msg);   /* rojo  */
void tui_mensaje_exito(const char *msg);   /* verde */

/* ---------- Utilidades ---------- */

/* "Pulse ENTER para continuar..." */
void tui_pausar(void);

#endif /* INTERFAZ_TUI_H */
