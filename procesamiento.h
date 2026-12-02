#ifndef PROCESAMIENTO_H
#define PROCESAMIENTO_H

/* ============================================================
 *  procesamiento.h
 *  Módulo de procesamiento de información de Buck Bank.
 *
 *  Reúne las operaciones que usan y procesan los datos
 *  almacenados (las cuentas de gestor_datos):
 *    1. Transferencia entre cuentas
 *    2. Ordenación y filtrado de registros
 *    3. Estadísticas / resumen + generación de informe (.txt)
 * ============================================================ */

/* Fichero donde se vuelca el informe generado. */
#define PROC_FICHERO_INFORME "informe.txt"

/* ---------- Estadísticas del banco ---------- */
typedef struct {
    int    n;              /* número de cuentas                     */
    double total;          /* saldo total                           */
    double media;          /* saldo medio                           */
    int    n_corriente;    /* cuentas de tipo corriente             */
    int    n_ahorro;       /* cuentas de tipo ahorro                */
    int    idx_max;        /* índice de la cuenta con mayor saldo   */
    int    idx_min;        /* índice de la cuenta con menor saldo   */
} ProcStats;

/* Calcula las estadísticas a partir de los datos almacenados. */
ProcStats proc_calcular_stats(void);

/* Genera un informe de texto con el listado y las estadísticas.
 * Devuelve 0 si se escribió correctamente, != 0 si hubo error. */
int proc_generar_informe(const char *ruta);

/* ---------- Submenú ---------- */
void proc_ejecutar_menu(void);

#endif /* PROCESAMIENTO_H */
