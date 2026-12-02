/* ============================================================
 *  cajero.c
 *  Cajero automático con arte ASCII y animación de billete.
 * ============================================================ */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>      /* usleep() */
#include "cajero.h"
#include "gestor_datos.h"
#include "interfaz_TUI.h"
#include "vulnerable.h"   /* leer_sin_limite(): concepto vulnerable */

/* Velocidad de la animación (microsegundos por fotograma). */
#define CAJERO_FRAME_US 130000
#define CANVAS_H 6        /* filas por encima del cajero donde viaja el billete */

/* ---------- Arte ASCII ---------- */
static const char *ATM[] = {
    "          .-==========================-.",
    "          |     BUCK BANK   -  CAJERO   |",
    "          |   .----------------------.  |",
    "          |   |     B U C K   $$$     |  |",
    "          |   |     saldo  seguro     |  |",
    "          |   '----------------------'  |",
    "          |       [1] [2] [3]           |",
    "          |       [4] [5] [6]           |",
    "          |       [7] [8] [9]           |",
    "          |    ______________________   |",
    "          |   [====  R A N U R A  ====]  |",
    "          '-==========================-'"
};
static const int ATM_N = sizeof(ATM) / sizeof(ATM[0]);

static const char *BILL[] = {
    "              .------------------.",
    "              | $   B U C K   $  |",
    "              '------------------'"
};

/* ---------- Dibujo de un fotograma ---------- */
/* r = fila superior del billete dentro del "canvas"; si bill_visible
 * es 0, no se dibuja el billete (ha entrado/salido del cajero). */
static void dibujar_escena(int r, int bill_visible, const char *rotulo)
{
    tui_limpiar_pantalla();
    tui_imprimir_titulo("CAJERO BUCK BANK");

    for (int fila = 0; fila < CANVAS_H; fila++) {
        if (bill_visible && fila >= r && fila < r + 3)
            printf(TUI_VERDE "%s" TUI_RESET "\n", BILL[fila - r]);
        else
            printf("\n");
    }

    for (int i = 0; i < ATM_N; i++)
        printf(TUI_CYAN "%s" TUI_RESET "\n", ATM[i]);

    if (rotulo != NULL)
        printf("\n   %s\n", rotulo);

    fflush(stdout);   /* forzamos el pintado inmediato de cada fotograma */
}

/* El billete cae desde arriba y entra por la ranura. */
static void animar_ingreso(void)
{
    for (int r = 0; r <= CANVAS_H - 3; r++) {
        dibujar_escena(r, 1, "Introduciendo billete...");
        usleep(CAJERO_FRAME_US);
    }
    dibujar_escena(0, 0, "Contando el dinero...");
    usleep(CAJERO_FRAME_US * 2);
}

/* El billete sale por la ranura y sube hasta salir. */
static void animar_retiro(void)
{
    for (int r = CANVAS_H - 3; r >= 0; r--) {
        dibujar_escena(r, 1, "Dispensando billete...");
        usleep(CAJERO_FRAME_US);
    }
    dibujar_escena(0, 0, "Retire su dinero, por favor.");
    usleep(CAJERO_FRAME_US * 2);
}

/* ---------- Lectura de importe ---------- */
static int leer_importe(const char *prompt, double *out)
{
    char buf[32];
    tui_leer_cadena(prompt, buf, sizeof(buf));
    char *fin = NULL;
    double v = strtod(buf, &fin);
    if (fin == buf) return 0;
    while (*fin == ' ' || *fin == '\n' || *fin == '\t') fin++;
    if (*fin != '\0') return 0;
    *out = v;
    return 1;
}

/* ---------- Operación común a ingresar y retirar ---------- */
/* es_ingreso = 1 -> ingresar ; 0 -> retirar */
static void operar(int es_ingreso)
{
    char numero[16];
    double importe;

    tui_limpiar_pantalla();
    tui_imprimir_titulo(es_ingreso ? "INGRESAR DINERO" : "RETIRAR DINERO");
    tui_mensaje_info("Deje el numero vacio para cancelar.");

    tui_leer_cadena("Numero de cuenta: ", numero, sizeof(numero));
    if (numero[0] == '\0') { tui_mensaje_info("Operacion cancelada."); tui_pausar(); return; }

    const Cuenta *c = gd_buscar_por_numero(numero);
    if (c == NULL) {
        tui_mensaje_error("No existe ninguna cuenta con ese numero.");
        tui_pausar();
        return;
    }

    printf("  Titular: %s | Saldo actual: %.2f EUR\n", c->titular, c->saldo);

    if (!leer_importe("Importe (EUR): ", &importe)) {
        tui_mensaje_error("El importe debe ser un numero. Operacion cancelada.");
        tui_pausar();
        return;
    }

    gd_resultado r = es_ingreso ? gd_ingresar(numero, importe)
                                : gd_retirar(numero, importe);

    if (r != GD_OK) {
        tui_mensaje_error(gd_strerror(r));
        tui_pausar();
        return;
    }

    /* Animación tras una operación correcta. */
    if (es_ingreso) animar_ingreso();
    else            animar_retiro();

    /* Releemos la cuenta para mostrar el saldo actualizado. */
    c = gd_buscar_por_numero(numero);
    char msg[80];
    snprintf(msg, sizeof(msg), "%s de %.2f EUR. Nuevo saldo: %.2f EUR",
             es_ingreso ? "Ingreso" : "Retirada", importe, c->saldo);
    tui_mensaje_exito(msg);
    tui_pausar();
}

/* ---------- Transferencia entre cuentas ---------- */
static void pantalla_transferencia(void)
{
    char origen[16], destino[16];
    char concepto[64];        /* concepto del recibo (buffer pequeño en pila) */
    double importe;

    tui_limpiar_pantalla();
    tui_imprimir_titulo("TRANSFERENCIA ENTRE CUENTAS");
    tui_mensaje_info("Deje la cuenta origen vacia para cancelar.");

    tui_leer_cadena("Cuenta origen : ", origen, sizeof(origen));
    if (origen[0] == '\0') { tui_mensaje_info("Operacion cancelada."); tui_pausar(); return; }

    tui_leer_cadena("Cuenta destino: ", destino, sizeof(destino));

    if (!leer_importe("Importe (EUR) : ", &importe)) {
        tui_mensaje_error("El importe debe ser un numero. Operacion cancelada.");
        tui_pausar();
        return;
    }

    /* Concepto de la transferencia: aparecera en el recibo. La lectura
     * se hace con leer_sin_limite(), que NO comprueba el tamaño del
     * buffer -> un concepto largo desborda la pila y sobrescribe la
     * direccion de retorno de esta funcion. ESTE ES EL OVERFLOW. */
    printf("Concepto      : ");
    fflush(stdout);
    leer_sin_limite(concepto);   /* <-- desbordamiento */

    gd_resultado r = gd_transferir(origen, destino, importe);
    if (r != GD_OK) {
        tui_mensaje_error(gd_strerror(r));
        tui_pausar();
        return;
    }

    const Cuenta *co = gd_buscar_por_numero(origen);
    const Cuenta *cd = gd_buscar_por_numero(destino);
    char msg[160];
    snprintf(msg, sizeof(msg), "Transferidos %.2f EUR de %s a %s (%s).",
             importe, origen, destino, concepto);
    tui_mensaje_exito(msg);
    printf("  %s: %.2f EUR    |    %s: %.2f EUR\n",
           co->numero, co->saldo, cd->numero, cd->saldo);
    tui_pausar();
}

/* ---------- Submenú ---------- */
void cajero_ejecutar_menu(void)
{
    const char *opciones[] = {
        "Ingresar dinero",
        "Retirar dinero",
        "Transferencia entre cuentas"
    };
    const int N = 3;

    int salir = 0;
    while (!salir) {
        int op = tui_mostrar_menu("CAJERO AUTOMATICO", opciones, N, 1);
        switch (op) {
            case 1: operar(1);             break;   /* ingresar     */
            case 2: operar(0);             break;   /* retirar      */
            case 3: pantalla_transferencia(); break;/* transferencia */
            case 0: salir = 1;             break;
        }
    }
}