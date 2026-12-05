#ifndef ARQUIVO_H
#define ARQUIVO_H

#include "fila.h"

/* Nome do arquivo onde os cadastros ficam salvos entre execuções */
#define ARQUIVO_DADOS "artilys.dat"

/* Grava toda a fila em um arquivo binário */
Resultado arquivo_salvar(const Fila *f, const char *caminho);

/* Lê o arquivo e enfileira os cadastros na mesma ordem em que foram salvos.
 * Devolve RES_NAO_ENCONTRADO se o arquivo ainda não existir (primeira execução). */
Resultado arquivo_carregar(Fila *f, const char *caminho);

#endif
