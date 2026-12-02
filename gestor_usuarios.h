#ifndef GESTOR_USUARIOS_H
#define GESTOR_USUARIOS_H

/* ============================================================
 *  gestor_usuarios.h
 *  Módulo de gestión de usuarios para Buck Bank.
 *
 *  Responsabilidades:
 *    - Registro de nuevos usuarios
 *    - Inicio de sesión (login) y validación de credenciales
 *    - Control de usuarios duplicados
 *    - Cierre de sesión (logout)
 *    - Almacenamiento y recuperación en ficheros locales
 *    - Acceso a la información asociada a cada usuario
 * ============================================================ */

/* ---------- Límites ---------- */
#define GU_MAX_USUARIOS 100   /* máximo de usuarios en memoria        */
#define GU_MAX_USER     32    /* longitud máx. del nombre de usuario  */
#define GU_MAX_PASS     32    /* longitud máx. de la contraseña       */
#define GU_MAX_NOMBRE   64    /* longitud máx. del nombre completo    */

/* Ruta por defecto del fichero de usuarios. */
#define GU_FICHERO_DEFECTO "usuarios.dat"

/* ---------- Códigos de retorno ---------- */
typedef enum {
    GU_OK = 0,            /* operación correcta                        */
    GU_ERR_PARAM,         /* parámetro nulo o inválido                 */
    GU_ERR_DUPLICADO,     /* ya existe un usuario con ese nombre       */
    GU_ERR_LLENO,         /* se alcanzó GU_MAX_USUARIOS                */
    GU_ERR_NO_EXISTE,     /* el usuario no existe                      */
    GU_ERR_PASS,          /* contraseña incorrecta                     */
    GU_ERR_FICHERO,       /* error al abrir/leer/escribir el fichero   */
    GU_ERR_SESION,        /* operación que requiere (o impide) sesión  */
    GU_ERR_LONGITUD       /* usuario/contraseña vacíos o demasiado largos */
} gu_resultado;

/* ---------- Estructura de usuario ---------- */
typedef struct {
    char usuario[GU_MAX_USER];
    char password[GU_MAX_PASS];
    char nombre[GU_MAX_NOMBRE];
    double saldo;              /* información asociada (ejemplo: saldo) */
} Usuario;

/* ============================================================
 *  Almacenamiento y recuperación (ficheros locales)
 * ============================================================ */

/*
 * Carga los usuarios desde 'ruta' a memoria, reemplazando los que
 * hubiera. Si el fichero no existe, se considera base vacía (GU_OK).
 */
gu_resultado gu_cargar(const char *ruta);

/* Guarda todos los usuarios de memoria en 'ruta'. */
gu_resultado gu_guardar(const char *ruta);

/* ============================================================
 *  Gestión de cuentas de usuario
 * ============================================================ */

/*
 * Registra un nuevo usuario. Falla si ya existe (GU_ERR_DUPLICADO),
 * si no cabe (GU_ERR_LLENO) o si los datos son inválidos.
 * El saldo inicial se pone a 0.
 */
gu_resultado gu_registrar(const char *usuario,
                          const char *password,
                          const char *nombre);

/* Devuelve 1 si existe un usuario con ese nombre, 0 si no. */
int gu_existe_usuario(const char *usuario);

/* ============================================================
 *  Sesión
 * ============================================================ */

/*
 * Inicia sesión validando usuario + contraseña.
 * Devuelve GU_OK y deja la sesión activa, o el error correspondiente.
 */
gu_resultado gu_login(const char *usuario, const char *password);

/* Cierra la sesión actual. GU_ERR_SESION si no había ninguna. */
gu_resultado gu_logout(void);

/* Devuelve 1 si hay una sesión activa, 0 si no. */
int gu_hay_sesion(void);

/* ============================================================
 *  Acceso a la información del usuario
 * ============================================================ */

/*
 * Devuelve un puntero (solo lectura) al usuario con la sesión activa,
 * o NULL si no hay sesión. No modificar los datos a través de él.
 */
const Usuario *gu_usuario_actual(void);

/* Busca un usuario por nombre. Devuelve puntero o NULL si no existe. */
const Usuario *gu_buscar_usuario(const char *usuario);

/* Número de usuarios actualmente en memoria. */
int gu_num_usuarios(void);

/* Texto descriptivo para un código gu_resultado (para mensajes). */
const char *gu_strerror(gu_resultado codigo);

/* ============================================================
 *  Interfaz interactiva (submenú)
 * ============================================================ */

/*
 * Muestra el submenú de gestión de usuarios y atiende las opciones
 * (registro, login, logout, ver info, guardar, cargar) usando el
 * módulo TUI. Se mantiene en bucle hasta que el usuario elige "Volver".
 */
void gu_ejecutar_menu(void);

#endif /* GESTOR_USUARIOS_H */