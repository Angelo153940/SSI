/* ============================================================
 *  procesamiento.c
 *  Implementación del módulo de procesamiento de información.
 * ============================================================ */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "procesamiento.h"
#include "gestor_datos.h"
#include "interfaz_TUI.h"

/* ============================================================
 *  Estadísticas (cálculos / resúmenes)
 * ============================================================ */

ProcStats proc_calcular_stats(void)
{
    ProcStats s;
    s.n = gd_num_registros();
    s.total = 0.0;
    s.media = 0.0;
    s.n_corriente = 0;
    s.n_ahorro = 0;
    s.idx_max = -1;
    s.idx_min = -1;

    for (int i = 0; i < s.n; i++) {
        const Cuenta *c = gd_obtener(i);
        s.total += c->saldo;

        if (c->tipo == GD_CORRIENTE) s.n_corriente++;
        else                         s.n_ahorro++;

        if (s.idx_max == -1 || c->saldo > gd_obtener(s.idx_max)->saldo)
            s.idx_max = i;
        if (s.idx_min == -1 || c->saldo < gd_obtener(s.idx_min)->saldo)
            s.idx_min = i;
    }

    if (s.n > 0)
        s.media = s.total / s.n;

    return s;
}

/* ============================================================
 *  Ordenación (comparadores para qsort sobre índices)
 * ============================================================ */

static int cmp_saldo_desc(const void *a, const void *b)
{
    double sa = gd_obtener(*(const int *) a)->saldo;
    double sb = gd_obtener(*(const int *) b)->saldo;
    if (sa < sb) return 1;
    if (sa > sb) return -1;
    return 0;
}

static int cmp_saldo_asc(const void *a, const void *b)
{
    return -cmp_saldo_desc(a, b);
}

static int cmp_titular(const void *a, const void *b)
{
    const char *ta = gd_obtener(*(const int *) a)->titular;
    const char *tb = gd_obtener(*(const int *) b)->titular;
    return strcmp(ta, tb);
}

/* ============================================================
 *  Impresión de tablas (reutilizable en pantalla y en informe)
 * ============================================================ */

static void escribir_cabecera(FILE *f)
{
    fprintf(f, "  %-14s | %-20s | %-10s | %12s\n",
            "NUMERO", "TITULAR", "TIPO", "SALDO (EUR)");
    for (int i = 0; i < 66; i++) fputc('-', f);
    fputc('\n', f);
}

static void escribir_fila(FILE *f, const Cuenta *c)
{
    fprintf(f, "  %-14s | %-20s | %-10s | %12.2f\n",
            c->numero, c->titular, gd_tipo_cadena(c->tipo), c->saldo);
}

static void escribir_stats(FILE *f, ProcStats s)
{
    fprintf(f, "RESUMEN DEL BANCO\n");
    fprintf(f, "  Cuentas totales : %d\n", s.n);
    fprintf(f, "  Saldo total     : %.2f EUR\n", s.total);
    fprintf(f, "  Saldo medio     : %.2f EUR\n", s.media);
    fprintf(f, "  Corrientes      : %d\n", s.n_corriente);
    fprintf(f, "  Ahorro          : %d\n", s.n_ahorro);
    if (s.idx_max != -1) {
        const Cuenta *mx = gd_obtener(s.idx_max);
        fprintf(f, "  Mayor saldo     : %s (%s) -> %.2f EUR\n",
                mx->numero, mx->titular, mx->saldo);
    }
    if (s.idx_min != -1) {
        const Cuenta *mn = gd_obtener(s.idx_min);
        fprintf(f, "  Menor saldo     : %s (%s) -> %.2f EUR\n",
                mn->numero, mn->titular, mn->saldo);
    }
}

/* ============================================================
 *  Generación de informe (.txt)
 * ============================================================ */

int proc_generar_informe(const char *ruta)
{
    if (ruta == NULL) return 1;

    FILE *f = fopen(ruta, "w");
    if (f == NULL) return 1;

    int error = 0;

    if (fprintf(f, "========================================\n") < 0) error = 1;
    fprintf(f, "        INFORME BUCK BANK\n");
    fprintf(f, "========================================\n\n");

    /* Listado ordenado por saldo descendente. */
    int n = gd_num_registros();
    fprintf(f, "LISTADO DE CUENTAS (ordenado por saldo)\n");
    if (n == 0) {
        fprintf(f, "  (no hay cuentas registradas)\n");
    } else {
        int *idx = malloc(sizeof(int) * n);
        if (idx == NULL) { fclose(f); return 1; }
        for (int i = 0; i < n; i++) idx[i] = i;
        qsort(idx, n, sizeof(int), cmp_saldo_desc);

        escribir_cabecera(f);
        for (int i = 0; i < n; i++)
            escribir_fila(f, gd_obtener(idx[i]));
        free(idx);
    }

    fprintf(f, "\n");
    escribir_stats(f, proc_calcular_stats());

    if (ferror(f)) error = 1;
    if (fclose(f) != 0) error = 1;
    return error;
}

/* ============================================================
 *  Pantallas interactivas
 * ============================================================ */

/* Imprime por pantalla con el mismo formato que el informe. */
static void imprimir_cabecera_pant(void)
{
    escribir_cabecera(stdout);
}

/* --- 1. Ordenación y filtrado --- */
static void pantalla_ordenar(void)
{
    const char *crit[] = {
        "Saldo (mayor a menor)",
        "Saldo (menor a mayor)",
        "Titular (A-Z)"
    };
    int c = tui_mostrar_menu("ORDENAR / FILTRAR CUENTAS", crit, 3, 1);
    if (c == 0) return;

    const char *filtros[] = {
        "Todas",
        "Solo corrientes",
        "Solo ahorro"
    };
    int fil = tui_mostrar_menu("FILTRAR POR TIPO", filtros, 3, 1);
    if (fil == 0) return;

    int n = gd_num_registros();
    tui_limpiar_pantalla();
    tui_imprimir_titulo("CUENTAS ORDENADAS");

    if (n == 0) {
        tui_mensaje_info("No hay cuentas registradas.");
        tui_pausar();
        return;
    }

    /* Construimos un array de índices con los que pasan el filtro. */
    int *idx = malloc(sizeof(int) * n);
    if (idx == NULL) { tui_mensaje_error("Sin memoria."); tui_pausar(); return; }

    /* fil: 1 = Todas, 2 = Solo corrientes, 3 = Solo ahorro. */
    int m = 0;
    for (int i = 0; i < n; i++) {
        const Cuenta *cu = gd_obtener(i);
        if (fil == 2 && cu->tipo != GD_CORRIENTE) continue;
        if (fil == 3 && cu->tipo != GD_AHORRO)    continue;
        idx[m++] = i;
    }

    /* Ordenamos SOLO la copia de índices (no tocamos el almacenamiento). */
    if (c == 1) qsort(idx, m, sizeof(int), cmp_saldo_desc);
    else if (c == 2) qsort(idx, m, sizeof(int), cmp_saldo_asc);
    else qsort(idx, m, sizeof(int), cmp_titular);

    if (m == 0) {
        tui_mensaje_info("Ninguna cuenta cumple el filtro.");
    } else {
        imprimir_cabecera_pant();
        for (int i = 0; i < m; i++)
            escribir_fila(stdout, gd_obtener(idx[i]));
        printf("\n  %d cuenta(s).\n", m);
    }

    free(idx);
    tui_pausar();
}

/* --- 2. Estadísticas / resumen --- */
static void pantalla_estadisticas(void)
{
    tui_limpiar_pantalla();
    tui_imprimir_titulo("ESTADISTICAS DEL BANCO");

    ProcStats s = proc_calcular_stats();
    if (s.n == 0) {
        tui_mensaje_info("No hay cuentas para calcular estadisticas.");
        tui_pausar();
        return;
    }

    printf("  Cuentas totales : %d\n", s.n);
    printf("  Saldo total     : %.2f EUR\n", s.total);
    printf("  Saldo medio     : %.2f EUR\n", s.media);
    printf("  Corrientes      : %d\n", s.n_corriente);
    printf("  Ahorro          : %d\n", s.n_ahorro);

    const Cuenta *mx = gd_obtener(s.idx_max);
    const Cuenta *mn = gd_obtener(s.idx_min);
    printf("  Mayor saldo     : %s (%s) -> %.2f EUR\n",
           mx->numero, mx->titular, mx->saldo);
    printf("  Menor saldo     : %s (%s) -> %.2f EUR\n",
           mn->numero, mn->titular, mn->saldo);

    tui_pausar();
}

/* --- 3. Generar informe --- */
static void pantalla_informe(void)
{
    tui_limpiar_pantalla();
    tui_imprimir_titulo("GENERAR INFORME");

    int err = proc_generar_informe(PROC_FICHERO_INFORME);
    if (err == 0)
        tui_mensaje_exito("Informe generado en " PROC_FICHERO_INFORME);
    else
        tui_mensaje_error("No se pudo generar el informe.");

    tui_pausar();
}

/* ============================================================
 *  Submenú
 * ============================================================ */

void proc_ejecutar_menu(void)
{
    const char *opciones[] = {
        "Ordenar / filtrar cuentas",
        "Estadisticas y resumen",
        "Generar informe (.txt)"
    };
    const int N = 3;

    int salir = 0;
    while (!salir) {
        int op = tui_mostrar_menu("PROCESAMIENTO DE INFORMACION", opciones, N, 1);
        switch (op) {
            case 1: pantalla_ordenar();      break;
            case 2: pantalla_estadisticas(); break;
            case 3: pantalla_informe();      break;
            case 0: salir = 1;               break;
        }
    }
}
