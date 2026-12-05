#ifndef INTERFACE_H
#define INTERFACE_H

#include "fila.h"

/* Mostra o menu principal e fica em loop até o usuário escolher sair.
 * Depois de cada alteração os dados são gravados em caminho_arquivo. */
void interface_executar(Fila *f, const char *caminho_arquivo);

#endif
