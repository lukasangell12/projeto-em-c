#include <stdlib.h>
#include "fila.h"

void fila_iniciar(Fila *f) {
    f->inicio = NULL;
    f->fim = NULL;
    f->tamanho = 0;
    f->proximo_id = 1;
}

int fila_vazia(const Fila *f) {
    return f->inicio == NULL;
}

Resultado fila_enfileirar(Fila *f, const Cadastro *c) {
    No *novo = malloc(sizeof(No));
    if (novo == NULL) {
        return RES_SEM_MEMORIA;
    }
    novo->dado = *c;          /* copia a struct inteira */
    novo->proximo = NULL;

    if (fila_vazia(f)) {
        f->inicio = novo;     /* único elemento: é início e fim ao mesmo tempo */
    } else {
        f->fim->proximo = novo;
    }
    f->fim = novo;
    f->tamanho++;
    return RES_OK;
}

Resultado fila_desenfileirar(Fila *f, Cadastro *saida) {
    No *removido;
    if (fila_vazia(f)) {
        return RES_NAO_ENCONTRADO;
    }
    removido = f->inicio;
    if (saida != NULL) {
        *saida = removido->dado;
    }
    f->inicio = removido->proximo;
    if (f->inicio == NULL) {
        f->fim = NULL;        /* a fila ficou vazia */
    }
    free(removido);
    f->tamanho--;
    return RES_OK;
}

const Cadastro *fila_primeiro(const Fila *f) {
    return fila_vazia(f) ? NULL : &f->inicio->dado;
}

Resultado fila_remover_id(Fila *f, int id, Cadastro *removido) {
    int total = f->tamanho;
    int achou = 0;
    int i;
    Cadastro atual;

    /* Dá uma volta completa: cada elemento sai do início e volta pelo fim,
     * exceto o que tem o ID procurado. No final a ordem é a mesma de antes. */
    for (i = 0; i < total; i++) {
        fila_desenfileirar(f, &atual);
        if (!achou && atual.id == id) {
            achou = 1;
            if (removido != NULL) {
                *removido = atual;
            }
        } else if (fila_enfileirar(f, &atual) != RES_OK) {
            return RES_SEM_MEMORIA;
        }
    }
    return achou ? RES_OK : RES_NAO_ENCONTRADO;
}

void fila_liberar(Fila *f) {
    while (!fila_vazia(f)) {
        fila_desenfileirar(f, NULL);
    }
}
