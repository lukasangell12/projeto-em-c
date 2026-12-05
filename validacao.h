#ifndef VALIDACAO_H
#define VALIDACAO_H

#include <stddef.h>
#include "resultado.h"

/* ---------- Utilitários de texto ---------- */

/* Remove espaços do começo e do fim (equivale ao trim() do Java) */
void texto_aparar(char *s);

/* 1 se a string é vazia ou só tem espaços (isBlank() do Java) */
int texto_vazio(const char *s);

void texto_minusculo(char *s);
void texto_maiusculo(char *s);

/* Compara sem diferenciar maiúsculas/minúsculas (<0, 0 ou >0) */
int texto_comparar_ci(const char *a, const char *b);

/* Copia com limite de tamanho, sempre terminando com '\0' */
void texto_copiar(char *destino, const char *origem, size_t tam_destino);

/* ---------- Validações (anotações @NotBlank, @Size, @Email do Java) ---------- */

/* Confere se o campo é obrigatório e se respeita o tamanho máximo */
Resultado validar_tamanho(const char *valor, size_t max, int obrigatorio,
                          const char *campo, char *msg);

/* Formato simples de e-mail: algo@dominio.ext, sem espaços */
Resultado validar_email(const char *email, char *msg);

/* Senha com no mínimo 8 caracteres */
Resultado validar_senha(const char *senha, char *msg);

/* Valida o CEP (8 dígitos) e reescreve no formato 00000-000.
 * O buffer cep precisa ter pelo menos 10 posições. */
Resultado normalizar_cep(char *cep, char *msg);

/* Valida a UF contra as 27 siglas do Brasil e deixa em maiúsculas */
Resultado normalizar_uf(char *uf, char *msg);

/* ---------- Senha ---------- */

/* Gera o hash da senha com um "sal" aleatório (saida: TAM_HASH + 1 posições) */
void senha_gerar_hash(const char *senha, char *saida);

/* 1 se a senha confere com o hash salvo */
int senha_conferir(const char *senha, const char *hash_salvo);

#endif
