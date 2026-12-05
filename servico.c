#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "servico.h"
#include "ordenacao.h"
#include "validacao.h"

/* ---------- Unicidade ----------
 * Percorre a fila procurando um valor igual (sem diferenciar maiúsculas).
 * "campo" é uma função que devolve qual texto do cadastro comparar.
 */
typedef const char *(*CampoTexto)(const Cadastro *c);

static const char *campo_nome_usuario(const Cadastro *c) { return c->conta.nome_usuario; }
static const char *campo_email(const Cadastro *c)        { return c->conta.email; }
static const char *campo_nome_loja(const Cadastro *c)    { return c->perfil.artesao.nome_loja; }
static const char *campo_nome_empresa(const Cadastro *c) { return c->perfil.fornecedor.nome_empresa; }

/* tipo_filtro = 0 compara com todos; senão só com cadastros daquele tipo */
static int existe_valor(const Fila *f, CampoTexto campo, const char *valor,
                        int id_ignorar, int tipo_filtro) {
    const No *no;
    for (no = f->inicio; no != NULL; no = no->proximo) {
        if (no->dado.id == id_ignorar) continue;
        if (tipo_filtro != 0 && (int)no->dado.tipo != tipo_filtro) continue;
        if (texto_comparar_ci(campo(&no->dado), valor) == 0) return 1;
    }
    return 0;
}

int servico_existe_nome_usuario(const Fila *f, const char *nome, int id_ignorar) {
    return existe_valor(f, campo_nome_usuario, nome, id_ignorar, 0);
}

int servico_existe_email(const Fila *f, const char *email, int id_ignorar) {
    return existe_valor(f, campo_email, email, id_ignorar, 0);
}

int servico_existe_nome_loja(const Fila *f, const char *loja, int id_ignorar) {
    return existe_valor(f, campo_nome_loja, loja, id_ignorar, PERFIL_ARTESAO);
}

int servico_existe_nome_empresa(const Fila *f, const char *empresa, int id_ignorar) {
    return existe_valor(f, campo_nome_empresa, empresa, id_ignorar, PERFIL_FORNECEDOR);
}

/* ---------- Validações por etapa ----------
 * Cada função apara os textos, valida e para no primeiro erro
 * (no Java isso era feito por @Valid + métodos exigir()/montarEndereco()).
 */

#define VERIFICAR(chamada) do { Resultado r_ = (chamada); if (r_ != RES_OK) return r_; } while (0)

static Resultado validar_conta(const Fila *f, Conta *c, int id_ignorar, char *msg) {
    texto_aparar(c->nome_completo);
    texto_aparar(c->nome_usuario);
    texto_aparar(c->email);
    texto_minusculo(c->email);

    VERIFICAR(validar_tamanho(c->nome_completo, TAM_NOME_COMPLETO, 1, "Nome completo", msg));
    VERIFICAR(validar_tamanho(c->nome_usuario, TAM_NOME_USUARIO, 1, "Nome de usuario", msg));
    if (strchr(c->nome_usuario, ' ') != NULL || strchr(c->nome_usuario, '@') != NULL) {
        snprintf(msg, TAM_MSG, "Nome de usuario nao pode ter espacos nem '@'.");
        return RES_INVALIDO;
    }
    VERIFICAR(validar_tamanho(c->email, TAM_EMAIL, 1, "E-mail", msg));
    VERIFICAR(validar_email(c->email, msg));

    if (servico_existe_nome_usuario(f, c->nome_usuario, id_ignorar)) {
        snprintf(msg, TAM_MSG, "O nome de usuario '%s' ja esta em uso.", c->nome_usuario);
        return RES_CONFLITO;
    }
    if (servico_existe_email(f, c->email, id_ignorar)) {
        snprintf(msg, TAM_MSG, "Este e-mail ja esta cadastrado.");
        return RES_CONFLITO;
    }
    return RES_OK;
}

static Resultado validar_endereco(Endereco *e, char *msg) {
    texto_aparar(e->cidade);
    texto_aparar(e->bairro);
    texto_aparar(e->logradouro);
    texto_aparar(e->numero);
    texto_aparar(e->complemento);

    VERIFICAR(normalizar_cep(e->cep, msg));
    VERIFICAR(normalizar_uf(e->estado, msg));
    VERIFICAR(validar_tamanho(e->cidade, TAM_CIDADE, 1, "A cidade", msg));
    VERIFICAR(validar_tamanho(e->bairro, TAM_BAIRRO, 1, "O bairro", msg));
    VERIFICAR(validar_tamanho(e->logradouro, TAM_LOGRADOURO, 1, "O logradouro", msg));
    VERIFICAR(validar_tamanho(e->numero, TAM_NUMERO, 1, "O numero", msg));
    VERIFICAR(validar_tamanho(e->complemento, TAM_COMPLEMENTO, 0, "O complemento", msg));
    return RES_OK;
}

static Resultado validar_perfil(const Fila *f, Cadastro *c, int id_ignorar, char *msg) {
    texto_aparar(c->biografia);
    texto_aparar(c->foto_perfil_url);
    VERIFICAR(validar_tamanho(c->biografia, TAM_BIOGRAFIA, 0, "A biografia", msg));
    VERIFICAR(validar_tamanho(c->foto_perfil_url, TAM_FOTO_URL, 0, "A URL da foto", msg));

    switch (c->tipo) {
        case PERFIL_ARTESAO: {
            DadosArtesao *a = &c->perfil.artesao;
            texto_aparar(a->nome_loja);
            texto_aparar(a->categoria_principal);
            VERIFICAR(validar_tamanho(a->nome_loja, TAM_NOME_LOJA, 1,
                                      "O nome da loja", msg));
            VERIFICAR(validar_tamanho(a->categoria_principal, TAM_CATEGORIA, 1,
                                      "A categoria principal", msg));
            if (servico_existe_nome_loja(f, a->nome_loja, id_ignorar)) {
                snprintf(msg, TAM_MSG, "Ja existe um artesao com o nome de loja '%s'.", a->nome_loja);
                return RES_CONFLITO;
            }
            break;
        }
        case PERFIL_CONSUMIDOR: {
            DadosConsumidor *co = &c->perfil.consumidor;
            texto_aparar(co->preferencias);
            VERIFICAR(validar_tamanho(co->preferencias, TAM_PREFERENCIAS, 1,
                                      "As preferencias de artesanato", msg));
            break;
        }
        case PERFIL_FORNECEDOR: {
            DadosFornecedor *fo = &c->perfil.fornecedor;
            texto_aparar(fo->nome_empresa);
            texto_aparar(fo->telefone);
            VERIFICAR(validar_tamanho(fo->nome_empresa, TAM_NOME_EMPRESA, 1,
                                      "O nome da empresa", msg));
            VERIFICAR(validar_tamanho(fo->telefone, TAM_TELEFONE, 1,
                                      "O telefone", msg));
            if (servico_existe_nome_empresa(f, fo->nome_empresa, id_ignorar)) {
                snprintf(msg, TAM_MSG, "Ja existe um fornecedor com o nome de empresa '%s'.",
                         fo->nome_empresa);
                return RES_CONFLITO;
            }
            break;
        }
        default:
            snprintf(msg, TAM_MSG, "Informe o tipo: ARTESAO, CONSUMIDOR ou FORNECEDOR.");
            return RES_INVALIDO;
    }
    return RES_OK;
}

/* ---------- CREATE ---------- */

Resultado servico_criar(Fila *f, Cadastro *novo, const char *senha, char *msg) {
    Resultado r;

    if (!tipo_perfil_valido(novo->tipo)) {
        snprintf(msg, TAM_MSG, "Informe o tipo: ARTESAO, CONSUMIDOR ou FORNECEDOR.");
        return RES_INVALIDO;
    }
    VERIFICAR(validar_conta(f, &novo->conta, 0, msg));
    VERIFICAR(validar_senha(senha, msg));
    VERIFICAR(validar_endereco(&novo->endereco, msg));
    VERIFICAR(validar_perfil(f, novo, 0, msg));

    senha_gerar_hash(senha, novo->conta.senha_hash);
    novo->id = f->proximo_id;
    novo->criado_em = time(NULL);
    novo->atualizado_em = 0;

    r = fila_enfileirar(f, novo);
    if (r != RES_OK) {
        snprintf(msg, TAM_MSG, "Memoria insuficiente para salvar o cadastro.");
        return r;
    }
    f->proximo_id++;
    return RES_OK;
}

/* ---------- READ ---------- */

Cadastro *servico_buscar_id(Fila *f, int id, int *passos) {
    int n, pos;
    Cadastro *achado = NULL;
    Cadastro **v = fila_para_vetor(f, &n);

    if (passos) *passos = 0;
    if (v == NULL) return NULL;

    /* Os IDs já entram em ordem crescente na fila, então o Insertion Sort
     * aqui roda em O(n). Ordenamos mesmo assim para garantir a pré-condição
     * da busca binária. */
    ordenar(v, n, comparar_por_id);
    pos = busca_binaria_id(v, n, id, passos);
    if (pos >= 0) achado = v[pos];
    free(v);
    return achado;
}

Cadastro *servico_buscar_nome_usuario(Fila *f, const char *nome, int *passos) {
    int n, pos;
    Cadastro *achado = NULL;
    Cadastro **v = fila_para_vetor(f, &n);

    if (passos) *passos = 0;
    if (v == NULL) return NULL;

    ordenar(v, n, comparar_por_nome_usuario);
    pos = busca_binaria_nome_usuario(v, n, nome, passos);
    if (pos >= 0) achado = v[pos];
    free(v);
    return achado;
}

/* ---------- UPDATE ---------- */

Resultado servico_atualizar(Fila *f, int id, Cadastro *novos,
                            const char *nova_senha, char *msg) {
    Cadastro *atual = servico_buscar_id(f, id, NULL);

    if (atual == NULL) {
        snprintf(msg, TAM_MSG, "Cadastro %d nao encontrado.", id);
        return RES_NAO_ENCONTRADO;
    }
    if (novos->tipo != atual->tipo) {
        snprintf(msg, TAM_MSG, "Nao e permitido alterar o tipo do cadastro (atual: %s).",
                 tipo_perfil_nome(atual->tipo));
        return RES_INVALIDO;
    }

    VERIFICAR(validar_conta(f, &novos->conta, id, msg));
    VERIFICAR(validar_endereco(&novos->endereco, msg));
    VERIFICAR(validar_perfil(f, novos, id, msg));

    if (nova_senha != NULL && nova_senha[0] != '\0') {
        VERIFICAR(validar_senha(nova_senha, msg));
        senha_gerar_hash(nova_senha, novos->conta.senha_hash);
    } else {
        strcpy(novos->conta.senha_hash, atual->conta.senha_hash);
    }

    /* Campos que o usuário não controla */
    novos->id = atual->id;
    novos->criado_em = atual->criado_em;
    novos->atualizado_em = time(NULL);

    *atual = *novos;   /* grava direto no nó da fila */
    return RES_OK;
}

/* ---------- DELETE ---------- */

Resultado servico_excluir(Fila *f, int id, char *msg) {
    Resultado r = fila_remover_id(f, id, NULL);
    if (r == RES_NAO_ENCONTRADO) {
        snprintf(msg, TAM_MSG, "Cadastro %d nao encontrado.", id);
    } else if (r != RES_OK) {
        snprintf(msg, TAM_MSG, "Memoria insuficiente ao reorganizar a fila.");
    }
    return r;
}

/* ---------- LOGIN ---------- */

const Cadastro *servico_login(Fila *f, const char *login, const char *senha) {
    const Cadastro *c = NULL;

    if (strchr(login, '@') != NULL) {
        /* e-mail: busca sequencial (a fila não está ordenada por e-mail) */
        const No *no;
        for (no = f->inicio; no != NULL; no = no->proximo) {
            if (texto_comparar_ci(no->dado.conta.email, login) == 0) {
                c = &no->dado;
                break;
            }
        }
    } else {
        c = servico_buscar_nome_usuario(f, login, NULL);
    }

    if (c != NULL && senha_conferir(senha, c->conta.senha_hash)) {
        return c;
    }
    return NULL;   /* não diz se errou o usuário ou a senha (mais seguro) */
}
