# ============================================================
#  Makefile de Buck Bank
#
#  make        -> binario normal (para desarrollar/probar)
#  make vuln   -> binario VULNERABLE (fase de explotacion)
#  make clean  -> borra binario y ficheros generados
# ============================================================

# Compilador
CC = gcc

# Flags base de compilacion
#   -m64   -> 64 bits (el binario del servicio proporcionado es de 32)
#   -Wall  -> todos los warnings
#   -g     -> informacion de depuracion (gdb)
CFLAGS = -m64 -Wall -g

# Flags extra para hacer el binario explotable (buffer overflow)
#   -fno-stack-protector -> quita el canario de pila
#   -z execstack         -> pila ejecutable
#   -no-pie              -> direcciones fijas (facilita saltar a win())
EXPLOIT_FLAGS = -fno-stack-protector -z execstack -no-pie

# Nombre del binario final
TARGET = buck_bank

# Ficheros fuente (un modulo = un .c)
SRC = buck_bank_main.c \
      interfaz_TUI.c \
      gestor_usuarios.c \
      gestor_datos.c \
      gestor_ficheros.c \
      cajero.c \
      procesamiento.c \
      vulnerable.c

# ---- Objetivo por defecto: binario normal ----
all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC)

# ---- Binario vulnerable para la fase de explotacion ----
vuln: $(SRC)
	$(CC) $(CFLAGS) $(EXPLOIT_FLAGS) -o $(TARGET) $(SRC)

# ---- Limpieza ----
clean:
	rm -f $(TARGET) usuarios.dat cuentas.dat informe.txt *.bak

.PHONY: all vuln clean
