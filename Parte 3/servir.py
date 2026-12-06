#!/usr/bin/env python3
# ============================================================
#  servir.py  -  sustituto de socat en Python puro (sin admin)
#
#  Expone un binario en un puerto TCP: por cada conexion lanza
#  una copia del binario con stdin/stdout/stderr conectados al
#  socket. Equivale a:
#      socat TCP-LISTEN:<puerto>,reuseaddr,fork EXEC:./<binario>
#
#  Uso:
#      python3 servir.py <puerto> ./smtp1.32.bin
#
#  En otra terminal:
#      python3 exploit2.py 127.0.0.1 <puerto>
#
#  Corta con Ctrl+C.
# ============================================================

import os
import signal
import socket
import sys


def main():
    if len(sys.argv) != 3:
        sys.exit("Uso: python3 servir.py <puerto> <ruta_binario>")

    puerto = int(sys.argv[1])
    binario = os.path.abspath(sys.argv[2])
    if not os.path.isfile(binario):
        sys.exit("No existe el binario: " + binario)

    # Evita dejar procesos zombie al terminar los hijos.
    signal.signal(signal.SIGCHLD, signal.SIG_IGN)

    srv = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    srv.bind(("0.0.0.0", puerto))
    srv.listen(16)
    print("[*] Sirviendo %s en 0.0.0.0:%d  (Ctrl+C para salir)"
          % (binario, puerto))

    try:
        while True:
            conn, origen = srv.accept()
            print("[*] Conexion de %s:%d" % origen)
            pid = os.fork()
            if pid == 0:
                # Hijo: el socket pasa a ser stdin/stdout/stderr y
                # reemplazamos el proceso por el binario objetivo.
                srv.close()
                os.dup2(conn.fileno(), 0)
                os.dup2(conn.fileno(), 1)
                os.dup2(conn.fileno(), 2)
                conn.close()
                os.execv(binario, [binario])
                os._exit(1)   # solo si execv falla
            # Padre: cierra su copia del socket y sigue aceptando.
            conn.close()
    except KeyboardInterrupt:
        print("\n[*] Fin.")
    finally:
        srv.close()


if __name__ == "__main__":
    main()
