#ifndef RESULTADO_H
#define RESULTADO_H

/*
 * Códigos de retorno usados no lugar das exceções do Java.
 *
 * No Java havia a classe abstrata ApiException com as filhas
 * RegraNegocioException (400), ConflitoException (409) e
 * RecursoNaoEncontradoException (404). C não tem exceções, então cada
 * função devolve um Resultado e escreve a mensagem de erro em um buffer.
 */
typedef enum {
    RES_OK = 0,
    RES_INVALIDO,        /* dado inválido / regra de negócio (antigo 400) */
    RES_CONFLITO,        /* valor que deveria ser único já existe (409)  */
    RES_NAO_ENCONTRADO,  /* cadastro não encontrado (404)                */
    RES_SEM_MEMORIA,     /* malloc falhou                                */
    RES_ERRO_ARQUIVO     /* falha ao ler ou gravar o arquivo de dados    */
} Resultado;

/* Tamanho do buffer de mensagens de erro */
#define TAM_MSG 256

#endif
