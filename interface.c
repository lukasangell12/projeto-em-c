#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "interface.h"
#include "arquivo.h"
#include "ordenacao.h"
#include "servico.h"
#include "validacao.h"

/* Tamanho do buffer de leitura do teclado (maior que qualquer campo) */
#define TAM_ENTRADA 2048

/* Contexto usado pelos validadores de unicidade enquanto o usuário digita */
static Fila *fila_atual = NULL;
static int id_em_edicao = 0;    /* 0 = criando; >0 = editando esse ID */
static int fim_da_entrada = 0;  /* 1 quando o teclado/arquivo de entrada acabou (EOF) */

/* ======================= Leitura do teclado ======================= */

/* Lê uma linha inteira (equivale ao scanner.nextLine()). Devolve 0 em EOF. */
static int ler_linha(char *buf, size_t tam) {
    size_t len;

    if (fim_da_entrada || fgets(buf, (int)tam, stdin) == NULL) {
        fim_da_entrada = 1;
        return 0;
    }
    len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[--len] = '\0';
    } else {
        int ch;   /* linha maior que o buffer: descarta o resto */
        while ((ch = getchar()) != '\n' && ch != EOF) { }
    }
    if (len > 0 && buf[len - 1] == '\r') buf[--len] = '\0';   /* Windows */
    return 1;
}

/* Validador: confere (e pode normalizar) o valor digitado */
typedef Resultado (*Validador)(char *valor, char *msg);

/*
 * Pergunta um campo e repete até a resposta ser válida.
 *   max         : tamanho máximo do campo
 *   obrigatorio : 1 se não pode ficar vazio
 *   validar     : validação extra (pode ser NULL)
 *   editar      : 1 = destino já tem o valor atual; Enter mantém e '-' apaga (se opcional)
 * Devolve 0 se a entrada acabou (EOF).
 */
static int perguntar(const char *rotulo, char *destino, size_t max,
                     int obrigatorio, Validador validar, int editar) {
    char buf[TAM_ENTRADA];
    char msg[TAM_MSG];

    for (;;) {
        if (editar) {
            printf("%s [%s]: ", rotulo, destino[0] != '\0' ? destino : "vazio");
        } else {
            printf("%s: ", rotulo);
        }
        fflush(stdout);

        if (!ler_linha(buf, sizeof buf)) return 0;
        texto_aparar(buf);

        if (editar && buf[0] == '\0') return 1;                 /* mantém o atual */
        if (editar && !obrigatorio && strcmp(buf, "-") == 0) {  /* apaga o opcional */
            destino[0] = '\0';
            return 1;
        }
        if (buf[0] == '\0') {
            if (obrigatorio) {
                printf("  ! Campo obrigatorio.\n");
                continue;
            }
            destino[0] = '\0';
            return 1;
        }
        if (validar != NULL && validar(buf, msg) != RES_OK) {
            printf("  ! %s\n", msg);
            continue;
        }
        if (strlen(buf) > max) {
            printf("  ! Maximo de %u caracteres (voce digitou %u).\n",
                   (unsigned)max, (unsigned)strlen(buf));
            continue;
        }
        strcpy(destino, buf);
        return 1;
    }
}

/* Lê um número inteiro. Devolve 0 se a entrada acabou. */
static int ler_inteiro(const char *rotulo, int *valor) {
    char buf[64];
    char *fim;
    long n;

    for (;;) {
        printf("%s: ", rotulo);
        fflush(stdout);
        if (!ler_linha(buf, sizeof buf)) return 0;
        texto_aparar(buf);
        n = strtol(buf, &fim, 10);
        if (buf[0] != '\0' && *fim == '\0' && n >= 0 && n <= 1000000) {
            *valor = (int)n;
            return 1;
        }
        printf("  ! Digite um numero valido.\n");
    }
}

/* Lê a opção de um menu (texto já aparado). Devolve 0 se a entrada acabou. */
static int ler_opcao(char *opcao, size_t tam) {
    printf("Escolha uma opcao: ");
    fflush(stdout);
    if (!ler_linha(opcao, tam)) return 0;
    texto_aparar(opcao);
    return 1;
}

/* ======================= Validadores dos campos ======================= */

static Resultado v_nome_usuario(char *valor, char *msg) {
    if (strchr(valor, ' ') != NULL || strchr(valor, '@') != NULL) {
        snprintf(msg, TAM_MSG, "Nome de usuario nao pode ter espacos nem '@'.");
        return RES_INVALIDO;
    }
    if (servico_existe_nome_usuario(fila_atual, valor, id_em_edicao)) {
        snprintf(msg, TAM_MSG, "O nome de usuario '%s' ja esta em uso.", valor);
        return RES_CONFLITO;
    }
    return RES_OK;
}

static Resultado v_email(char *valor, char *msg) {
    Resultado r;
    texto_minusculo(valor);
    r = validar_email(valor, msg);
    if (r != RES_OK) return r;
    if (servico_existe_email(fila_atual, valor, id_em_edicao)) {
        snprintf(msg, TAM_MSG, "Este e-mail ja esta cadastrado.");
        return RES_CONFLITO;
    }
    return RES_OK;
}

static Resultado v_senha(char *valor, char *msg) { return validar_senha(valor, msg); }
static Resultado v_cep(char *valor, char *msg)   { return normalizar_cep(valor, msg); }
static Resultado v_uf(char *valor, char *msg)    { return normalizar_uf(valor, msg); }

static Resultado v_nome_loja(char *valor, char *msg) {
    if (servico_existe_nome_loja(fila_atual, valor, id_em_edicao)) {
        snprintf(msg, TAM_MSG, "Ja existe um artesao com o nome de loja '%s'.", valor);
        return RES_CONFLITO;
    }
    return RES_OK;
}

static Resultado v_nome_empresa(char *valor, char *msg) {
    if (servico_existe_nome_empresa(fila_atual, valor, id_em_edicao)) {
        snprintf(msg, TAM_MSG, "Ja existe um fornecedor com o nome de empresa '%s'.", valor);
        return RES_CONFLITO;
    }
    return RES_OK;
}

/* ======================= Formulário (3 etapas) ======================= */

/*
 * Preenche os dados do cadastro c (o tipo já deve estar definido).
 * Usado no cadastro novo (editar = 0) e na atualização (editar = 1).
 * Em "senha" fica a senha digitada (vazia = manter a atual, ao editar).
 */
static int preencher_formulario(Cadastro *c, char *senha, int editar) {
    Conta *conta = &c->conta;
    Endereco *e = &c->endereco;

    printf("\n--- ETAPA 1/3: %s DE CONTA (%s) ---\n",
           editar ? "DADOS" : "CRIACAO", tipo_perfil_nome(c->tipo));
    if (!perguntar("Nome completo", conta->nome_completo, TAM_NOME_COMPLETO, 1, NULL, editar)
        || !perguntar("Nome de usuario", conta->nome_usuario, TAM_NOME_USUARIO, 1, v_nome_usuario, editar)
        || !perguntar("E-mail", conta->email, TAM_EMAIL, 1, v_email, editar)) {
        return 0;
    }
    senha[0] = '\0';
    if (!perguntar(editar ? "Nova senha (Enter mantem a atual)" : "Senha (min. 8 caracteres)",
                   senha, TAM_ENTRADA - 1, !editar, v_senha, 0)) {
        return 0;
    }

    printf("\n--- ETAPA 2/3: ENDERECO ---\n");
    if (!perguntar("CEP (ex.: 53000-000)", e->cep, TAM_CEP, 1, v_cep, editar)
        || !perguntar("Estado (UF, ex.: PE)", e->estado, TAM_UF, 1, v_uf, editar)
        || !perguntar("Cidade", e->cidade, TAM_CIDADE, 1, NULL, editar)
        || !perguntar("Bairro", e->bairro, TAM_BAIRRO, 1, NULL, editar)
        || !perguntar("Logradouro (ex.: Rua, Avenida)", e->logradouro, TAM_LOGRADOURO, 1, NULL, editar)
        || !perguntar("Numero", e->numero, TAM_NUMERO, 1, NULL, editar)
        || !perguntar("Complemento (ex.: Bloco A, Apto 505 - opcional)", e->complemento,
                      TAM_COMPLEMENTO, 0, NULL, editar)) {
        return 0;
    }

    printf("\n--- ETAPA 3/3: PERFIL %s ---\n", tipo_perfil_nome(c->tipo));
    switch (c->tipo) {
        case PERFIL_ARTESAO:
            if (!perguntar("Nome da loja", c->perfil.artesao.nome_loja,
                           TAM_NOME_LOJA, 1, v_nome_loja, editar)
                || !perguntar("Categoria principal (ex.: decoracao, bijuterias, lacos)",
                              c->perfil.artesao.categoria_principal, TAM_CATEGORIA, 1, NULL, editar)) {
                return 0;
            }
            break;
        case PERFIL_CONSUMIDOR:
            if (!perguntar("Preferencias de artesanato", c->perfil.consumidor.preferencias,
                           TAM_PREFERENCIAS, 1, NULL, editar)) {
                return 0;
            }
            break;
        case PERFIL_FORNECEDOR:
            if (!perguntar("Nome da empresa / negocio ou marca", c->perfil.fornecedor.nome_empresa,
                           TAM_NOME_EMPRESA, 1, v_nome_empresa, editar)
                || !perguntar("Numero de telefone", c->perfil.fornecedor.telefone,
                              TAM_TELEFONE, 1, NULL, editar)) {
                return 0;
            }
            break;
    }
    return perguntar("Biografia (opcional)", c->biografia, TAM_BIOGRAFIA, 0, NULL, editar)
        && perguntar("Foto de perfil / URL (opcional)", c->foto_perfil_url, TAM_FOTO_URL, 0, NULL, editar);
}

/* ======================= Ações do menu ======================= */

static void salvar(const Fila *f, const char *caminho) {
    if (arquivo_salvar(f, caminho) != RES_OK) {
        printf("  ! Aviso: nao foi possivel gravar '%s'.\n", caminho);
    }
}

/* Opção 1 */
static void acao_login(Fila *f) {
    char login[TAM_ENTRADA], senha[TAM_ENTRADA];
    const Cadastro *c;

    printf("\n--- ENTRAR NO ARTLYS ---\n");
    printf("Nome de usuario ou e-mail: ");
    fflush(stdout);
    if (!ler_linha(login, sizeof login)) return;
    printf("Senha: ");
    fflush(stdout);
    if (!ler_linha(senha, sizeof senha)) return;
    texto_aparar(login);
    texto_aparar(senha);

    c = servico_login(f, login, senha);
    if (c == NULL) {
        printf("Usuario ou senha incorretos.\n");
        return;
    }
    printf("\nBem-vindo(a), %s!\n", c->conta.nome_completo);
    cadastro_imprimir(c);
}

/* Opção 2 */
static void acao_novo_cadastro(Fila *f, const char *caminho) {
    char opcao[16], senha[TAM_ENTRADA], msg[TAM_MSG];
    Cadastro novo;

    for (;;) {
        printf("\n---------------------------------------------\n");
        printf("          ESCOLHA O TIPO DE CADASTRO\n");
        printf("1 - Artesao\n2 - Consumidor\n3 - Fornecedor\n0 - Voltar\n");
        if (!ler_opcao(opcao, sizeof opcao)) return;
        if (strcmp(opcao, "0") == 0) {
            printf("Voltando ao menu principal...\n");
            return;
        }
        if (strcmp(opcao, "1") == 0 || strcmp(opcao, "2") == 0 || strcmp(opcao, "3") == 0) break;
        printf("Opcao invalida! Digite 1, 2, 3 ou 0.\n");
    }

    memset(&novo, 0, sizeof novo);   /* todos os campos começam vazios */
    novo.tipo = (TipoPerfil)(opcao[0] - '0');
    id_em_edicao = 0;

    if (!preencher_formulario(&novo, senha, 0)) return;

    if (servico_criar(f, &novo, senha, msg) != RES_OK) {
        printf("Falha ao concluir o cadastro: %s\n", msg);
        return;
    }
    memset(senha, 0, sizeof senha);   /* apaga a senha pura da memória */
    salvar(f, caminho);
    printf("\nPerfil salvo com sucesso! ID do cadastro: %d\n", novo.id);
}

/* Pergunta um filtro de tipo: 0 = todos */
static int ler_filtro_tipo(int *tipo) {
    for (;;) {
        printf("Filtrar por tipo? 0-Todos  1-Artesao  2-Consumidor  3-Fornecedor\n");
        if (!ler_inteiro("Tipo", tipo)) return 0;
        if (*tipo >= 0 && *tipo <= 3) return 1;
        printf("  ! Opcao invalida.\n");
    }
}

/* Opção 3: percorre a fila do início ao fim (ordem de chegada) */
static void acao_listar_fila(Fila *f) {
    const No *no;
    int tipo, mostrados = 0;

    if (fila_vazia(f)) {
        printf("\nNenhum cadastro salvo ainda.\n");
        return;
    }
    if (!ler_filtro_tipo(&tipo)) return;

    printf("\n--- CADASTROS NA FILA (ordem de chegada) ---\n");
    cadastro_imprimir_cabecalho();
    for (no = f->inicio; no != NULL; no = no->proximo) {
        if (tipo == 0 || (int)no->dado.tipo == tipo) {
            cadastro_imprimir_resumo(&no->dado);
            mostrados++;
        }
    }
    printf("Total: %d de %d cadastro(s).\n", mostrados, f->tamanho);
}

/* Opção 4 */
static void acao_listar_ordenado(Fila *f) {
    char opcao[16];
    Comparador criterio = NULL;
    const char *descricao = "";
    Cadastro **v;
    int n, i;

    if (fila_vazia(f)) {
        printf("\nNenhum cadastro salvo ainda.\n");
        return;
    }
    for (;;) {
        printf("\n--- ORDENAR CADASTROS (Insertion Sort) ---\n");
        printf("1 - Por ID\n2 - Por nome completo (A-Z)\n3 - Por nome de usuario (A-Z)\n"
               "4 - Por tipo de perfil\n5 - Por UF e cidade\n0 - Voltar\n");
        if (!ler_opcao(opcao, sizeof opcao)) return;
        if (strcmp(opcao, "0") == 0) return;
        if (strcmp(opcao, "1") == 0) { criterio = comparar_por_id; descricao = "ID"; }
        else if (strcmp(opcao, "2") == 0) { criterio = comparar_por_nome_completo; descricao = "nome completo"; }
        else if (strcmp(opcao, "3") == 0) { criterio = comparar_por_nome_usuario; descricao = "nome de usuario"; }
        else if (strcmp(opcao, "4") == 0) { criterio = comparar_por_tipo; descricao = "tipo de perfil"; }
        else if (strcmp(opcao, "5") == 0) { criterio = comparar_por_cidade; descricao = "UF e cidade"; }
        if (criterio != NULL) break;
        printf("Opcao invalida.\n");
    }

    v = fila_para_vetor(f, &n);
    if (v == NULL) {
        printf("  ! Memoria insuficiente.\n");
        return;
    }
    ordenar(v, n, criterio);

    printf("\n--- CADASTROS ORDENADOS POR %s ---\n", descricao);
    cadastro_imprimir_cabecalho();
    for (i = 0; i < n; i++) cadastro_imprimir_resumo(v[i]);
    printf("Total: %d cadastro(s). (A ordem da fila nao foi alterada.)\n", n);
    free(v);
}

/* Opção 5 */
static void acao_buscar(Fila *f) {
    char opcao[16], nome[TAM_ENTRADA];
    Cadastro *achado = NULL;
    int id, passos = 0;

    if (fila_vazia(f)) {
        printf("\nNenhum cadastro salvo ainda.\n");
        return;
    }
    for (;;) {
        printf("\n--- BUSCAR CADASTRO (busca binaria) ---\n");
        printf("1 - Por ID\n2 - Por nome de usuario\n0 - Voltar\n");
        if (!ler_opcao(opcao, sizeof opcao)) return;
        if (strcmp(opcao, "0") == 0) return;
        if (strcmp(opcao, "1") == 0 || strcmp(opcao, "2") == 0) break;
        printf("Opcao invalida.\n");
    }

    if (opcao[0] == '1') {
        if (!ler_inteiro("ID", &id)) return;
        achado = servico_buscar_id(f, id, &passos);
    } else {
        printf("Nome de usuario: ");
        fflush(stdout);
        if (!ler_linha(nome, sizeof nome)) return;
        texto_aparar(nome);
        achado = servico_buscar_nome_usuario(f, nome, &passos);
    }

    if (achado == NULL) {
        printf("\nCadastro nao encontrado (%d comparacao(oes) em %d cadastro(s)).\n",
               passos, f->tamanho);
        return;
    }
    printf("\nEncontrado com %d comparacao(oes) em %d cadastro(s).\n", passos, f->tamanho);
    cadastro_imprimir(achado);
}

/* Opção 6 */
static void acao_atualizar(Fila *f, const char *caminho) {
    char senha[TAM_ENTRADA], msg[TAM_MSG];
    Cadastro *atual, novos;
    int id;

    if (fila_vazia(f)) {
        printf("\nNenhum cadastro salvo ainda.\n");
        return;
    }
    printf("\n--- ATUALIZAR CADASTRO ---\n");
    if (!ler_inteiro("ID do cadastro", &id)) return;

    atual = servico_buscar_id(f, id, NULL);
    if (atual == NULL) {
        printf("Cadastro %d nao encontrado.\n", id);
        return;
    }
    cadastro_imprimir(atual);
    printf("\nEnter mantem o valor atual. Digite '-' para apagar um campo opcional.\n");
    printf("O tipo do perfil (%s) nao pode ser alterado.\n", tipo_perfil_nome(atual->tipo));

    novos = *atual;            /* começa com uma cópia dos dados atuais */
    id_em_edicao = id;
    if (!preencher_formulario(&novos, senha, 1)) return;

    if (servico_atualizar(f, id, &novos, senha, msg) != RES_OK) {
        printf("Falha ao atualizar: %s\n", msg);
        return;
    }
    memset(senha, 0, sizeof senha);
    salvar(f, caminho);
    printf("\nCadastro %d atualizado com sucesso!\n", id);
}

/* Opção 7 */
static void acao_excluir(Fila *f, const char *caminho) {
    char resposta[16], msg[TAM_MSG];
    Cadastro *alvo;
    int id;

    if (fila_vazia(f)) {
        printf("\nNenhum cadastro salvo ainda.\n");
        return;
    }
    printf("\n--- EXCLUIR CADASTRO ---\n");
    if (!ler_inteiro("ID do cadastro", &id)) return;

    alvo = servico_buscar_id(f, id, NULL);
    if (alvo == NULL) {
        printf("Cadastro %d nao encontrado.\n", id);
        return;
    }
    cadastro_imprimir_cabecalho();
    cadastro_imprimir_resumo(alvo);
    printf("Confirma a exclusao? (s/N): ");
    fflush(stdout);
    if (!ler_linha(resposta, sizeof resposta)) return;
    texto_aparar(resposta);
    if (resposta[0] != 's' && resposta[0] != 'S') {
        printf("Exclusao cancelada.\n");
        return;
    }

    if (servico_excluir(f, id, msg) != RES_OK) {
        printf("Falha ao excluir: %s\n", msg);
        return;
    }
    salvar(f, caminho);
    printf("Cadastro %d excluido.\n", id);
}

/* ======================= Menu principal ======================= */

void interface_executar(Fila *f, const char *caminho_arquivo) {
    char opcao[16];

    fila_atual = f;

    for (;;) {
        printf("\n==============================\n");
        printf("        ENTRAR NO ARTLYS\n");
        printf("==============================\n");
        printf("1 - Entrar (Login)\n");
        printf("2 - Crie sua conta (Novo cadastro)\n");
        printf("3 - Listar cadastros (ordem da fila)\n");
        printf("4 - Listar cadastros ordenados\n");
        printf("5 - Buscar cadastro\n");
        printf("6 - Atualizar cadastro\n");
        printf("7 - Excluir cadastro\n");
        printf("0 - Sair\n");
        printf("Cadastros na fila: %d\n", f->tamanho);

        if (!ler_opcao(opcao, sizeof opcao)) break;

        if (strcmp(opcao, "1") == 0)      acao_login(f);
        else if (strcmp(opcao, "2") == 0) acao_novo_cadastro(f, caminho_arquivo);
        else if (strcmp(opcao, "3") == 0) acao_listar_fila(f);
        else if (strcmp(opcao, "4") == 0) acao_listar_ordenado(f);
        else if (strcmp(opcao, "5") == 0) acao_buscar(f);
        else if (strcmp(opcao, "6") == 0) acao_atualizar(f, caminho_arquivo);
        else if (strcmp(opcao, "7") == 0) acao_excluir(f, caminho_arquivo);
        else if (strcmp(opcao, "0") == 0) break;
        else printf("Opcao invalida. Tente novamente.\n");

        if (fim_da_entrada) break;
    }

    salvar(f, caminho_arquivo);
    printf("\nEncerrando aplicacao...\n");
}
