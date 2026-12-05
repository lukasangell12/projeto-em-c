#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "validacao.h"
#include "cadastro.h"

/* ---------- Utilitários de texto ---------- */

void texto_aparar(char *s) {
    size_t inicio = 0, fim = strlen(s);

    while (s[inicio] != '\0' && isspace((unsigned char)s[inicio])) inicio++;
    while (fim > inicio && isspace((unsigned char)s[fim - 1])) fim--;

    memmove(s, s + inicio, fim - inicio);
    s[fim - inicio] = '\0';
}

int texto_vazio(const char *s) {
    for (; *s != '\0'; s++) {
        if (!isspace((unsigned char)*s)) return 0;
    }
    return 1;
}

void texto_minusculo(char *s) {
    for (; *s != '\0'; s++) *s = (char)tolower((unsigned char)*s);
}

void texto_maiusculo(char *s) {
    for (; *s != '\0'; s++) *s = (char)toupper((unsigned char)*s);
}

int texto_comparar_ci(const char *a, const char *b) {
    int ca, cb;
    do {
        ca = tolower((unsigned char)*a++);
        cb = tolower((unsigned char)*b++);
    } while (ca == cb && ca != '\0');
    return ca - cb;
}

void texto_copiar(char *destino, const char *origem, size_t tam_destino) {
    if (tam_destino == 0) return;
    strncpy(destino, origem, tam_destino - 1);
    destino[tam_destino - 1] = '\0';
}

/* ---------- Validações ---------- */

Resultado validar_tamanho(const char *valor, size_t max, int obrigatorio,
                          const char *campo, char *msg) {
    if (obrigatorio && texto_vazio(valor)) {
        snprintf(msg, TAM_MSG, "%s e obrigatorio.", campo);
        return RES_INVALIDO;
    }
    if (strlen(valor) > max) {
        snprintf(msg, TAM_MSG, "%s deve ter no maximo %u caracteres.", campo, (unsigned)max);
        return RES_INVALIDO;
    }
    return RES_OK;
}

Resultado validar_email(const char *email, char *msg) {
    const char *arroba = strchr(email, '@');
    const char *ponto;
    const char *p;

    for (p = email; *p != '\0'; p++) {
        if (isspace((unsigned char)*p)) {
            snprintf(msg, TAM_MSG, "E-mail invalido: nao pode ter espacos.");
            return RES_INVALIDO;
        }
    }
    /* precisa de exatamente um @, com texto antes e depois */
    if (arroba == NULL || arroba == email || strchr(arroba + 1, '@') != NULL) {
        snprintf(msg, TAM_MSG, "E-mail invalido (ex.: maria@email.com).");
        return RES_INVALIDO;
    }
    /* o domínio precisa de um ponto que não esteja colado no @ nem no final */
    ponto = strrchr(arroba, '.');
    if (ponto == NULL || ponto == arroba + 1 || ponto[1] == '\0') {
        snprintf(msg, TAM_MSG, "E-mail invalido (ex.: maria@email.com).");
        return RES_INVALIDO;
    }
    return RES_OK;
}

Resultado validar_senha(const char *senha, char *msg) {
    if (strlen(senha) < TAM_SENHA_MIN) {
        snprintf(msg, TAM_MSG, "A senha deve ter no minimo %d caracteres.", TAM_SENHA_MIN);
        return RES_INVALIDO;
    }
    return RES_OK;
}

Resultado normalizar_cep(char *cep, char *msg) {
    char digitos[9];
    int qtd = 0;
    const char *p;

    for (p = cep; *p != '\0'; p++) {
        if (isdigit((unsigned char)*p)) {
            if (qtd == 8) { qtd++; break; }   /* mais de 8 dígitos */
            digitos[qtd++] = *p;
        }
    }
    if (qtd != 8) {
        snprintf(msg, TAM_MSG, "CEP invalido: informe 8 digitos (ex.: 53000-000).");
        return RES_INVALIDO;
    }
    /* grava no formato 00000-000 */
    memcpy(cep, digitos, 5);
    cep[5] = '-';
    memcpy(cep + 6, digitos + 5, 3);
    cep[9] = '\0';
    return RES_OK;
}

Resultado normalizar_uf(char *uf, char *msg) {
    static const char *UFS[] = {
        "AC", "AL", "AP", "AM", "BA", "CE", "DF", "ES", "GO", "MA", "MT", "MS", "MG", "PA",
        "PB", "PR", "PE", "PI", "RJ", "RN", "RS", "RO", "RR", "SC", "SP", "SE", "TO"
    };
    size_t i;
    char original[TAM_MSG / 2];

    texto_copiar(original, uf, sizeof original);
    texto_aparar(uf);
    texto_maiusculo(uf);
    for (i = 0; i < sizeof UFS / sizeof UFS[0]; i++) {
        if (strcmp(uf, UFS[i]) == 0) return RES_OK;
    }
    snprintf(msg, TAM_MSG, "UF invalida: '%s'.", original);
    return RES_INVALIDO;
}

/* ---------- Senha ----------
 *
 * O Java usava BCrypt (biblioteca do Spring Security). C não tem isso na
 * biblioteca padrão, então usamos FNV-1a de 64 bits repetido várias vezes,
 * com um "sal" aleatório por usuário. Assim a senha pura nunca é gravada e
 * duas senhas iguais geram hashes diferentes.
 * ATENÇÃO: serve para fins didáticos. Em produção use bcrypt/argon2
 * (por exemplo, a biblioteca libsodium).
 */

#define RODADAS_HASH 10000

static unsigned long long fnv1a(unsigned long long h, const unsigned char *dados, size_t n) {
    size_t i;
    for (i = 0; i < n; i++) {
        h ^= dados[i];
        h *= 1099511628211ULL;      /* primo FNV de 64 bits */
    }
    return h;
}

static unsigned long long calcular_hash(unsigned long sal, const char *senha) {
    unsigned long long h = 14695981039346656037ULL;   /* valor inicial FNV */
    unsigned char bytes_sal[4];
    int i;

    bytes_sal[0] = (unsigned char)(sal >> 24);
    bytes_sal[1] = (unsigned char)(sal >> 16);
    bytes_sal[2] = (unsigned char)(sal >> 8);
    bytes_sal[3] = (unsigned char)sal;

    for (i = 0; i < RODADAS_HASH; i++) {
        h = fnv1a(h, bytes_sal, sizeof bytes_sal);
        h = fnv1a(h, (const unsigned char *)senha, strlen(senha));
    }
    return h;
}

void senha_gerar_hash(const char *senha, char *saida) {
    /* rand() pode devolver só 15 bits, então juntamos duas chamadas */
    unsigned long sal = (((unsigned long)rand() << 16) ^ (unsigned long)rand()) & 0xFFFFFFFFUL;
    snprintf(saida, TAM_HASH + 1, "%08lx$%016llx", sal, calcular_hash(sal, senha));
}

int senha_conferir(const char *senha, const char *hash_salvo) {
    unsigned long sal;
    char calculado[TAM_HASH + 1];

    if (sscanf(hash_salvo, "%8lx$", &sal) != 1) return 0;
    snprintf(calculado, sizeof calculado, "%08lx$%016llx", sal, calcular_hash(sal, senha));
    return strcmp(calculado, hash_salvo) == 0;
}
