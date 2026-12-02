#ifndef VULNERABLE_H
#define VULNERABLE_H

/* ============================================================
 *  vulnerable.h
 *  VULNERABILIDAD INTRODUCIDA DELIBERADAMENTE (practica SSI).
 *
 *  - win(): lee ./flag.txt y lo muestra. NO se invoca desde
 *    ninguna parte del flujo normal del programa; solo existe
 *    en el binario para ser alcanzada mediante el overflow.
 *  - leer_sin_limite(): lectura SIN control de tamaño (como
 *    gets()). Se usa en una funcionalidad real de la aplicacion
 *    (el "concepto" de una transferencia del cajero), de modo
 *    que la vulnerabilidad no es una pieza aparte sino parte de
 *    una funcion con utilidad real.
 * ============================================================ */

/* Funcion objetivo del exploit (no se llama en el flujo normal). */
void win(void);

/* Lectura vulnerable: copia stdin en 'destino' hasta '\n'/EOF sin
 * comprobar nunca el tamaño del buffer. AQUI ESTA EL OVERFLOW. */
void leer_sin_limite(char *destino);

#endif /* VULNERABLE_H */
