#ifndef CADASTRO_H
#define CADASTRO_H

#include <time.h>

/*
 * Tamanhos máximos dos campos (mesmos limites do @Size/@Column do Java).
 * Cada vetor de char tem +1 posição para o '\0' do final da string.
 */
#define TAM_NOME_COMPLETO 100
#define TAM_NOME_USUARIO   50
#define TAM_EMAIL         100
#define TAM_SENHA_MIN       8
#define TAM_HASH           40

#define TAM_CEP             9   /* formato 00000-000 */
#define TAM_UF              2
#define TAM_CIDADE        100
#define TAM_BAIRRO        100
#define TAM_LOGRADOURO    150
#define TAM_NUMERO         20
#define TAM_COMPLEMENTO   100

#define TAM_NOME_LOJA     120
#define TAM_CATEGORIA     120
#define TAM_PREFERENCIAS  500
#define TAM_NOME_EMPRESA  120
#define TAM_TELEFONE       30
#define TAM_BIOGRAFIA    1000
#define TAM_FOTO_URL      500

/* Tipos de perfil (enum TipoPerfil / TipoCadastro do Java) */
typedef enum {
    PERFIL_ARTESAO    = 1,
    PERFIL_CONSUMIDOR = 2,
    PERFIL_FORNECEDOR = 3
} TipoPerfil;

/* Dados de acesso (classe Usuario do Java) */
typedef struct {
    char nome_completo[TAM_NOME_COMPLETO + 1];
    char nome_usuario[TAM_NOME_USUARIO + 1];
    char email[TAM_EMAIL + 1];
    char senha_hash[TAM_HASH + 1];   /* nunca guardamos a senha pura */
} Conta;

/* Endereço reaproveitado por todos os perfis (classe Endereco do Java) */
typedef struct {
    char cep[TAM_CEP + 1];
    char estado[TAM_UF + 1];
    char cidade[TAM_CIDADE + 1];
    char bairro[TAM_BAIRRO + 1];
    char logradouro[TAM_LOGRADOURO + 1];
    char numero[TAM_NUMERO + 1];
    char complemento[TAM_COMPLEMENTO + 1];   /* opcional */
} Endereco;

/* Dados exclusivos de cada perfil (subclasses Artesao, Consumidor, Fornecedor) */
typedef struct {
    char nome_loja[TAM_NOME_LOJA + 1];
    char categoria_principal[TAM_CATEGORIA + 1];
} DadosArtesao;

typedef struct {
    char preferencias[TAM_PREFERENCIAS + 1];
} DadosConsumidor;

typedef struct {
    char nome_empresa[TAM_NOME_EMPRESA + 1];
    char telefone[TAM_TELEFONE + 1];
} DadosFornecedor;

/*
 * Cadastro completo.
 *
 * No Java, Cadastro era uma classe abstrata e Artesao/Consumidor/Fornecedor
 * herdavam dela. Em C simulamos a herança assim:
 *   - os campos comuns ficam direto na struct;
 *   - o campo "tipo" diz qual perfil é (papel do método abstrato getTipo());
 *   - a union "perfil" guarda os dados específicos. Uma union só armazena
 *     UM dos membros por vez, então um consumidor não tem como carregar
 *     "nome da loja" (no Java isso era checado com rejeitarCampo()).
 */
typedef struct {
    int id;
    TipoPerfil tipo;
    Conta conta;
    Endereco endereco;
    char biografia[TAM_BIOGRAFIA + 1];       /* opcional */
    char foto_perfil_url[TAM_FOTO_URL + 1];  /* opcional */
    time_t criado_em;
    time_t atualizado_em;                    /* 0 = nunca atualizado */
    union {
        DadosArtesao artesao;
        DadosConsumidor consumidor;
        DadosFornecedor fornecedor;
    } perfil;
} Cadastro;

/* Devolve "ARTESAO", "CONSUMIDOR" ou "FORNECEDOR" */
const char *tipo_perfil_nome(TipoPerfil tipo);

/* 1 se o valor é um TipoPerfil válido, 0 caso contrário */
int tipo_perfil_valido(int tipo);

/* Nome que identifica o perfil: loja, empresa ou nome completo (consumidor) */
const char *cadastro_identificacao(const Cadastro *c);

/* Mostra uma linha resumida (para listagens) */
void cadastro_imprimir_resumo(const Cadastro *c);

/* Mostra todos os dados do cadastro */
void cadastro_imprimir(const Cadastro *c);

/* Imprime o cabeçalho da tabela usada por cadastro_imprimir_resumo */
void cadastro_imprimir_cabecalho(void);

#endif
