/* ============================================================
 *  gestor_datos.c
 *  Implementación del módulo de gestión de datos (cuentas).
 * ============================================================ */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include "gestor_datos.h"
#include "interfaz_TUI.h"

/* ---------- Estado interno (encapsulado) ---------- */
static Cuenta registros[GD_MAX_REGISTROS];
static int    num_registros = 0;

/* ============================================================
 *  Utilidades internas
 * ============================================================ */

static int cadena_valida(const char *s, size_t max)
{
    if (s == NULL) return 0;
    size_t len = strlen(s);
    return (len > 0 && len < max);
}

/* Índice del registro con ese número, o -1 si no existe. */
static int indice_por_numero(const char *numero)
{
    if (numero == NULL) return -1;
    for (int i = 0; i < num_registros; i++)
        if (strcmp(registros[i].numero, numero) == 0)
            return i;
    return -1;
}

/*
 * Validación central de los datos de una cuenta.
 *   - numero: no vacío y dentro de longitud
 *   - titular: no vacío y dentro de longitud
 *   - tipo: solo GD_CORRIENTE o GD_AHORRO
 *   - saldo: no negativo
 * Devuelve 1 si es válido, 0 si no.
 */
static int validar_datos(const char *numero, const char *titular,
                         gd_tipo_cuenta tipo, double saldo)
{
    if (!cadena_valida(numero, GD_MAX_NUMERO))   return 0;
    if (!cadena_valida(titular, GD_MAX_TITULAR)) return 0;
    if (tipo != GD_CORRIENTE && tipo != GD_AHORRO) return 0;
    if (saldo < 0.0) return 0;
    return 1;
}

/* ============================================================
 *  Persistencia
 * ============================================================ */

gd_resultado gd_cargar(const char *ruta)
{
    if (ruta == NULL) return GD_ERR_PARAM;

    FILE *f = fopen(ruta, "r");
    if (f == NULL) {
        if (errno == ENOENT) {   /* no existe aún -> base vacía */
            num_registros = 0;
            return GD_OK;
        }
        return GD_ERR_FICHERO;   /* otro fallo: error de lectura */
    }

    num_registros = 0;
    char linea[256];

    /* Formato:  numero;titular;tipo;saldo  (tipo como entero 0/1) */
    while (num_registros < GD_MAX_REGISTROS &&
           fgets(linea, sizeof(linea), f) != NULL) {

        Cuenta c;
        int tipo_int = 0;
        int leidos = sscanf(linea, "%15[^;];%63[^;];%d;%lf",
                            c.numero, c.titular, &tipo_int, &c.saldo);

        if (leidos == 4) {
            c.tipo = (tipo_int == GD_AHORRO) ? GD_AHORRO : GD_CORRIENTE;
            /* Solo cargamos registros que superen la validación. */
            if (validar_datos(c.numero, c.titular, c.tipo, c.saldo)) {
                registros[num_registros] = c;
                num_registros++;
            }
        }
    }

    fclose(f);
    return GD_OK;
}

gd_resultado gd_guardar(const char *ruta)
{
    if (ruta == NULL) return GD_ERR_PARAM;

    FILE *f = fopen(ruta, "w");
    if (f == NULL) return GD_ERR_FICHERO;

    int error = 0;
    for (int i = 0; i < num_registros; i++) {
        if (fprintf(f, "%s;%s;%d;%.2f\n",
                    registros[i].numero,
                    registros[i].titular,
                    (int) registros[i].tipo,
                    registros[i].saldo) < 0) {
            error = 1;
            break;
        }
    }

    if (ferror(f)) error = 1;
    if (fclose(f) != 0) error = 1;

    return error ? GD_ERR_FICHERO : GD_OK;
}

/* ============================================================
 *  CRUD
 * ============================================================ */

gd_resultado gd_crear(const char *numero, const char *titular,
                      gd_tipo_cuenta tipo, double saldo)
{
    if (!validar_datos(numero, titular, tipo, saldo))
        return GD_ERR_VALIDACION;

    if (indice_por_numero(numero) != -1)
        return GD_ERR_DUPLICADO;

    if (num_registros >= GD_MAX_REGISTROS)
        return GD_ERR_LLENO;

    Cuenta *c = &registros[num_registros];
    strncpy(c->numero, numero, GD_MAX_NUMERO - 1);
    c->numero[GD_MAX_NUMERO - 1] = '\0';
    strncpy(c->titular, titular, GD_MAX_TITULAR - 1);
    c->titular[GD_MAX_TITULAR - 1] = '\0';
    c->tipo = tipo;
    c->saldo = saldo;

    num_registros++;
    return GD_OK;
}

gd_resultado gd_modificar(const char *numero, const char *nuevo_titular,
                          gd_tipo_cuenta nuevo_tipo, double nuevo_saldo)
{
    int idx = indice_por_numero(numero);
    if (idx == -1)
        return GD_ERR_NO_EXISTE;

    /* El número no cambia; validamos el resto con el número existente. */
    if (!validar_datos(numero, nuevo_titular, nuevo_tipo, nuevo_saldo))
        return GD_ERR_VALIDACION;

    strncpy(registros[idx].titular, nuevo_titular, GD_MAX_TITULAR - 1);
    registros[idx].titular[GD_MAX_TITULAR - 1] = '\0';
    registros[idx].tipo = nuevo_tipo;
    registros[idx].saldo = nuevo_saldo;

    return GD_OK;
}

gd_resultado gd_eliminar(const char *numero)
{
    int idx = indice_por_numero(numero);
    if (idx == -1)
        return GD_ERR_NO_EXISTE;

    /* Desplazamos los posteriores una posición hacia la izquierda. */
    for (int i = idx; i < num_registros - 1; i++)
        registros[i] = registros[i + 1];

    num_registros--;
    return GD_OK;
}

gd_resultado gd_ingresar(const char *numero, double importe)
{
    int idx = indice_por_numero(numero);
    if (idx == -1)         return GD_ERR_NO_EXISTE;
    if (importe <= 0.0)    return GD_ERR_IMPORTE;

    registros[idx].saldo += importe;
    return GD_OK;
}

gd_resultado gd_retirar(const char *numero, double importe)
{
    int idx = indice_por_numero(numero);
    if (idx == -1)                        return GD_ERR_NO_EXISTE;
    if (importe <= 0.0)                   return GD_ERR_IMPORTE;
    if (importe > registros[idx].saldo)   return GD_ERR_SALDO;

    registros[idx].saldo -= importe;
    return GD_OK;
}

gd_resultado gd_transferir(const char *origen, const char *destino, double importe)
{
    int io = indice_por_numero(origen);
    int id = indice_por_numero(destino);

    /* Validamos TODO antes de mover un solo euro (operación atómica). */
    if (io == -1 || id == -1)             return GD_ERR_NO_EXISTE;
    if (io == id)                         return GD_ERR_MISMA_CUENTA;
    if (importe <= 0.0)                   return GD_ERR_IMPORTE;
    if (importe > registros[io].saldo)    return GD_ERR_SALDO;

    registros[io].saldo -= importe;
    registros[id].saldo += importe;
    return GD_OK;
}

/* ============================================================
 *  Consulta y acceso
 * ============================================================ */

int gd_num_registros(void)
{
    return num_registros;
}

const Cuenta *gd_obtener(int indice)
{
    if (indice < 0 || indice >= num_registros)
        return NULL;
    return &registros[indice];
}

const Cuenta *gd_buscar_por_numero(const char *numero)
{
    int idx = indice_por_numero(numero);
    return (idx == -1) ? NULL : &registros[idx];
}

/* ============================================================
 *  Utilidades públicas
 * ============================================================ */

const char *gd_tipo_cadena(gd_tipo_cuenta tipo)
{
    switch (tipo) {
        case GD_CORRIENTE: return "Corriente";
        case GD_AHORRO:    return "Ahorro";
        default:           return "Desconocido";
    }
}

const char *gd_strerror(gd_resultado codigo)
{
    switch (codigo) {
        case GD_OK:            return "Operacion correcta";
        case GD_ERR_PARAM:     return "Parametro invalido";
        case GD_ERR_DUPLICADO: return "Ya existe una cuenta con ese numero";
        case GD_ERR_LLENO:     return "No caben mas registros";
        case GD_ERR_NO_EXISTE: return "No existe una cuenta con ese numero";
        case GD_ERR_FICHERO:   return "Error de fichero";
        case GD_ERR_VALIDACION:return "Datos invalidos (revise los campos)";
        case GD_ERR_IMPORTE:   return "El importe debe ser mayor que cero";
        case GD_ERR_SALDO:     return "Fondos insuficientes";
        case GD_ERR_MISMA_CUENTA: return "Origen y destino no pueden ser la misma cuenta";
        default:               return "Error desconocido";
    }
}

/* ============================================================
 *  Interfaz interactiva (submenú)
 * ============================================================ */

/* Compara dos cadenas ignorando mayúsculas/minúsculas; 1 si 'sub'
 * aparece dentro de 'texto'. Para la búsqueda parcial por titular. */
static int contiene_ci(const char *texto, const char *sub)
{
    size_t lt = strlen(texto), ls = strlen(sub);
    if (ls == 0) return 1;
    if (ls > lt) return 0;
    for (size_t i = 0; i + ls <= lt; i++) {
        size_t j = 0;
        while (j < ls &&
               tolower((unsigned char) texto[i + j]) ==
               tolower((unsigned char) sub[j]))
            j++;
        if (j == ls) return 1;
    }
    return 0;
}

/* Lee un double por teclado. Devuelve 1 si es un número válido. */
static int leer_double(const char *prompt, double *out)
{
    char buf[32];
    tui_leer_cadena(prompt, buf, sizeof(buf));
    char *fin = NULL;
    double v = strtod(buf, &fin);
    /* Válido si se consumió algo y no quedan caracteres no numéricos. */
    if (fin == buf) return 0;
    while (*fin == ' ' || *fin == '\n' || *fin == '\t') fin++;
    if (*fin != '\0') return 0;
    *out = v;
    return 1;
}

/* Lee el tipo de cuenta (1 = Corriente, 2 = Ahorro). */
static gd_tipo_cuenta leer_tipo(void)
{
    printf("Tipo (1=Corriente, 2=Ahorro): ");
    int t = tui_leer_opcion(1, 2);
    return (t == 2) ? GD_AHORRO : GD_CORRIENTE;
}

/* Imprime una cuenta en una línea de tabla. */
static void imprimir_fila(const Cuenta *c)
{
    printf("  %-14s | %-20s | %-10s | %12.2f\n",
           c->numero, c->titular, gd_tipo_cadena(c->tipo), c->saldo);
}

static void imprimir_cabecera(void)
{
    printf("  %-14s | %-20s | %-10s | %12s\n",
           "NUMERO", "TITULAR", "TIPO", "SALDO (EUR)");
    tui_imprimir_linea('-', 66);
}

/* --- Creación de nuevos registros --- */
static void pantalla_crear(void)
{
    char numero[GD_MAX_NUMERO];
    char titular[GD_MAX_TITULAR];
    double saldo;

    tui_limpiar_pantalla();
    tui_imprimir_titulo("CREAR CUENTA");
    tui_mensaje_info("Deje el numero vacio para cancelar.");

    tui_leer_cadena("Numero de cuenta : ", numero, sizeof(numero));
    if (numero[0] == '\0') { tui_mensaje_info("Operacion cancelada."); tui_pausar(); return; }

    tui_leer_cadena("Titular          : ", titular, sizeof(titular));
    gd_tipo_cuenta tipo = leer_tipo();

    if (!leer_double("Saldo inicial    : ", &saldo)) {
        tui_mensaje_error("El saldo debe ser un numero. Operacion cancelada.");
        tui_pausar();
        return;
    }

    gd_resultado r = gd_crear(numero, titular, tipo, saldo);
    if (r == GD_OK)
        tui_mensaje_exito("Cuenta creada correctamente.");
    else
        tui_mensaje_error(gd_strerror(r));   /* duplicado o validacion */

    tui_pausar();
}

/* --- Consulta y listado de todos los registros --- */
static void pantalla_listar(void)
{
    tui_limpiar_pantalla();
    tui_imprimir_titulo("LISTADO DE CUENTAS");

    int n = gd_num_registros();
    if (n == 0) {
        tui_mensaje_info("No hay ninguna cuenta registrada.");
    } else {
        imprimir_cabecera();
        for (int i = 0; i < n; i++)
            imprimir_fila(gd_obtener(i));
        printf("\n  Total: %d cuenta(s).\n", n);
    }

    tui_pausar();
}

/* --- Búsqueda por distintos criterios --- */
static void pantalla_buscar(void)
{
    const char *opciones[] = {
        "Por numero de cuenta (exacto)",
        "Por titular (coincidencia parcial)",
        "Por tipo de cuenta"
    };

    int salir = 0;
    while (!salir) {
        int op = tui_mostrar_menu("BUSCAR CUENTAS", opciones, 3, 1);
        if (op == 0) { salir = 1; break; }

        tui_limpiar_pantalla();
        int encontrados = 0;

        if (op == 1) {
            char numero[GD_MAX_NUMERO];
            tui_imprimir_titulo("BUSCAR POR NUMERO");
            tui_leer_cadena("Numero: ", numero, sizeof(numero));
            const Cuenta *c = gd_buscar_por_numero(numero);
            if (c) { imprimir_cabecera(); imprimir_fila(c); encontrados = 1; }

        } else if (op == 2) {
            char criterio[GD_MAX_TITULAR];
            tui_imprimir_titulo("BUSCAR POR TITULAR");
            tui_leer_cadena("Titular contiene: ", criterio, sizeof(criterio));
            imprimir_cabecera();
            for (int i = 0; i < gd_num_registros(); i++) {
                const Cuenta *c = gd_obtener(i);
                if (contiene_ci(c->titular, criterio)) {
                    imprimir_fila(c);
                    encontrados++;
                }
            }

        } else if (op == 3) {
            tui_imprimir_titulo("BUSCAR POR TIPO");
            gd_tipo_cuenta tipo = leer_tipo();
            imprimir_cabecera();
            for (int i = 0; i < gd_num_registros(); i++) {
                const Cuenta *c = gd_obtener(i);
                if (c->tipo == tipo) {
                    imprimir_fila(c);
                    encontrados++;
                }
            }
        }

        if (encontrados == 0)
            tui_mensaje_info("Sin resultados.");
        else
            printf("\n  %d resultado(s).\n", encontrados);

        tui_pausar();
    }
}

/* --- Modificación de registros existentes --- */
static void pantalla_modificar(void)
{
    char numero[GD_MAX_NUMERO];
    char titular[GD_MAX_TITULAR];
    double saldo;

    tui_limpiar_pantalla();
    tui_imprimir_titulo("MODIFICAR CUENTA");
    tui_mensaje_info("Deje el numero vacio para cancelar.");

    tui_leer_cadena("Numero de la cuenta a modificar: ", numero, sizeof(numero));
    if (numero[0] == '\0') { tui_mensaje_info("Operacion cancelada."); tui_pausar(); return; }

    const Cuenta *actual = gd_buscar_por_numero(numero);
    if (actual == NULL) {
        tui_mensaje_error(gd_strerror(GD_ERR_NO_EXISTE));
        tui_pausar();
        return;
    }

    printf("\n  Datos actuales:\n");
    imprimir_cabecera();
    imprimir_fila(actual);
    printf("\n  Introduzca los nuevos datos:\n");

    tui_leer_cadena("Nuevo titular : ", titular, sizeof(titular));
    gd_tipo_cuenta tipo = leer_tipo();
    if (!leer_double("Nuevo saldo   : ", &saldo)) {
        tui_mensaje_error("El saldo debe ser un numero. Operacion cancelada.");
        tui_pausar();
        return;
    }

    gd_resultado r = gd_modificar(numero, titular, tipo, saldo);
    if (r == GD_OK)
        tui_mensaje_exito("Cuenta modificada correctamente.");
    else
        tui_mensaje_error(gd_strerror(r));

    tui_pausar();
}

/* --- Eliminación de registros --- */
static void pantalla_eliminar(void)
{
    char numero[GD_MAX_NUMERO];
    char confirm[8];

    tui_limpiar_pantalla();
    tui_imprimir_titulo("ELIMINAR CUENTA");
    tui_mensaje_info("Deje el numero vacio para cancelar.");

    tui_leer_cadena("Numero de la cuenta a eliminar: ", numero, sizeof(numero));
    if (numero[0] == '\0') { tui_mensaje_info("Operacion cancelada."); tui_pausar(); return; }

    const Cuenta *c = gd_buscar_por_numero(numero);
    if (c == NULL) {
        tui_mensaje_error(gd_strerror(GD_ERR_NO_EXISTE));
        tui_pausar();
        return;
    }

    imprimir_cabecera();
    imprimir_fila(c);
    tui_leer_cadena("\nConfirmar eliminacion? (s/n): ", confirm, sizeof(confirm));

    if (confirm[0] == 's' || confirm[0] == 'S') {
        gd_resultado r = gd_eliminar(numero);
        if (r == GD_OK) tui_mensaje_exito("Cuenta eliminada.");
        else            tui_mensaje_error(gd_strerror(r));
    } else {
        tui_mensaje_info("Eliminacion cancelada.");
    }

    tui_pausar();
}

void gd_ejecutar_menu(void)
{
    const char *opciones[] = {
        "Crear nueva cuenta",
        "Consultar / listar cuentas",
        "Buscar cuentas",
        "Modificar cuenta",
        "Eliminar cuenta"
    };
    const int N = 5;

    int salir = 0;
    while (!salir) {
        int op = tui_mostrar_menu("GESTION DE DATOS (CUENTAS)", opciones, N, 1);
        switch (op) {
            case 1: pantalla_crear();     break;
            case 2: pantalla_listar();    break;
            case 3: pantalla_buscar();    break;
            case 4: pantalla_modificar(); break;
            case 5: pantalla_eliminar();  break;
            case 0: salir = 1;            break;
        }
    }
}
