# get_sys_load() no MINIX 3

Chamada de sistema que retorna o load average (carga média) do sistema.

## Funcionando

![Execução do get_sys_load](https://i.ibb.co/pjSVWgwZ/Captura-de-tela-de-2026-11-23-22-49-05.png)

## Como funciona
1. Programa de usuário chama `_syscall`
2. O PM recebe a mensagem e executa `do_get_sys_load`
3. O valor da carga é devolvido ao programa

# Syscall `get_sys_load()` — MINIX 3.3.0

Implementação de uma nova chamada de sistema (*system call*) no **MINIX 3.3.0** para consultar a carga média (*load average*) de processos da CPU nos últimos 60 segundos.

| Especificação | Detalhe |
| :--- | :--- |
| **Sistema Operacional** | MINIX 3.3.0 (Arquitetura Microkernel) |
| **Servidor Responsável** | Process Manager (`PM`) |
| **Identificador da Syscall** | `PM_GET_SYS_LOAD` (`PM_BASE + 48`) |
| **Assinatura em C** | `double get_sys_load(void);` |

---

## Arquitetura e Fluxo de Execução

Por seguir o modelo **microkernel**, o MINIX 3 isola os serviços do sistema em servidores no espaço de usuário. A chamada `get_sys_load()` atravessa quatro camadas até obter os dados reais do escalonamento:

```text
┌──────────────────────────────────────────────────────────┐
│  Espaço de Usuário (teste_load.c)                        │
│  Chama: double load = get_sys_load();                    │
└────────────────────────────┬─────────────────────────────┘
                             │
                             ▼
┌──────────────────────────────────────────────────────────┐
│  Biblioteca Padrão C (minix/lib/libc/sys/get_sys_load.c) │
│  Monta mensagem IPC e envia via _syscall() ao PM         │
│  Converte o retorno inteiro (x100) para double (/ 100.0) │
└────────────────────────────┬─────────────────────────────┘
                             │
                             ▼
┌──────────────────────────────────────────────────────────┐
│  Process Manager (minix/servers/pm/misc.c)               │
│  Executa do_get_sys_load() e calcula a média de 1 min    │
└────────────────────────────┬─────────────────────────────┘
                             │
                             ▼
┌──────────────────────────────────────────────────────────┐
│  Kernel MINIX                                            │
│  Fornece histórico de carga (sys_getloadinfo) e sys_hz() │
└──────────────────────────────────────────────────────────┘
```

> **Nota técnica:** Como o mecanismo padrão de resposta IPC (`_syscall`) do MINIX retorna um valor inteiro (`int`), o *Process Manager* multiplica a carga média por `100` antes de responder, e a `libc` divide o valor por `100.0` antes de entregá-lo ao programa do usuário.

---

## Arquivos Modificados e Criados

| Arquivo | Camada | Descrição da Alteração |
| :--- | :--- | :--- |
| `minix/include/minix/callnr.h` | Cabeçalho Global | Define `PM_GET_SYS_LOAD` (`PM_BASE + 48`) e atualiza `NR_PM_CALLS` para `49`. |
| `include/unistd.h` | Cabeçalho de Usuário | Declara o protótipo `double get_sys_load(void);`. |
| `minix/servers/pm/proto.h` | Process Manager | Declara o protótipo interno `int do_get_sys_load(void);`. |
| `minix/servers/pm/table.c` | Process Manager | Mapeia `PM_GET_SYS_LOAD` para `do_get_sys_load` na tabela de despacho. |
| `minix/servers/pm/misc.c` | Process Manager | Implementa `do_get_sys_load()` lendo `struct loadinfo` do kernel. |
| `minix/lib/libc/sys/get_sys_load.c` | Biblioteca C (`libc`) | Implementa a interface de usuário via mensagem IPC ao `PM`. |
| `minix/lib/libc/sys/Makefile.inc` | Biblioteca C (`libc`) | Registra `get_sys_load.c` na lista de compilação `SRCS+=`. |
| `teste_load.c` | Aplicação de Teste | Programa em C para validar a leitura da carga em ociosidade e sob estresse. |

---

## Como Recompilar no MINIX 3.3.0

Após aplicar os arquivos na árvore `/usr/src` do MINIX, recompile apenas os módulos alterados e atualize a imagem de inicialização:

```sh
# 1. Instalar cabeçalhos atualizados
cd /usr/src && make includes

# 2. Recompilar e instalar a libc
cd /usr/src/lib/libc && make && make install

# 3. Recompilar e instalar o Process Manager (PM)
cd /usr/src/minix/servers/pm && make && make install

# 4. Atualizar imagem de boot e reiniciar
cd /usr/src/releasetools && make do-hdboot
reboot
```

### Evidência da Compilação e Atualização do Boot

![Compilação do PM e geração da imagem de boot](COLOQUE_O_LINK_DA_PRINT_AQUI)

---

## Execução e Validação

### 1. Compilar e rodar o teste com o sistema ocioso

```sh
clang teste_load.c -o teste_load
./teste_load
```

### 2. Gerar carga de CPU por 10 segundos e medir novamente

```sh
yes > /dev/null &
PID=$!
sleep 10
kill $PID
./teste_load
```

### Evidência da Execução (Ocioso vs. Estresse de CPU)

![Execução do teste mostrando aumento da carga média](COLOQUE_O_LINK_DA_PRINT_AQUI)

---

## Autor

**Antoniel da Silva Alves** — Ciência da Computação (UERN)
