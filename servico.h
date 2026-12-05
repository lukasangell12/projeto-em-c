#ifndef SERVICO_H
#define SERVICO_H

#include "fila.h"

/*
 * Regras de negócio (CadastroService e CadastroContaService do Java).
 * Este módulo não faz printf nem scanf: só valida, grava e devolve
 * um Resultado com a mensagem de erro em msg.
 */

/* CREATE: valida tudo, gera ID, faz o hash da senha e enfileira */
Resultado servico_criar(Fila *f, Cadastro *novo, const char *senha, char *msg);

/* READ: busca binária por ID ou por nome de usuário (NULL se não achar) */
Cadastro *servico_buscar_id(Fila *f, int id, int *passos);
Cadastro *servico_buscar_nome_usuario(Fila *f, const char *nome, int *passos);

/* UPDATE: substitui os dados do cadastro (o tipo não pode mudar).
 * nova_senha vazia ou NULL mantém a senha atual. */
Resultado servico_atualizar(Fila *f, int id, Cadastro *novos,
                            const char *nova_senha, char *msg);

/* DELETE */
Resultado servico_excluir(Fila *f, int id, char *msg);

/* Login por nome de usuário ou e-mail. Devolve o cadastro ou NULL. */
const Cadastro *servico_login(Fila *f, const char *login, const char *senha);

/* Checagens de unicidade (ignorando o próprio cadastro em edição: id_ignorar) */
int servico_existe_nome_usuario(const Fila *f, const char *nome, int id_ignorar);
int servico_existe_email(const Fila *f, const char *email, int id_ignorar);
int servico_existe_nome_loja(const Fila *f, const char *loja, int id_ignorar);
int servico_existe_nome_empresa(const Fila *f, const char *empresa, int id_ignorar);

#endif
