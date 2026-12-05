/*
 * Testes automáticos (equivalente ao CadastroApiTest do Java).
 * Rode com: make test
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "arquivo.h"
#include "fila.h"
#include "ordenacao.h"
#include "servico.h"
#include "validacao.h"

static int total = 0, falhas = 0;

#define CHECAR(cond) do { \
    total++; \
    if (!(cond)) { falhas++; printf("  FALHOU (linha %d): %s\n", __LINE__, #cond); } \
} while (0)

#define ARQ_TESTE "teste_artilys.dat"

/* Monta um cadastro válido para os testes */
static Cadastro exemplo(TipoPerfil tipo, const char *nome, const char *usuario, const char *email) {
    Cadastro c;
    memset(&c, 0, sizeof c);
    c.tipo = tipo;
    strcpy(c.conta.nome_completo, nome);
    strcpy(c.conta.nome_usuario, usuario);
    strcpy(c.conta.email, email);
    strcpy(c.endereco.cep, "53000000");
    strcpy(c.endereco.estado, "pe");
    strcpy(c.endereco.cidade, "Olinda");
    strcpy(c.endereco.bairro, "Jardim Brasil");
    strcpy(c.endereco.logradouro, "Rua Exemplo");
    strcpy(c.endereco.numero, "100");
    switch (tipo) {
        case PERFIL_ARTESAO:
            sprintf(c.perfil.artesao.nome_loja, "Loja de %s", usuario);
            strcpy(c.perfil.artesao.categoria_principal, "Decoracao");
            break;
        case PERFIL_CONSUMIDOR:
            strcpy(c.perfil.consumidor.preferencias, "Croche e bijuterias");
            break;
        case PERFIL_FORNECEDOR:
            sprintf(c.perfil.fornecedor.nome_empresa, "Empresa de %s", usuario);
            strcpy(c.perfil.fornecedor.telefone, "81999990000");
            break;
    }
    return c;
}

static void testar_fila(void) {
    Fila f;
    Cadastro c, saida;
    int i;

    printf("Fila...\n");
    fila_iniciar(&f);
    CHECAR(fila_vazia(&f));
    CHECAR(fila_desenfileirar(&f, &saida) == RES_NAO_ENCONTRADO);

    memset(&c, 0, sizeof c);
    for (i = 1; i <= 5; i++) {
        c.id = i;
        CHECAR(fila_enfileirar(&f, &c) == RES_OK);
    }
    CHECAR(f.tamanho == 5);
    CHECAR(fila_primeiro(&f)->id == 1);

    /* FIFO: sai primeiro quem entrou primeiro */
    CHECAR(fila_desenfileirar(&f, &saida) == RES_OK && saida.id == 1);

    /* remover do meio mantém a ordem dos outros: 2 3 4 5 -> 2 4 5 */
    CHECAR(fila_remover_id(&f, 3, &saida) == RES_OK && saida.id == 3);
    CHECAR(f.tamanho == 3);
    CHECAR(f.inicio->dado.id == 2 && f.inicio->proximo->dado.id == 4 && f.fim->dado.id == 5);
    CHECAR(fila_remover_id(&f, 99, NULL) == RES_NAO_ENCONTRADO);

    /* remover o último atualiza o ponteiro fim */
    CHECAR(fila_remover_id(&f, 5, NULL) == RES_OK && f.fim->dado.id == 4);

    fila_liberar(&f);
    CHECAR(fila_vazia(&f) && f.fim == NULL && f.tamanho == 0);
}

static void testar_validacoes(void) {
    char msg[TAM_MSG], cep[16], uf[8], s[32];

    printf("Validacoes...\n");
    strcpy(cep, "53.000-000");
    CHECAR(normalizar_cep(cep, msg) == RES_OK && strcmp(cep, "53000-000") == 0);
    strcpy(cep, "5300000");
    CHECAR(normalizar_cep(cep, msg) == RES_INVALIDO);
    strcpy(cep, "530000000");
    CHECAR(normalizar_cep(cep, msg) == RES_INVALIDO);

    strcpy(uf, " pe ");
    CHECAR(normalizar_uf(uf, msg) == RES_OK && strcmp(uf, "PE") == 0);
    strcpy(uf, "XX");
    CHECAR(normalizar_uf(uf, msg) == RES_INVALIDO);

    CHECAR(validar_email("maria@email.com", msg) == RES_OK);
    CHECAR(validar_email("maria.email.com", msg) == RES_INVALIDO);
    CHECAR(validar_email("maria@email", msg) == RES_INVALIDO);
    CHECAR(validar_email("@email.com", msg) == RES_INVALIDO);
    CHECAR(validar_email("ma ria@email.com", msg) == RES_INVALIDO);

    CHECAR(validar_senha("1234567", msg) == RES_INVALIDO);
    CHECAR(validar_senha("12345678", msg) == RES_OK);

    strcpy(s, "   texto  ");
    texto_aparar(s);
    CHECAR(strcmp(s, "texto") == 0);
    CHECAR(texto_vazio("   ") && !texto_vazio(" a "));
    CHECAR(texto_comparar_ci("Maria", "mARIA") == 0 && texto_comparar_ci("ana", "Bia") < 0);
}

static void testar_senha(void) {
    char h1[TAM_HASH + 1], h2[TAM_HASH + 1];

    printf("Hash de senha...\n");
    senha_gerar_hash("segredo123", h1);
    senha_gerar_hash("segredo123", h2);
    CHECAR(strstr(h1, "segredo") == NULL);         /* senha pura não aparece */
    CHECAR(strcmp(h1, h2) != 0);                   /* sal diferente -> hash diferente */
    CHECAR(senha_conferir("segredo123", h1));
    CHECAR(senha_conferir("segredo123", h2));
    CHECAR(!senha_conferir("segredo124", h1));
}

static void testar_servico(void) {
    Fila f;
    Cadastro c, *achado;
    char msg[TAM_MSG];
    int passos;

    printf("Servico (CRUD e regras de negocio)...\n");
    fila_iniciar(&f);

    /* CREATE */
    c = exemplo(PERFIL_ARTESAO, "Maria Souza", "maria", "Maria@Email.com");
    CHECAR(servico_criar(&f, &c, "senha1234", msg) == RES_OK);
    CHECAR(c.id == 1);
    CHECAR(strcmp(f.inicio->dado.endereco.cep, "53000-000") == 0);    /* CEP formatado */
    CHECAR(strcmp(f.inicio->dado.endereco.estado, "PE") == 0);        /* UF maiúscula */
    CHECAR(strcmp(f.inicio->dado.conta.email, "maria@email.com") == 0);

    c = exemplo(PERFIL_CONSUMIDOR, "Joao Lima", "joao", "joao@email.com");
    CHECAR(servico_criar(&f, &c, "senha1234", msg) == RES_OK && c.id == 2);
    c = exemplo(PERFIL_FORNECEDOR, "Ana Costa", "ana", "ana@email.com");
    CHECAR(servico_criar(&f, &c, "senha1234", msg) == RES_OK && c.id == 3);

    /* Conflitos (antigo 409) */
    c = exemplo(PERFIL_CONSUMIDOR, "Outro", "MARIA", "outro@email.com");
    CHECAR(servico_criar(&f, &c, "senha1234", msg) == RES_CONFLITO);   /* usuário repetido */
    c = exemplo(PERFIL_CONSUMIDOR, "Outro", "outro", "MARIA@email.com");
    CHECAR(servico_criar(&f, &c, "senha1234", msg) == RES_CONFLITO);   /* e-mail repetido */
    c = exemplo(PERFIL_ARTESAO, "Outro", "outro", "outro@email.com");
    strcpy(c.perfil.artesao.nome_loja, "LOJA DE MARIA");
    CHECAR(servico_criar(&f, &c, "senha1234", msg) == RES_CONFLITO);   /* loja repetida */

    /* Validações (antigo 400) */
    c = exemplo(PERFIL_CONSUMIDOR, "Outro", "outro", "outro@email.com");
    CHECAR(servico_criar(&f, &c, "curta", msg) == RES_INVALIDO);       /* senha curta */
    strcpy(c.endereco.estado, "ZZ");
    CHECAR(servico_criar(&f, &c, "senha1234", msg) == RES_INVALIDO);   /* UF inválida */
    c = exemplo(PERFIL_ARTESAO, "Outro", "outro", "outro@email.com");
    c.perfil.artesao.categoria_principal[0] = '\0';
    CHECAR(servico_criar(&f, &c, "senha1234", msg) == RES_INVALIDO);   /* sem categoria */
    CHECAR(f.tamanho == 3);   /* nada inválido entrou na fila */

    /* READ com busca binária */
    achado = servico_buscar_id(&f, 2, &passos);
    CHECAR(achado != NULL && strcmp(achado->conta.nome_usuario, "joao") == 0 && passos >= 1);
    CHECAR(servico_buscar_id(&f, 42, NULL) == NULL);
    achado = servico_buscar_nome_usuario(&f, "ANA", NULL);
    CHECAR(achado != NULL && achado->id == 3);
    CHECAR(servico_buscar_nome_usuario(&f, "ninguem", NULL) == NULL);

    /* UPDATE */
    c = *servico_buscar_id(&f, 1, NULL);
    strcpy(c.biografia, "Nova biografia");
    CHECAR(servico_atualizar(&f, 1, &c, "", msg) == RES_OK);
    achado = servico_buscar_id(&f, 1, NULL);
    CHECAR(strcmp(achado->biografia, "Nova biografia") == 0 && achado->atualizado_em != 0);
    CHECAR(servico_login(&f, "maria", "senha1234") != NULL);           /* senha mantida */

    c.tipo = PERFIL_CONSUMIDOR;
    CHECAR(servico_atualizar(&f, 1, &c, "", msg) == RES_INVALIDO);     /* tipo não muda */
    c = *servico_buscar_id(&f, 2, NULL);
    strcpy(c.conta.nome_usuario, "ana");
    CHECAR(servico_atualizar(&f, 2, &c, "", msg) == RES_CONFLITO);     /* usuário de outro */
    c = *servico_buscar_id(&f, 2, NULL);
    CHECAR(servico_atualizar(&f, 2, &c, "novasenha99", msg) == RES_OK);
    CHECAR(servico_login(&f, "joao@email.com", "novasenha99") != NULL);
    CHECAR(servico_atualizar(&f, 77, &c, "", msg) == RES_NAO_ENCONTRADO);

    /* LOGIN */
    CHECAR(servico_login(&f, "maria@email.com", "senha1234") != NULL);
    CHECAR(servico_login(&f, "maria", "errada123") == NULL);
    CHECAR(servico_login(&f, "naoexiste", "senha1234") == NULL);

    /* DELETE */
    CHECAR(servico_excluir(&f, 2, msg) == RES_OK && f.tamanho == 2);
    CHECAR(servico_excluir(&f, 2, msg) == RES_NAO_ENCONTRADO);
    CHECAR(servico_buscar_id(&f, 3, NULL) != NULL);

    /* novo cadastro depois de excluir não reaproveita o ID */
    c = exemplo(PERFIL_CONSUMIDOR, "Bia", "bia", "bia@email.com");
    CHECAR(servico_criar(&f, &c, "senha1234", msg) == RES_OK && c.id == 4);

    fila_liberar(&f);
}

static void testar_ordenacao(void) {
    Fila f;
    Cadastro c;
    Cadastro **v;
    char msg[TAM_MSG];
    const char *nomes[] = { "Carla", "Ana", "Eduardo", "Bruno", "Daniela", "ana" };
    const char *usuarios[] = { "carla", "ana1", "edu", "bruno", "dani", "ana2" };
    char email[64];
    int n, i, ordenado = 1, passos;

    printf("Ordenacao e busca binaria...\n");
    fila_iniciar(&f);
    for (i = 0; i < 6; i++) {
        sprintf(email, "%s@email.com", usuarios[i]);
        c = exemplo(PERFIL_CONSUMIDOR, nomes[i], usuarios[i], email);
        servico_criar(&f, &c, "senha1234", msg);
    }

    v = fila_para_vetor(&f, &n);
    CHECAR(n == 6);
    ordenar(v, n, comparar_por_nome_completo);
    for (i = 1; i < n; i++) {
        if (comparar_por_nome_completo(v[i - 1], v[i]) > 0) ordenado = 0;
    }
    CHECAR(ordenado);
    /* estabilidade: "Ana"(id 2) continua antes de "ana"(id 6) */
    CHECAR(v[0]->id == 2 && v[1]->id == 6);
    /* a fila em si não muda de ordem */
    CHECAR(f.inicio->dado.id == 1 && f.fim->dado.id == 6);

    ordenar(v, n, comparar_por_nome_usuario);
    CHECAR(busca_binaria_nome_usuario(v, n, "edu", &passos) >= 0);
    CHECAR(passos <= 3);                    /* log2(6) arredondado para cima */
    CHECAR(busca_binaria_nome_usuario(v, n, "zeca", NULL) == -1);
    CHECAR(busca_binaria_nome_usuario(v, n, "aaa", NULL) == -1);

    ordenar(v, n, comparar_por_id);
    for (i = 0; i < n; i++) {
        CHECAR(busca_binaria_id(v, n, i + 1, NULL) == i);
    }
    CHECAR(busca_binaria_id(v, n, 0, NULL) == -1);
    CHECAR(busca_binaria_id(v, n, 7, NULL) == -1);
    free(v);

    /* vetor vazio */
    CHECAR(busca_binaria_id(NULL, 0, 1, NULL) == -1);
    fila_liberar(&f);
}

static void testar_arquivo(void) {
    Fila f, lida;
    Cadastro c;
    char msg[TAM_MSG];

    printf("Arquivo (salvar e carregar)...\n");
    fila_iniciar(&f);
    c = exemplo(PERFIL_ARTESAO, "Maria", "maria", "maria@email.com");
    servico_criar(&f, &c, "senha1234", msg);
    c = exemplo(PERFIL_FORNECEDOR, "Ana", "ana", "ana@email.com");
    servico_criar(&f, &c, "senha1234", msg);
    servico_excluir(&f, 1, msg);           /* proximo_id deve continuar 3 */

    CHECAR(arquivo_salvar(&f, ARQ_TESTE) == RES_OK);

    fila_iniciar(&lida);
    CHECAR(arquivo_carregar(&lida, ARQ_TESTE) == RES_OK);
    CHECAR(lida.tamanho == 1 && lida.proximo_id == 3);
    CHECAR(lida.inicio->dado.id == 2 && lida.inicio->dado.tipo == PERFIL_FORNECEDOR);
    CHECAR(strcmp(lida.inicio->dado.perfil.fornecedor.nome_empresa, "Empresa de ana") == 0);
    CHECAR(servico_login(&lida, "ana", "senha1234") != NULL);

    fila_liberar(&f);
    fila_liberar(&lida);
    remove(ARQ_TESTE);

    fila_iniciar(&lida);
    CHECAR(arquivo_carregar(&lida, "arquivo_que_nao_existe.dat") == RES_NAO_ENCONTRADO);
}

int main(void) {
    srand(12345);
    testar_fila();
    testar_validacoes();
    testar_senha();
    testar_servico();
    testar_ordenacao();
    testar_arquivo();

    printf("\n%d de %d verificacoes passaram.\n", total - falhas, total);
    return falhas == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
