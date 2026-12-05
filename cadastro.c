#include <stdio.h>
#include "cadastro.h"

const char *tipo_perfil_nome(TipoPerfil tipo) {
    switch (tipo) {
        case PERFIL_ARTESAO:    return "ARTESAO";
        case PERFIL_CONSUMIDOR: return "CONSUMIDOR";
        case PERFIL_FORNECEDOR: return "FORNECEDOR";
    }
    return "DESCONHECIDO";
}

int tipo_perfil_valido(int tipo) {
    return tipo == PERFIL_ARTESAO || tipo == PERFIL_CONSUMIDOR || tipo == PERFIL_FORNECEDOR;
}

/* "Polimorfismo" em C: o comportamento muda de acordo com o tipo */
const char *cadastro_identificacao(const Cadastro *c) {
    switch (c->tipo) {
        case PERFIL_ARTESAO:    return c->perfil.artesao.nome_loja;
        case PERFIL_FORNECEDOR: return c->perfil.fornecedor.nome_empresa;
        case PERFIL_CONSUMIDOR: return c->conta.nome_completo;
    }
    return "";
}

static void formatar_data(time_t t, char *buf, size_t tam) {
    struct tm *tm_local;
    if (t == 0 || (tm_local = localtime(&t)) == NULL) {
        snprintf(buf, tam, "-");
        return;
    }
    strftime(buf, tam, "%d/%m/%Y %H:%M", tm_local);
}

/* Mostra "-" no lugar de campos opcionais vazios */
static const char *ou_traco(const char *s) {
    return (s[0] == '\0') ? "-" : s;
}

void cadastro_imprimir_cabecalho(void) {
    printf("%-4s | %-10s | %-24s | %-16s | %-20s | %s\n",
           "ID", "TIPO", "NOME COMPLETO", "USUARIO", "LOJA / EMPRESA", "CIDADE/UF");
    printf("-----+------------+--------------------------+------------------+"
           "----------------------+-----------\n");
}

void cadastro_imprimir_resumo(const Cadastro *c) {
    const char *loja_empresa = "-";
    if (c->tipo == PERFIL_ARTESAO) loja_empresa = c->perfil.artesao.nome_loja;
    if (c->tipo == PERFIL_FORNECEDOR) loja_empresa = c->perfil.fornecedor.nome_empresa;

    /* %.24s corta textos longos para a tabela não quebrar */
    printf("%-4d | %-10s | %-24.24s | %-16.16s | %-20.20s | %s/%s\n",
           c->id, tipo_perfil_nome(c->tipo), c->conta.nome_completo,
           c->conta.nome_usuario, loja_empresa,
           c->endereco.cidade, c->endereco.estado);
}

void cadastro_imprimir(const Cadastro *c) {
    char criado[32], atualizado[32];
    const Endereco *e = &c->endereco;

    formatar_data(c->criado_em, criado, sizeof criado);
    formatar_data(c->atualizado_em, atualizado, sizeof atualizado);

    printf("\n========== CADASTRO #%d (%s) ==========\n", c->id, tipo_perfil_nome(c->tipo));
    printf("Nome completo : %s\n", c->conta.nome_completo);
    printf("Usuario       : %s\n", c->conta.nome_usuario);
    printf("E-mail        : %s\n", c->conta.email);
    printf("Endereco      : %s, %s", e->logradouro, e->numero);
    if (e->complemento[0] != '\0') printf(" - %s", e->complemento);
    printf("\n                %s - %s/%s - CEP %s\n", e->bairro, e->cidade, e->estado, e->cep);

    switch (c->tipo) {
        case PERFIL_ARTESAO:
            printf("Nome da loja  : %s\n", c->perfil.artesao.nome_loja);
            printf("Categoria     : %s\n", c->perfil.artesao.categoria_principal);
            break;
        case PERFIL_CONSUMIDOR:
            printf("Preferencias  : %s\n", c->perfil.consumidor.preferencias);
            break;
        case PERFIL_FORNECEDOR:
            printf("Empresa       : %s\n", c->perfil.fornecedor.nome_empresa);
            printf("Telefone      : %s\n", c->perfil.fornecedor.telefone);
            break;
    }

    printf("Biografia     : %s\n", ou_traco(c->biografia));
    printf("Foto (URL)    : %s\n", ou_traco(c->foto_perfil_url));
    printf("Criado em     : %s\n", criado);
    printf("Atualizado em : %s\n", atualizado);
}
