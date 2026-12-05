/* ============================================================
 *  vulnerable.c
 *  Vulnerabilidad introducida deliberadamente + funcion win().
 *
 *  El buffer overflow ya NO vive en una funcionalidad "aparte":
 *  la lectura vulnerable (leer_sin_limite) se usa desde el campo
 *  "concepto" de la transferencia del cajero (cajero.c), que es
 *  una funcionalidad con utilidad real dentro de la aplicacion.
 * ============================================================ */

#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include "vulnerable.h"

/* ------------------------------------------------------------
 *  win()
 *  Objetivo del exploit. Lee ./flag.txt y lo escribe por salida
 *  estandar. Usa llamadas al sistema (open/read/write) en vez de
 *  printf para no depender de la alineacion de pila de glibc, lo
 *  que hace el ret2win mas fiable.
 *
 *  IMPORTANTE: esta funcion NO se llama desde ninguna parte del
 *  programa. Solo esta compilada dentro del binario.
 * ------------------------------------------------------------ */
void win(void)
{
    char buffer[256];

    int fd = open("./flag.txt", O_RDONLY);
    if (fd < 0) {
        const char *m = "[win] No se pudo abrir ./flag.txt\n";
        write(1, m, strlen(m));
        _exit(1);
    }

    ssize_t n = read(fd, buffer, sizeof(buffer));
    if (n > 0)
        write(1, buffer, (size_t) n);

    close(fd);
    _exit(0);
}

/* ------------------------------------------------------------
 *  leer_sin_limite()
 *  Lectura SIN control de tamaño (equivalente a gets()): copia
 *  caracteres en 'destino' hasta el salto de linea, sin comprobar
 *  nunca cuanto espacio hay. AQUI ESTA EL BUFFER OVERFLOW.
 * ------------------------------------------------------------ */
void leer_sin_limite(char *destino)
{
    int c;
    char *p = destino;
    while ((c = getchar()) != '\n' && c != EOF)
        *p++ = (char) c;      /* se escribe mas alla del buffer */
    *p = '\0';
}
