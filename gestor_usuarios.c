/* ============================================================
 *  gestor_usuarios.c
 *  Implementación del módulo de gestión de usuarios.
 * ============================================================ */

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include "gestor_usuarios.h"
#include "interfaz_TUI.h"    /* la capa de submenú usa la TUI para pintar */

/* ---------- Estado interno del módulo ----------
 * Encapsulado con 'static': solo accesible desde este .c.
 * El resto del programa trabaja a través de las funciones gu_*.
 */
static Usuario usuarios[GU_MAX_USUARIOS];
static int     num_usuarios = 0;
static int     sesion_actual = -1;   /* índice del usuario logueado, -1 = ninguno */

/* ============================================================
 *  Utilidades internas
 * ============================================================ */

/* Comprueba que una cadena no sea NULL, ni vacía, ni más larga que 'max'
 * (incluyendo el '\0'). Devuelve 1 si es válida, 0 si no. */
static int cadena_valida(const char *s, size_t max)
{
    if (s == NULL)
        return 0;
    size_t len = strlen(s);
    if (len == 0 || len >= max)
        return 0;
    return 1;
}

/* Devuelve el índice del usuario con ese nombre, o -1 si no existe. */
static int indice_usuario(const char *usuario)
{
    if (usuario == NULL)
        return -1;
    for (int i = 0; i < num_usuarios; i++) {
        if (strcmp(usuarios[i].usuario, usuario) == 0)
            return i;
    }
    return -1;
}

/* ============================================================
 *  Almacenamiento y recuperación (ficheros locales)
 * ============================================================ */

gu_resultado gu_cargar(const char *ruta)
{
    if (ruta == NULL)
        return GU_ERR_PARAM;

    FILE *f = fopen(ruta, "r");
    if (f == NULL) {
        if (errno == ENOENT) {
            /* El fichero no existe aún: base vacía, no es un error. */
            num_usuarios = 0;
            return GU_OK;
        }
        /* Otro fallo (p. ej. permisos): sí es un error de lectura. */
        return GU_ERR_FICHERO;
    }

    num_usuarios = 0;
    char linea[256];

    /* Formato por línea:  usuario;password;nombre;saldo
     * Usamos anchos de campo en sscanf para no desbordar los buffers. */
    while (num_usuarios < GU_MAX_USUARIOS &&
           fgets(linea, sizeof(linea), f) != NULL) {

        Usuario u;
        int leidos = sscanf(linea, "%31[^;];%31[^;];%63[^;];%lf",
                            u.usuario, u.password, u.nombre, &u.saldo);

        /* Una línea válida debe tener los 4 campos. */
        if (leidos == 4) {
            usuarios[num_usuarios] = u;
            num_usuarios++;
        }
        /* Si no, se ignora la línea (fichero corrupto o comentario). */
    }

    fclose(f);
    return GU_OK;
}

gu_resultado gu_guardar(const char *ruta)
{
    if (ruta == NULL)
        return GU_ERR_PARAM;

    FILE *f = fopen(ruta, "w");
    if (f == NULL)
        return GU_ERR_FICHERO;

    int error = 0;
    for (int i = 0; i < num_usuarios; i++) {
        if (fprintf(f, "%s;%s;%s;%.2f\n",
                    usuarios[i].usuario,
                    usuarios[i].password,
                    usuarios[i].nombre,
                    usuarios[i].saldo) < 0) {
            error = 1;
            break;
        }
    }

    /* Detectamos errores de escritura (disco lleno, etc.) y de cierre. */
    if (ferror(f)) error = 1;
    if (fclose(f) != 0) error = 1;

    return error ? GU_ERR_FICHERO : GU_OK;
}

/* ============================================================
 *  Gestión de cuentas de usuario
 * ============================================================ */

int gu_existe_usuario(const char *usuario)
{
    return indice_usuario(usuario) != -1;
}

gu_resultado gu_registrar(const char *usuario,
                          const char *password,
                          const char *nombre)
{
    /* Validación de longitudes. */
    if (!cadena_valida(usuario, GU_MAX_USER) ||
        !cadena_valida(password, GU_MAX_PASS) ||
        !cadena_valida(nombre, GU_MAX_NOMBRE))
        return GU_ERR_LONGITUD;

    /* Control de duplicados. */
    if (gu_existe_usuario(usuario))
        return GU_ERR_DUPLICADO;

    /* ¿Hay sitio? */
    if (num_usuarios >= GU_MAX_USUARIOS)
        return GU_ERR_LLENO;

    /* Copia segura con strncpy + terminador explícito. */
    Usuario *u = &usuarios[num_usuarios];
    strncpy(u->usuario, usuario, GU_MAX_USER - 1);
    u->usuario[GU_MAX_USER - 1] = '\0';
    strncpy(u->password, password, GU_MAX_PASS - 1);
    u->password[GU_MAX_PASS - 1] = '\0';
    strncpy(u->nombre, nombre, GU_MAX_NOMBRE - 1);
    u->nombre[GU_MAX_NOMBRE - 1] = '\0';
    u->saldo = 0.0;

    num_usuarios++;
    return GU_OK;
}

/* ============================================================
 *  Sesión
 * ============================================================ */

gu_resultado gu_login(const char *usuario, const char *password)
{
    if (usuario == NULL || password == NULL)
        return GU_ERR_PARAM;

    int idx = indice_usuario(usuario);
    if (idx == -1)
        return GU_ERR_NO_EXISTE;

    if (strcmp(usuarios[idx].password, password) != 0)
        return GU_ERR_PASS;

    sesion_actual = idx;
    return GU_OK;
}

gu_resultado gu_logout(void)
{
    if (sesion_actual == -1)
        return GU_ERR_SESION;
    sesion_actual = -1;
    return GU_OK;
}

int gu_hay_sesion(void)
{
    return sesion_actual != -1;
}

/* ============================================================
 *  Acceso a la información del usuario
 * ============================================================ */

const Usuario *gu_usuario_actual(void)
{
    if (sesion_actual == -1)
        return NULL;
    return &usuarios[sesion_actual];
}

const Usuario *gu_buscar_usuario(const char *usuario)
{
    int idx = indice_usuario(usuario);
    if (idx == -1)
        return NULL;
    return &usuarios[idx];
}

int gu_num_usuarios(void)
{
    return num_usuarios;
}

const char *gu_strerror(gu_resultado codigo)
{
    switch (codigo) {
        case GU_OK:           return "Operacion correcta";
        case GU_ERR_PARAM:    return "Parametro invalido";
        case GU_ERR_DUPLICADO:return "Ya existe un usuario con ese nombre";
        case GU_ERR_LLENO:    return "No caben mas usuarios";
        case GU_ERR_NO_EXISTE:return "El usuario no existe";
        case GU_ERR_PASS:     return "Contrasena incorrecta";
        case GU_ERR_FICHERO:  return "Error de fichero";
        case GU_ERR_SESION:   return "No hay sesion activa";
        case GU_ERR_LONGITUD: return "Usuario o contrasena con longitud invalida";
        default:              return "Error desconocido";
    }
}

/* ============================================================
 *  Interfaz interactiva (submenú)
 *  Pantallas estáticas: solo usadas desde gu_ejecutar_menu.
 * ============================================================ */

/* --- Registro de nuevos usuarios (incluye control de duplicados) --- */
static void pantalla_registrar(void)
{
    char usuario[GU_MAX_USER];
    char password[GU_MAX_PASS];
    char nombre[GU_MAX_NOMBRE];

    tui_limpiar_pantalla();
    tui_imprimir_titulo("REGISTRO DE USUARIO");
    tui_mensaje_info("Deje el usuario vacio para cancelar.");

    tui_leer_cadena("Usuario         : ", usuario, sizeof(usuario));
    if (usuario[0] == '\0') { tui_mensaje_info("Operacion cancelada."); tui_pausar(); return; }

    tui_leer_cadena("Contrasena      : ", password, sizeof(password));
    tui_leer_cadena("Nombre completo : ", nombre, sizeof(nombre));

    gu_resultado r = gu_registrar(usuario, password, nombre);
    if (r == GU_OK)
        tui_mensaje_exito("Usuario registrado correctamente.");
    else
        tui_mensaje_error(gu_strerror(r));   /* p.ej. duplicado o longitud */

    tui_pausar();
}

/* --- Inicio de sesión (valida usuario y contraseña) --- */
static void pantalla_login(void)
{
    char usuario[GU_MAX_USER];
    char password[GU_MAX_PASS];

    tui_limpiar_pantalla();
    tui_imprimir_titulo("INICIAR SESION");

    if (gu_hay_sesion()) {
        tui_mensaje_info("Ya hay una sesion activa. Cierrela antes de entrar con otra.");
        tui_pausar();
        return;
    }

    tui_mensaje_info("Deje el usuario vacio para cancelar.");
    tui_leer_cadena("Usuario    : ", usuario, sizeof(usuario));
    if (usuario[0] == '\0') { tui_mensaje_info("Operacion cancelada."); tui_pausar(); return; }

    tui_leer_cadena("Contrasena : ", password, sizeof(password));

    gu_resultado r = gu_login(usuario, password);
    if (r == GU_OK)
        tui_mensaje_exito("Sesion iniciada. Bienvenido!");
    else
        tui_mensaje_error(gu_strerror(r));   /* no existe o contrasena mala */

    tui_pausar();
}

/* --- Cierre de sesión (logout) --- */
static void pantalla_logout(void)
{
    tui_limpiar_pantalla();
    tui_imprimir_titulo("CERRAR SESION");

    gu_resultado r = gu_logout();
    if (r == GU_OK)
        tui_mensaje_exito("Sesion cerrada correctamente.");
    else
        tui_mensaje_error(gu_strerror(r));   /* no habia sesion */

    tui_pausar();
}

/* --- Acceso a la información del usuario de la sesión --- */
static void pantalla_info(void)
{
    tui_limpiar_pantalla();
    tui_imprimir_titulo("MI INFORMACION");

    const Usuario *u = gu_usuario_actual();
    if (u == NULL) {
        tui_mensaje_error("No hay sesion activa. Inicie sesion primero.");
    } else {
        printf("  Usuario : %s\n", u->usuario);
        printf("  Nombre  : %s\n", u->nombre);
        printf("  Saldo   : %.2f EUR\n", u->saldo);
    }

    tui_pausar();
}

/* --- Guardar usuarios en fichero local --- */
static void pantalla_guardar(void)
{
    tui_limpiar_pantalla();
    tui_imprimir_titulo("GUARDAR USUARIOS");

    gu_resultado r = gu_guardar(GU_FICHERO_DEFECTO);
    if (r == GU_OK)
        tui_mensaje_exito("Usuarios guardados en " GU_FICHERO_DEFECTO);
    else
        tui_mensaje_error(gu_strerror(r));

    tui_pausar();
}

/* --- Recuperar usuarios desde fichero local --- */
static void pantalla_cargar(void)
{
    tui_limpiar_pantalla();
    tui_imprimir_titulo("CARGAR USUARIOS");

    gu_resultado r = gu_cargar(GU_FICHERO_DEFECTO);
    if (r == GU_OK) {
        char msg[64];
        snprintf(msg, sizeof(msg), "Cargados %d usuarios.", gu_num_usuarios());
        tui_mensaje_exito(msg);
    } else {
        tui_mensaje_error(gu_strerror(r));
    }

    tui_pausar();
}

void gu_ejecutar_menu(void)
{
    const char *opciones[] = {
        "Registrar nuevo usuario",
        "Iniciar sesion (login)",
        "Cerrar sesion (logout)",
        "Ver mi informacion",
        "Guardar usuarios en fichero",
        "Cargar usuarios de fichero"
    };
    const int N = 6;

    int salir = 0;
    while (!salir) {
        /* incluir_volver = 1 -> añade "0. Volver" para retroceder */
        int op = tui_mostrar_menu("GESTION DE USUARIOS", opciones, N, 1);

        switch (op) {
            case 1: pantalla_registrar(); break;
            case 2: pantalla_login();     break;
            case 3: pantalla_logout();    break;
            case 4: pantalla_info();      break;
            case 5: pantalla_guardar();   break;
            case 6: pantalla_cargar();    break;
            case 0: salir = 1;            break;   /* Volver al menú principal */
        }
    }
}