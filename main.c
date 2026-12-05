/*
 * ArtLys - Artesao do Lirio
 * Versao em C do modulo de cadastro (migrada do backend Java/Spring Boot).
 *
 * Organizacao:
 *   main.c       -> ponto de entrada
 *   interface.c  -> menus e leitura do teclado
 *   servico.c    -> regras de negocio (CRUD, login)
 *   fila.c       -> estrutura de dados fila
 *   ordenacao.c  -> Insertion Sort e busca binaria
 *   validacao.c  -> validacoes de texto, CEP, UF, e-mail e senha
 *   arquivo.c    -> salvar/carregar os cadastros em disco
 *   cadastro.c   -> exibicao dos dados de um cadastro
 */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "arquivo.h"
#include "fila.h"
#include "interface.h"

int main(void) {
    Fila fila;
    Resultado r;

    srand((unsigned)time(NULL));   /* semente para o "sal" das senhas */
    fila_iniciar(&fila);

    r = arquivo_carregar(&fila, ARQUIVO_DADOS);
    if (r == RES_OK) {
        printf("%d cadastro(s) carregado(s) de '%s'.\n", fila.tamanho, ARQUIVO_DADOS);
    } else if (r != RES_NAO_ENCONTRADO) {
        printf("Aviso: nao foi possivel ler '%s'. Comecando com a fila vazia.\n", ARQUIVO_DADOS);
        fila_iniciar(&fila);
    }

    interface_executar(&fila, ARQUIVO_DADOS);

    fila_liberar(&fila);
    return 0;
}
