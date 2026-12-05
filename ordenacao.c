#include <stdlib.h>
#include <string.h>
#include "ordenacao.h"
#include "validacao.h"

Cadastro **fila_para_vetor(Fila *f, int *quantidade) {
    Cadastro **v;
    No *no;
    int i = 0;

    *quantidade = 0;
    if (fila_vazia(f)) return NULL;

    v = malloc((size_t)f->tamanho * sizeof(Cadastro *));
    if (v == NULL) return NULL;

    for (no = f->inicio; no != NULL; no = no->proximo) {
        v[i++] = &no->dado;     /* guarda o endereço, não uma cópia */
    }
    *quantidade = i;
    return v;
}

/*
 * Insertion Sort
 * Percorre o vetor da esquerda para a direita; cada elemento é "inserido"
 * na posição certa entre os já ordenados à sua esquerda, empurrando os
 * maiores uma casa para a direita (como organizar cartas na mão).
 *   - Pior caso O(n^2); quase ordenado O(n).
 *   - Estável: em caso de empate a ordem original (de chegada) é mantida.
 */
void ordenar(Cadastro **v, int n, Comparador comparar) {
    int i, j;
    for (i = 1; i < n; i++) {
        Cadastro *atual = v[i];
        j = i - 1;
        while (j >= 0 && comparar(v[j], atual) > 0) {
            v[j + 1] = v[j];
            j--;
        }
        v[j + 1] = atual;
    }
}

/* ---------- Critérios de comparação ---------- */

int comparar_por_id(const Cadastro *a, const Cadastro *b) {
    return (a->id > b->id) - (a->id < b->id);
}

int comparar_por_nome_completo(const Cadastro *a, const Cadastro *b) {
    return texto_comparar_ci(a->conta.nome_completo, b->conta.nome_completo);
}

int comparar_por_nome_usuario(const Cadastro *a, const Cadastro *b) {
    return texto_comparar_ci(a->conta.nome_usuario, b->conta.nome_usuario);
}

/* Agrupa por tipo e, dentro de cada tipo, ordena por nome completo */
int comparar_por_tipo(const Cadastro *a, const Cadastro *b) {
    if (a->tipo != b->tipo) return (int)a->tipo - (int)b->tipo;
    return comparar_por_nome_completo(a, b);
}

/* Ordena por UF, depois cidade, depois nome */
int comparar_por_cidade(const Cadastro *a, const Cadastro *b) {
    int r = strcmp(a->endereco.estado, b->endereco.estado);
    if (r == 0) r = texto_comparar_ci(a->endereco.cidade, b->endereco.cidade);
    if (r == 0) r = comparar_por_nome_completo(a, b);
    return r;
}

/* ---------- Busca binária ----------
 * A cada passo olha o elemento do MEIO do intervalo [inicio, fim]:
 *   - se for o procurado, terminou;
 *   - se o procurado for menor, descarta a metade da direita;
 *   - se for maior, descarta a metade da esquerda.
 * Cada passo corta o intervalo pela metade: O(log n).
 * Com 1000 cadastros são no máximo 10 comparações.
 */

int busca_binaria_id(Cadastro *const *v, int n, int id, int *passos) {
    int inicio = 0, fim = n - 1, cont = 0;

    while (inicio <= fim) {
        int meio = inicio + (fim - inicio) / 2;   /* evita overflow de (inicio+fim) */
        cont++;
        if (v[meio]->id == id) {
            if (passos) *passos = cont;
            return meio;
        }
        if (id < v[meio]->id) fim = meio - 1;
        else inicio = meio + 1;
    }
    if (passos) *passos = cont;
    return -1;
}

int busca_binaria_nome_usuario(Cadastro *const *v, int n, const char *nome, int *passos) {
    int inicio = 0, fim = n - 1, cont = 0;

    while (inicio <= fim) {
        int meio = inicio + (fim - inicio) / 2;
        int r = texto_comparar_ci(nome, v[meio]->conta.nome_usuario);
        cont++;
        if (r == 0) {
            if (passos) *passos = cont;
            return meio;
        }
        if (r < 0) fim = meio - 1;
        else inicio = meio + 1;
    }
    if (passos) *passos = cont;
    return -1;
}
