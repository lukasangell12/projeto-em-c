#ifndef ORDENACAO_H
#define ORDENACAO_H

#include "fila.h"

/*
 * Ordenação e busca binária.
 *
 * A fila não pode ser reordenada (ela precisa manter a ordem de chegada),
 * então copiamos os PONTEIROS dos cadastros para um vetor e ordenamos o vetor.
 * Os dados continuam na fila; o vetor só aponta para eles.
 */

/* Função que compara dois cadastros: <0 (a antes), 0 (iguais), >0 (b antes) */
typedef int (*Comparador)(const Cadastro *a, const Cadastro *b);

/* Cria um vetor (malloc) com ponteiros para os cadastros da fila.
 * Quem chama deve dar free() no vetor. Devolve NULL se a fila estiver vazia. */
Cadastro **fila_para_vetor(Fila *f, int *quantidade);

/* Insertion Sort: estável (empates mantêm a ordem original) */
void ordenar(Cadastro **v, int n, Comparador comparar);

/* Critérios de ordenação */
int comparar_por_id(const Cadastro *a, const Cadastro *b);
int comparar_por_nome_completo(const Cadastro *a, const Cadastro *b);
int comparar_por_nome_usuario(const Cadastro *a, const Cadastro *b);
int comparar_por_tipo(const Cadastro *a, const Cadastro *b);
int comparar_por_cidade(const Cadastro *a, const Cadastro *b);

/*
 * Busca binária. O vetor PRECISA estar ordenado pelo mesmo critério
 * (por ID ou por nome de usuário). Devolve o índice encontrado ou -1.
 * Se passos != NULL, recebe quantas comparações foram feitas.
 */
int busca_binaria_id(Cadastro *const *v, int n, int id, int *passos);
int busca_binaria_nome_usuario(Cadastro *const *v, int n, const char *nome, int *passos);

#endif
