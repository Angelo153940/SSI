#ifndef GESTOR_FICHEROS_H
#define GESTOR_FICHEROS_H

/* ============================================================
 *  gestor_ficheros.h
 *  Módulo coordinador de la persistencia de Buck Bank.
 *
 *  No guarda datos propios: orquesta la E/S de los demás
 *  módulos (usuarios, cuentas) y centraliza:
 *    - Almacenamiento de información en ficheros locales
 *    - Lectura de datos al iniciar la aplicación
 *    - Escritura y actualización de la información
 *    - Persistencia entre diferentes ejecuciones
 *    - Gestión de errores de lectura y escritura
 * ============================================================ */

/* ---------- Códigos de retorno ---------- */
typedef enum {
    GF_OK = 0,           /* todo correcto                              */
    GF_ERR_LECTURA,      /* fallo al leer algún fichero                */
    GF_ERR_ESCRITURA,    /* fallo al escribir algún fichero            */
    GF_ERR_PARCIAL       /* parte de la operación falló (ver detalle)  */
} gf_resultado;

/* ============================================================
 *  Operaciones globales de persistencia
 * ============================================================ */

/*
 * Lee TODOS los datos de la aplicación desde sus ficheros.
 * Pensada para llamarse una vez al iniciar la aplicación.
 * Un fichero inexistente NO es error (se arranca con base vacía);
 * sí lo es un fallo real de lectura (permisos, fichero corrupto...).
 */
gf_resultado gf_cargar_todo(void);

/*
 * Escribe/actualiza TODOS los datos en sus ficheros.
 * Pensada para llamarse al salir o desde el menú de ficheros.
 */
gf_resultado gf_guardar_todo(void);

/* ============================================================
 *  Utilidades sobre ficheros
 * ============================================================ */

/* Devuelve 1 si el fichero existe y es accesible, 0 si no. */
int gf_fichero_existe(const char *ruta);

/* Tamaño del fichero en bytes, o -1 si no existe/no se puede leer. */
long gf_tamano_fichero(const char *ruta);

/*
 * Copia 'origen' en 'destino' (copia de seguridad).
 * Gestiona errores de lectura y escritura.
 */
gf_resultado gf_copiar_fichero(const char *origen, const char *destino);

/* Texto descriptivo de un código gf_resultado. */
const char *gf_strerror(gf_resultado codigo);

/* ============================================================
 *  Interfaz interactiva (submenú)
 * ============================================================ */

void gf_ejecutar_menu(void);

#endif /* GESTOR_FICHEROS_H */
