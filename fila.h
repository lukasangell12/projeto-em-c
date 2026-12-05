#ifndef FILA_H
#define FILA_H

#include "cadastro.h"
#include "resultado.h"

/*
 * Fila encadeada de cadastros (FIFO: o primeiro a entrar é o primeiro a sair).
 *
 *   inicio -> [No] -> [No] -> [No] <- fim
 *
 * Novos cadastros entram no FIM; a remoção acontece no INÍCIO.
 * Ela substitui o banco de dados (H2/SQL Server) da versão Java.
 */
typedef struct No {
    Cadastro dado;
    struct No *proximo;
} No;

typedef struct {
    No *inicio;
    No *fim;
    int tamanho;
    int proximo_id;   /* próximo ID a ser gerado (papel do IDENTITY do banco) */
} Fila;

/* Deixa a fila vazia e pronta para uso */
void fila_iniciar(Fila *f);

/* 1 se a fila não tem nenhum elemento */
int fila_vazia(const Fila *f);

/* Insere uma cópia de *c no fim da fila */
Resultado fila_enfileirar(Fila *f, const Cadastro *c);

/* Remove o primeiro da fila e copia em *saida (se saida != NULL) */
Resultado fila_desenfileirar(Fila *f, Cadastro *saida);

/* Consulta o primeiro sem remover (NULL se vazia) */
const Cadastro *fila_primeiro(const Fila *f);

/*
 * Remove o cadastro com o ID informado, mantendo a ordem dos demais.
 * Usa só as operações da fila: desenfileira cada elemento e enfileira de novo,
 * pulando o que deve ser removido (uma "volta completa" na fila).
 */
Resultado fila_remover_id(Fila *f, int id, Cadastro *removido);

/* Libera todos os nós (deve ser chamada antes de encerrar o programa) */
void fila_liberar(Fila *f);

#endif
