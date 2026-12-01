# get_sys_load() no MINIX 3

Chamada de sistema que retorna o load average (carga média) do sistema.

## Funcionando

![Execução do get_sys_load](https://i.ibb.co/pjSVWgwZ/Captura-de-tela-de-2026-11-23-22-49-05.png)

## Como funciona
1. Programa de usuário chama `_syscall`
2. O PM recebe a mensagem e executa `do_get_sys_load`
3. O valor da carga é devolvido ao programa

# Syscall `get_sys_load()` — MINIX 3.3.0

Implementação de uma chamada de sistema (*system call*) no **MINIX 3.3.0** para consultar a carga média (*load average*) do sistema no último minuto.

## Arquitetura da Chamada

Na arquitetura **microkernel** do MINIX 3, o programa do usuário não acessa o kernel diretamente; a requisição atravessa as seguintes camadas:

```text
Programa do Usuário (teste_load.c)
        │
        ▼  get_sys_load()
Biblioteca Padrão C (libc/sys/get_sys_load.c)
        │
        ▼  _syscall(PM_PROC_NR, PM_GET_SYS_LOAD, &m)
Process Manager (servers/pm/misc.c -> do_get_sys_load)
        │
        ▼  sys_getloadinfo() + sys_hz()
Kernel MINIX (histórico de processos na fila de execução)
```

## Arquivos Modificados e Criados

* `minix/include/minix/callnr.h`: registro da constante `PM_GET_SYS_LOAD` (`PM_BASE + 48`) e atualização de `NR_PM_CALLS` para `49`.
* `include/unistd.h`: declaração do protótipo `double get_sys_load(void);` para espaço de usuário.
* `minix/servers/pm/proto.h`: protótipo interno `int do_get_sys_load(void);`.
* `minix/servers/pm/table.c`: mapeamento da chamada `PM_GET_SYS_LOAD` para `do_get_sys_load` na tabela do Process Manager.
* `minix/servers/pm/misc.c`: implementação de `do_get_sys_load()`, que consulta `struct loadinfo` no kernel e calcula a carga média nos últimos 60 segundos.
* `minix/lib/libc/sys/get_sys_load.c`: função de interface na `libc` que envia a mensagem IPC ao PM e converte o retorno inteiro para `double`.
* `minix/lib/libc/sys/Makefile.inc`: inclusão de `get_sys_load.c` na compilação da `libc`.
* `teste_load.c`: programa em C para validação da syscall em ociosidade e sob carga de CPU.

## Compilação e Execução no MINIX

```sh
clang teste_load.c -o teste_load
./teste_load
```

Teste gerando estresse de CPU por 10 segundos:

```sh
yes > /dev/null &
PID=$!
sleep 10
kill $PID
./teste_load
```

## Evidência de Execução

![Teste da syscall get_sys_load](teste_execucao.png)
