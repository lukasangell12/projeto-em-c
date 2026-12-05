#include <stdio.h>
#include <string.h>
#include "arquivo.h"

/*
 * Formato do arquivo binário:
 *   [assinatura: 8 bytes] [proximo_id: int] [quantidade: int]
 *   [Cadastro] [Cadastro] ... (na ordem da fila)
 *
 * A struct é gravada do jeito que está na memória (fwrite), por isso o
 * arquivo só deve ser lido por um programa compilado no mesmo sistema.
 */

static const char ASSINATURA[8] = "ARTLYS1";

Resultado arquivo_salvar(const Fila *f, const char *caminho) {
    FILE *arq = fopen(caminho, "wb");
    const No *no;
    int ok;

    if (arq == NULL) return RES_ERRO_ARQUIVO;

    ok = fwrite(ASSINATURA, sizeof ASSINATURA, 1, arq) == 1
      && fwrite(&f->proximo_id, sizeof f->proximo_id, 1, arq) == 1
      && fwrite(&f->tamanho, sizeof f->tamanho, 1, arq) == 1;

    for (no = f->inicio; ok && no != NULL; no = no->proximo) {
        ok = fwrite(&no->dado, sizeof no->dado, 1, arq) == 1;
    }

    if (fclose(arq) != 0) ok = 0;
    return ok ? RES_OK : RES_ERRO_ARQUIVO;
}

/* Garante que todo vetor de char termina com '\0' (protege contra arquivo corrompido) */
static void fechar_strings(Cadastro *c) {
#define FECHAR(campo) (campo)[sizeof(campo) - 1] = '\0'
    FECHAR(c->conta.nome_completo);
    FECHAR(c->conta.nome_usuario);
    FECHAR(c->conta.email);
    FECHAR(c->conta.senha_hash);
    FECHAR(c->endereco.cep);
    FECHAR(c->endereco.estado);
    FECHAR(c->endereco.cidade);
    FECHAR(c->endereco.bairro);
    FECHAR(c->endereco.logradouro);
    FECHAR(c->endereco.numero);
    FECHAR(c->endereco.complemento);
    FECHAR(c->biografia);
    FECHAR(c->foto_perfil_url);
    FECHAR(c->perfil.artesao.nome_loja);
    FECHAR(c->perfil.artesao.categoria_principal);
    FECHAR(c->perfil.consumidor.preferencias);
    FECHAR(c->perfil.fornecedor.nome_empresa);
    FECHAR(c->perfil.fornecedor.telefone);
#undef FECHAR
}

Resultado arquivo_carregar(Fila *f, const char *caminho) {
    FILE *arq = fopen(caminho, "rb");
    char assinatura[sizeof ASSINATURA];
    int proximo_id, quantidade, i;
    Cadastro c;

    if (arq == NULL) return RES_NAO_ENCONTRADO;

    if (fread(assinatura, sizeof assinatura, 1, arq) != 1
        || memcmp(assinatura, ASSINATURA, sizeof ASSINATURA) != 0
        || fread(&proximo_id, sizeof proximo_id, 1, arq) != 1
        || fread(&quantidade, sizeof quantidade, 1, arq) != 1
        || quantidade < 0 || proximo_id < 1) {
        fclose(arq);
        return RES_ERRO_ARQUIVO;
    }

    for (i = 0; i < quantidade; i++) {
        if (fread(&c, sizeof c, 1, arq) != 1 || !tipo_perfil_valido(c.tipo)) {
            fclose(arq);
            fila_liberar(f);
            return RES_ERRO_ARQUIVO;
        }
        fechar_strings(&c);
        if (fila_enfileirar(f, &c) != RES_OK) {
            fclose(arq);
            fila_liberar(f);
            return RES_SEM_MEMORIA;
        }
    }
    fclose(arq);
    f->proximo_id = proximo_id;
    return RES_OK;
}
