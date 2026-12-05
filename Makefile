# Compilacao do ArtLys em C
#   make        -> gera o executavel ./artilys
#   make run    -> compila e executa
#   make test   -> compila e roda os testes automaticos
#   make clean  -> apaga os arquivos gerados

CC      ?= gcc
CFLAGS  = -std=c99 -Wall -Wextra -pedantic -Iinclude -g

# Modulos sem main() e sem interacao com o teclado (usados tambem pelos testes)
MODULOS = src/cadastro.c src/fila.c src/validacao.c src/ordenacao.c \
          src/servico.c src/arquivo.c

all: artilys

artilys: $(MODULOS) src/interface.c src/main.c include/*.h
	$(CC) $(CFLAGS) -o $@ $(MODULOS) src/interface.c src/main.c

testes: $(MODULOS) tests/testes.c include/*.h
	$(CC) $(CFLAGS) -o $@ $(MODULOS) tests/testes.c

run: artilys
	./artilys

test: testes
	./testes

clean:
	rm -f artilys artilys.exe testes testes.exe teste_artilys.dat

.PHONY: all run test clean
