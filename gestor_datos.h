#ifndef GESTOR_DATOS_H
#define GESTOR_DATOS_H

/* ============================================================
 *  gestor_datos.h
 *  Módulo de gestión de datos (registros) para Buck Bank.
 *
 *  Cada "registro" es una CUENTA BANCARIA. Cubre:
 *    - Creación de nuevos registros
 *    - Consulta y listado
 *    - Búsqueda por distintos criterios
 *    - Modificación de registros existentes
 *    - Eliminación de registros
 *    - Validación de los datos introducidos
 *    - Persistencia en fichero local
 * ============================================================ */

/* ---------- Límites ---------- */
#define GD_MAX_REGISTROS 100
#define GD_MAX_NUMERO    16    /* identificador de la cuenta (único)  */
#define GD_MAX_TITULAR   64    /* nombre del titular                  */

#define GD_FICHERO_DEFECTO "cuentas.dat"

/* ---------- Tipo de cuenta ---------- */
typedef enum {
    GD_CORRIENTE = 0,
    GD_AHORRO    = 1
} gd_tipo_cuenta;

/* ---------- Códigos de retorno ---------- */
typedef enum {
    GD_OK = 0,
    GD_ERR_PARAM,        /* parámetro nulo                         */
    GD_ERR_DUPLICADO,    /* ya existe una cuenta con ese número    */
    GD_ERR_LLENO,        /* se alcanzó GD_MAX_REGISTROS            */
    GD_ERR_NO_EXISTE,    /* no hay cuenta con ese número           */
    GD_ERR_FICHERO,      /* error de fichero                       */
    GD_ERR_VALIDACION,   /* algún dato no supera la validación     */
    GD_ERR_IMPORTE,      /* importe nulo o negativo                */
    GD_ERR_SALDO,        /* fondos insuficientes para retirar      */
    GD_ERR_MISMA_CUENTA  /* origen y destino son la misma cuenta   */
} gd_resultado;

/* ---------- Estructura de registro (cuenta) ---------- */
typedef struct {
    char            numero[GD_MAX_NUMERO];
    char            titular[GD_MAX_TITULAR];
    gd_tipo_cuenta  tipo;
    double          saldo;
} Cuenta;

/* ============================================================
 *  Persistencia (ficheros locales)
 * ============================================================ */

gd_resultado gd_cargar(const char *ruta);
gd_resultado gd_guardar(const char *ruta);

/* ============================================================
 *  Operaciones CRUD
 * ============================================================ */

/* Crear: valida los datos, controla duplicados y añade el registro. */
gd_resultado gd_crear(const char *numero, const char *titular,
                      gd_tipo_cuenta tipo, double saldo);

/* Modificar: busca por 'numero' y actualiza titular, tipo y saldo
 * (el número de cuenta es la clave y no se cambia). */
gd_resultado gd_modificar(const char *numero, const char *nuevo_titular,
                          gd_tipo_cuenta nuevo_tipo, double nuevo_saldo);

/* Eliminar el registro con ese número. */
gd_resultado gd_eliminar(const char *numero);

/* Ingresar dinero en una cuenta (suma al saldo). importe > 0. */
gd_resultado gd_ingresar(const char *numero, double importe);

/* Retirar dinero de una cuenta. importe > 0 y <= saldo disponible. */
gd_resultado gd_retirar(const char *numero, double importe);

/* Transferir 'importe' de la cuenta 'origen' a la cuenta 'destino'.
 * Valida que ambas existan, que no sean la misma, importe > 0 y fondos
 * suficientes. La operación es atómica: o se hace entera o no se toca nada. */
gd_resultado gd_transferir(const char *origen, const char *destino, double importe);

/* ============================================================
 *  Consulta y acceso
 * ============================================================ */

/* Número de registros actualmente en memoria. */
int gd_num_registros(void);

/* Devuelve el registro en la posición 'indice' (0..n-1) o NULL. */
const Cuenta *gd_obtener(int indice);

/* Busca por número exacto. Devuelve puntero o NULL. */
const Cuenta *gd_buscar_por_numero(const char *numero);

/* ============================================================
 *  Utilidades
 * ============================================================ */

/* Nombre legible del tipo de cuenta. */
const char *gd_tipo_cadena(gd_tipo_cuenta tipo);

/* Texto descriptivo de un código gd_resultado. */
const char *gd_strerror(gd_resultado codigo);

/* ============================================================
 *  Interfaz interactiva (submenú)
 * ============================================================ */

void gd_ejecutar_menu(void);

#endif /* GESTOR_DATOS_H */
