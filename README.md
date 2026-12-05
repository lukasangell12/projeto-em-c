# ArtLys em C — Módulo de Cadastro

Versão em **C (C99)** do módulo de cadastro do ArtLys, migrada do backend Java/Spring Boot.
É um programa de terminal com o mesmo fluxo do menu Java (cadastro em 3 etapas para
Artesão, Consumidor e Fornecedor, mais login), agora com os dados guardados em uma
**fila encadeada de structs**, **CRUD completo**, **ordenação** e **busca binária**.

## Como compilar e executar

Não precisa de nenhuma biblioteca externa, só de um compilador C.

**Linux / macOS / WSL**
```bash
make          # compila e gera ./artilys
./artilys     # executa
make test     # roda os testes automáticos
```

**Windows (MinGW / Code::Blocks / Dev-C++)**: no terminal, dentro da pasta do projeto:
```bash
gcc -std=c99 -Wall -Iinclude src/*.c -o artilys.exe
artilys.exe
```
No Code::Blocks: crie um projeto "Console application" em C, adicione todos os arquivos de
`src/` e `include/` e, em *Build options → Search directories*, adicione a pasta `include`.

Os cadastros ficam salvos no arquivo `artilys.dat`, na pasta em que o programa é executado.

## Estrutura do projeto

```
artilys-c/
├── include/            # .h  -> declarações (o "contrato" de cada módulo)
│   ├── cadastro.h      # structs Cadastro, Conta, Endereco e dados de cada perfil
│   ├── fila.h          # estrutura de dados Fila
│   ├── ordenacao.h     # Insertion Sort e busca binária
│   ├── servico.h       # regras de negócio (CRUD e login)
│   ├── validacao.h     # validações de texto, CEP, UF, e-mail e senha
│   ├── arquivo.h       # salvar/carregar em disco
│   ├── interface.h     # menus
│   └── resultado.h     # códigos de erro (substituem as exceções)
├── src/                # .c  -> implementações
│   ├── main.c
│   ├── cadastro.c  fila.c  ordenacao.c  servico.c
│   ├── validacao.c  arquivo.c  interface.c
├── tests/testes.c      # 93 verificações automáticas
└── Makefile
```

As camadas seguem a mesma ideia do Java (`controller → service → repository → domain`):

| Java (Spring Boot)                         | C                          |
|--------------------------------------------|----------------------------|
| `ArtilysApplication` (menu com `Scanner`)  | `interface.c` + `main.c`   |
| `CadastroService`, `CadastroContaService`  | `servico.c`                |
| Repositórios JPA + banco H2/SQL Server     | `fila.c` + `arquivo.c`     |
| `domain/` (entidades)                      | `cadastro.h` / `cadastro.c`|
| `@NotBlank`, `@Size`, `@Email`             | `validacao.c`              |
| `exception/` (`ApiException` e filhas)     | `resultado.h` (enum `Resultado`) |

## Como cada critério de avaliação é atendido

### 1. Organização e estruturação
Um par `.h`/`.c` por responsabilidade. O `servico.c` não faz `printf`/`scanf` (só regras),
e a `interface.c` não conhece a fila por dentro (só chama o serviço). Compila sem nenhum
aviso com `-Wall -Wextra -pedantic`, e os testes cobrem todos os módulos menos o menu.

### 2. Cadastro com estrutura de fila usando struct (`fila.h` / `fila.c`)
```c
typedef struct No { Cadastro dado; struct No *proximo; } No;
typedef struct { No *inicio; No *fim; int tamanho; int proximo_id; } Fila;
```
- `fila_enfileirar`: todo novo cadastro entra no **fim** (ordem de chegada).
- `fila_desenfileirar`: remove do **início** (FIFO).
- `fila_remover_id`: exclui um cadastro do meio usando **só as operações da fila**:
  desenfileira cada elemento e enfileira de novo, pulando o que deve sair. Depois de uma
  volta completa, a ordem dos outros continua a mesma.
- Alocação dinâmica com `malloc`/`free`, sem limite fixo de cadastros (verificado com Valgrind:
  nenhum vazamento de memória).

### 3. CRUD (`servico.c`)
| Operação | Menu | Função |
|---|---|---|
| **C**reate | 2 - Crie sua conta | `servico_criar` |
| **R**ead   | 3 - Listar, 4 - Ordenados, 5 - Buscar | `servico_buscar_id`, `servico_buscar_nome_usuario` |
| **U**pdate | 6 - Atualizar | `servico_atualizar` |
| **D**elete | 7 - Excluir | `servico_excluir` |

As regras de negócio do Java foram mantidas:
- nome de usuário e e-mail únicos; nome da loja (artesão) e nome da empresa (fornecedor)
  únicos, sem diferenciar maiúsculas/minúsculas;
- o tipo do cadastro não pode ser alterado depois de criado;
- artesão exige loja e categoria; consumidor exige preferências; fornecedor exige empresa e telefone;
- UF validada contra as 27 siglas; CEP com 8 dígitos, gravado como `00000-000`;
- e-mail gravado em minúsculas; senha com no mínimo 8 caracteres e guardada só como hash.

### 4. Ordenação (`ordenacao.c`)
**Insertion Sort**, implementado à mão, com critério escolhido por **ponteiro para função**
(`Comparador`): por ID, nome completo, nome de usuário, tipo de perfil ou UF/cidade.
- Ele ordena um **vetor de ponteiros** para os cadastros, então a fila mantém a ordem de chegada.
- É **estável**: em caso de empate, quem chegou antes continua antes.

### 5. Busca binária (`ordenacao.c`)
`busca_binaria_id` e `busca_binaria_nome_usuario` cortam o intervalo pela metade a cada passo
(O(log n)). O vetor é ordenado pelo mesmo critério antes da busca (pré-condição). O menu mostra
quantas comparações foram feitas, por exemplo "Encontrado com 2 comparação(ões) em 3 cadastro(s)".
O login por nome de usuário também usa a busca binária.

## Orientação a objetos → C

C não tem classes, então os conceitos do Java foram simulados assim:

| Java | C |
|---|---|
| Classe abstrata `Cadastro` + herança (`Artesao`, `Consumidor`, `Fornecedor`) | `struct Cadastro` com os campos comuns + `union perfil` com os dados de cada tipo |
| Método abstrato `getTipo()` | campo `tipo` (`enum TipoPerfil`) |
| Polimorfismo | `switch (c->tipo)` em `cadastro_identificacao()` e `cadastro_imprimir()` |
| `rejeitarCampo()` (campo de outro perfil) | desnecessário: a `union` só guarda os dados de um perfil por vez |
| Exceções (`throw`) | funções devolvem `Resultado` e escrevem a mensagem em `msg` |
| Garbage collector | `malloc` no `fila_enfileirar` e `free` no `fila_desenfileirar`/`fila_liberar` |

## Diferenças em relação à versão Java

- **Sem API REST, Spring e banco SQL**: o escopo desta versão é o programa de terminal.
  O front-end (Axios) não se conecta a ela.
- **Cadastro gravado de uma vez só**: no Java a conta (etapa 1) era salva mesmo que a etapa 3
  falhasse. Aqui nada é gravado até as 3 etapas estarem válidas.
- **Campo inválido pede de novo**: em vez de abortar o cadastro inteiro, o programa repete só a
  pergunta que estava errada.
- **Login funcional**: no Java a opção 1 só exibia o que foi digitado; aqui ela confere a senha.
- **Hash de senha**: o Java usava BCrypt (Spring Security). Como C não tem isso na biblioteca padrão,
  foi usado FNV-1a com sal aleatório e 10.000 rodadas. **Serve para fins didáticos**; em um sistema
  real o certo é usar bcrypt/argon2 (por exemplo, a biblioteca libsodium).
- **Arquivo binário**: `artilys.dat` grava as structs direto com `fwrite`, então só deve ser lido
  por um programa compilado no mesmo sistema operacional.
- A senha aparece na tela enquanto é digitada (ocultar exige funções diferentes no Windows e no Linux).
