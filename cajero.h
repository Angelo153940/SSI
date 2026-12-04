#ifndef CAJERO_H
#define CAJERO_H

/* ============================================================
 *  cajero.h
 *  Cajero automático de Buck Bank: ingresar, retirar y transeferir dinero
 *  entre cuentas, con arte ASCII y animación de billete.
 *
 *  Nota: la animación usa usleep() (POSIX), así que este módulo
 *  está pensado para compilarse en Linux (la máquina objetivo).
 * ============================================================ */

void cajero_ejecutar_menu(void);

#endif /* CAJERO_H */
