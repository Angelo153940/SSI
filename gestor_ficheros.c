/* ============================================================
 *  gestor_ficheros.c
 *  Implementación del módulo coordinador de persistencia.
 * ============================================================ */

#include <stdio.h>
#include "gestor_ficheros.h"
#include "gestor_usuarios.h"
#include "gestor_datos.h"
#include "interfaz_TUI.h"

/* ============================================================
 *  Operaciones globales de persistencia
 * ============================================================ */

gf_resultado gf_cargar_todo(void)
{
    gu_resultado ru = gu_cargar(GU_FICHERO_USUARIOS);
    gd_resultado rd = gd_cargar(GD_FICHERO_CUENTAS);

    int fallo_u = (ru != GU_OK);
    int fallo_d = (rd != GD_OK);

    if (fallo_u && fallo_d) return GF_ERR_LECTURA;
    if (fallo_u || fallo_d) return GF_ERR_PARCIAL;
    return GF_OK;
}

gf_resultado gf_guardar_todo(void)
{
    gu_resultado ru = gu_guardar(GU_FICHERO_USUARIOS);
    gd_resultado rd = gd_guardar(GD_FICHERO_CUENTAS);

    int fallo_u = (ru != GU_OK);
    int fallo_d = (rd != GD_OK);

    if (fallo_u && fallo_d) return GF_ERR_ESCRITURA;
    if (fallo_u || fallo_d) return GF_ERR_PARCIAL;
    return GF_OK;
}

/* ============================================================
 *  Utilidades sobre ficheros
 * ============================================================ */

int gf_fichero_existe(const char *ruta)
{
    if (ruta == NULL) return 0;
    FILE *f = fopen(ruta, "r");
    if (f == NULL) return 0;
    fclose(f);
    return 1;
}

long gf_tamano_fichero(const char *ruta)
{
    if (ruta == NULL) return -1;

    FILE *f = fopen(ruta, "rb");
    if (f == NULL) return -1;

    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return -1; } // Recorre el fichero hasta el final
    long tam = ftell(f); // ftell devuelve la posición actual del cursor, en este caso está en el final (devuelve el tamaño)
    fclose(f);
    return tam;
}

gf_resultado gf_copiar_fichero(const char *origen, const char *destino)
{
    if (origen == NULL || destino == NULL)
        return GF_ERR_LECTURA;

    FILE *fo = fopen(origen, "rb");
    if (fo == NULL)
        return GF_ERR_LECTURA;      /* no hay nada que copiar */

    FILE *fd = fopen(destino, "wb");
    if (fd == NULL) {
        fclose(fo);
        return GF_ERR_ESCRITURA;
    }

    char buffer[1024];
    size_t n;
    gf_resultado res = GF_OK;

    /* Copia por bloques, controlando errores en ambos extremos. */
    while ((n = fread(buffer, 1, sizeof(buffer), fo)) > 0) {
        if (fwrite(buffer, 1, n, fd) != n) {
            res = GF_ERR_ESCRITURA;
            break;
        }
    }

    if (ferror(fo)) res = GF_ERR_LECTURA;
    fclose(fo);
    if (fclose(fd) != 0 && res == GF_OK) res = GF_ERR_ESCRITURA;

    return res;
}

gf_resultado gf_recuperacion_backup(void)
{
    gf_resultado r1 = gf_copiar_fichero(GU_FICHERO_USUARIOS ".bak", GU_FICHERO_USUARIOS);
    gf_resultado r2 = gf_copiar_fichero(GD_FICHERO_CUENTAS ".bak", GD_FICHERO_CUENTAS);

    if (r1 != GF_OK && r2 != GF_OK) {
        /* Ninguna copia de seguridad disponible: no se recarga nada. */
        return GF_ERR_LECTURA;
    }

    /* Al menos un fichero se restauró: recargamos en memoria
     * para reflejar los datos recién restaurados. */
    gf_cargar_todo();

    return (r1 == GF_OK && r2 == GF_OK) ? GF_OK : GF_ERR_PARCIAL;
}

const char *gf_strerror(gf_resultado codigo)
{
    switch (codigo) {
        case GF_OK:            return "Operacion correcta";
        case GF_ERR_LECTURA:   return "Error de lectura de ficheros";
        case GF_ERR_ESCRITURA: return "Error de escritura de ficheros";
        case GF_ERR_PARCIAL:   return "Operacion parcial: algún fichero fallo";
        default:               return "Error desconocido";
    }
}

/* ============================================================
 *  Interfaz interactiva (submenú)
 * ============================================================ */

/* Muestra una línea de estado de un fichero concreto. */
static void linea_estado(const char *etiqueta, const char *ruta, int registros)
{
    long tam = gf_tamano_fichero(ruta);
    printf("  %-12s | %-14s | ", etiqueta, ruta);
    if (gf_fichero_existe(ruta))
        printf("existe (%ld bytes)", tam);
    else
        printf("no existe aun");
    printf(" | %d en memoria\n", registros);
}

static void pantalla_guardar(void)
{
    limpiar_pantalla();
    imprimir_titulo("GUARDAR TODOS LOS DATOS");

    gf_resultado r = gf_guardar_todo();
    if (r == GF_OK)
        mensaje_exito("Todos los datos se han guardado correctamente.");
    else
        mensaje_error(gf_strerror(r));

    pausar();
}

static void pantalla_cargar(void)
{
    limpiar_pantalla();
    imprimir_titulo("RECARGAR DATOS DESDE FICHERO");

    gf_resultado r = gf_cargar_todo();
    if (r == GF_OK) {
        char msg[80];
        snprintf(msg, sizeof(msg), "Datos recargados: %d usuarios, %d cuentas.", gu_num_usuarios(), gd_num_registros());
        mensaje_exito(msg);
    } else {
        mensaje_error(gf_strerror(r));
    }

    pausar();
}

static void pantalla_estado(void)
{
    limpiar_pantalla();
    imprimir_titulo("ESTADO DE LOS FICHEROS");

    printf("  %-12s | %-14s | %-22s | %s\n", "DATOS", "FICHERO", "ESTADO", "REGISTROS");
    imprimir_linea('-', 66);

    linea_estado("Usuarios", GU_FICHERO_USUARIOS, gu_num_usuarios());
    linea_estado("Cuentas",  GD_FICHERO_CUENTAS, gd_num_registros());

    pausar();
}

static void pantalla_backup(void)
{
    limpiar_pantalla();
    imprimir_titulo("COPIA DE SEGURIDAD");

    int existe_usuarios = gf_fichero_existe(GU_FICHERO_USUARIOS);
    int existe_cuentas   = gf_fichero_existe(GD_FICHERO_CUENTAS);

    /* Si ninguno de los dos ficheros existe, no hay nada que respaldar:
     * abortamos sin tocar backups anteriores. */
    if (!existe_usuarios && !existe_cuentas) {
        mensaje_error("No existe ningun fichero de datos: no hay nada que respaldar.");
        mensaje_error("Los backups anteriores (si los hay) no se han modificado.");
        pausar();
        return;
    }

    /* Antes de copiar, nos aseguramos de que lo que hay en disco
     * está actualizado con lo que hay en memoria. */
    gf_guardar_todo();

    /* Usuarios: solo copiamos si el fichero origen existe de verdad. */
    if (existe_usuarios) {
        gf_resultado r1 = gf_copiar_fichero(GU_FICHERO_USUARIOS, GU_FICHERO_USUARIOS ".bak");
        if (r1 == GF_OK)
            mensaje_exito("Copia de usuarios -> " GU_FICHERO_USUARIOS ".bak");
        else
            mensaje_error("Usuarios: fallo al copiar (el backup anterior no se ha tocado).");
    } else {
        mensaje_error("Usuarios: el fichero " GU_FICHERO_USUARIOS " no existe. Backup anterior conservado.");
    }

    /* Cuentas: misma lógica, independiente de usuarios. */
    if (existe_cuentas) {
        gf_resultado r2 = gf_copiar_fichero(GD_FICHERO_CUENTAS, GD_FICHERO_CUENTAS ".bak");
        if (r2 == GF_OK)
            mensaje_exito("Copia de cuentas  -> " GD_FICHERO_CUENTAS ".bak");
        else
            mensaje_error("Cuentas: fallo al copiar (el backup anterior no se ha tocado).");
    } else {
        mensaje_error("Cuentas: el fichero " GD_FICHERO_CUENTAS " no existe. Backup anterior conservado.");
    }

    pausar();
}

static void pantalla_restaurar(void)
{
    limpiar_pantalla();
    imprimir_titulo("RESTAURAR CON COPIAS DE SEGURIDAD");

    mensaje_info("Se sobrescribiran los datos actuales con la ultima copia .bak");

    gf_resultado r = gf_recuperacion_backup();

    switch (r) {
        case GF_OK:
            mensaje_exito("Usuarios y cuentas restaurados correctamente desde el backup.");
            break;
        case GF_ERR_PARCIAL:
            mensaje_error("Solo se pudo restaurar uno de los dos ficheros (revisa si existen los .bak).");
            break;
        case GF_ERR_LECTURA:
            mensaje_error("No se encontraron copias de seguridad (.bak) para restaurar.");
            break;
        default:
            mensaje_error("Error desconocido al restaurar el backup.");
            break;
    }

    pausar();
}

void gf_ejecutar_menu(void)
{
    const char *opciones[] = {
        "Guardar todos los datos ahora",
        "Recargar datos desde fichero",
        "Ver estado de los ficheros",
        "Crear copias de seguridad (.bak)",
        "Restaurar ficheros con copias de seguridad (.bak)"
    };
    const int N = 5;

    int salir = 0;
    while (!salir) {
        int op = mostrar_menu("GESTION DE FICHEROS", opciones, N, 1);
        switch (op) {
            case 1: pantalla_guardar(); break;
            case 2: pantalla_cargar();  break;
            case 3: pantalla_estado();  break;
            case 4: pantalla_backup();  break;
            case 5: pantalla_restaurar(); break;
            case 0: salir = 1;          break;
        }
    }
}
