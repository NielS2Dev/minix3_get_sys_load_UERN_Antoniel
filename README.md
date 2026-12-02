# System Call `get_sys_load()` no MINIX 3.3.0

[![Demonstração da System Call get_sys_load() no MINIX 3.3.0](https://img.youtube.com/vi/dO5Bearb3hI/hqdefault.jpg)](https://youtu.be/dO5Bearb3hI)

> **Vídeo de demonstração:** [Assista à explicação e execução ao vivo no YouTube](https://youtu.be/dO5Bearb3hI) *(clique na imagem acima ou no link)*

Neste projeto da disciplina de Sistemas Operacionais, escolhi implementar a chamada de sistema (*system call*) `get_sys_load()` no **MINIX 3.3.0** para consultar a carga média (*load average*) da CPU no último minuto. Optei pela versão 3.3.0 por ser a mais recente do sistema e permitir trabalhar na prática com a comunicação entre camadas da sua arquitetura **microkernel**.

---

## Ambiente de Desenvolvimento

Inicialmente tentei configurar tudo direto no VirtualBox do meu Linux (Zorin OS), mas enfrentei instabilidades no ambiente da máquina virtual que travaram o andamento. Para não perder tempo, montei a VM no VirtualBox do Windows usando a imagem oficial `minix_R3.3.0-588a35b.iso`.

![Máquina Virtual configurada no VirtualBox](https://i.ibb.co/pjSVWgwZ/Captura-de-tela-de-2026-11-23-22-49-05.png)

Como o console padrão do VirtualBox não permite copiar e colar comandos — e digitar trechos de código do sistema na mão aumentava muito o risco de erro —, configurei o redirecionamento de portas na rede NAT (`2222` no hospedeiro para `22` no MINIX) e passei a trabalhar via **SSH pelo PuTTY**.

![Configuração de redirecionamento de porta SSH 2222 no VirtualBox](https://i.ibb.co/SXJ2V0NW/conf-ssh-virtual-box.png)

---

## Como a Syscall Funciona

Por seguir o modelo **microkernel**, o MINIX 3 isola os serviços do sistema em servidores no espaço de usuário. Por isso, a chamada atravessa três camadas até buscar os dados reais no kernel:

1. **Identificação e Cabeçalhos (`callnr.h` e `unistd.h`):** Registrei a constante `PM_GET_SYS_LOAD` como `PM_BASE + 48` e atualizei o contador `NR_PM_CALLS` para `49` (no MINIX 3.3.0 os índices de `0` a `47` já vêm ocupados). Também declarei `double get_sys_load(void);` no `unistd.h`.
2. **Ponte na Biblioteca C (`libc/sys/get_sys_load.c` e `Makefile.inc`):** Criei a função `get_sys_load()`, que monta uma estrutura de mensagem IPC (`message m`) e dispara `_syscall()` enviando o pedido para o servidor *Process Manager* (`PM`).
3. **Cálculo no Process Manager (`servers/pm/table.c`, `proto.h` e `misc.c`):** Liguei o índice `48` na `table.c` à função `do_get_sys_load()`, implementada no `misc.c`. Lá dentro, ela consulta as rotinas internas do kernel `sys_getloadinfo()` e `sys_hz()` para calcular a média de processos na fila nos últimos 60 segundos.

> **Detalhe que precisei resolver no código:** Como o retorno padrão de uma `_syscall()` no MINIX devolve um número inteiro (`int`), no *Process Manager* eu multiplico a carga média por `100` antes de responder, e na `libc` divido por `100.0` para entregar um `double` ao programa do usuário.

### Código em C (`libc` e `Process Manager`)

![Código em C da libc e do Process Manager](https://i.ibb.co/F4jcD6JB/c-digo-em-C-da-libc-e-do-Process-Manager.png)

### Arquivos Modificados e Criados

Para manter o repositório limpo sem subir o `/usr/src` inteiro do sistema, isolei apenas os **8 arquivos** alterados ou criados neste projeto:

* `minix/include/minix/callnr.h` — Registro de `PM_GET_SYS_LOAD` (`PM_BASE + 48`) e `NR_PM_CALLS = 49`.
* `include/unistd.h` — Protótipo `double get_sys_load(void);` acessível para programas em C.
* `minix/servers/pm/proto.h` — Declaração interna `int do_get_sys_load(void);`.
* `minix/servers/pm/table.c` — Mapeamento da posição `48` para `do_get_sys_load`.
* `minix/servers/pm/misc.c` — Implementação do cálculo da carga média usando `sys_getloadinfo()` e `sys_hz()`.
* `minix/lib/libc/sys/get_sys_load.c` — Função em espaço de usuário que envia a mensagem IPC ao `PM`.
* `minix/lib/libc/sys/Makefile.inc` — Inclusão de `get_sys_load.c` na compilação da `libc`.
* `teste_load.c` — Programa de teste criado para validar a chamada.

![Pasta com os 8 arquivos isolados para o GitHub](https://i.ibb.co/qM9YJZyb/pasta-com-os-8-arquivos-isolados-para-o-Git-Hub.png)

---

## Compilação, Dificuldades e Backup da VM

Depois de editar os arquivos em `/usr/src`, executei a recompilação apenas dos módulos afetados e atualizei a imagem de boot:

```sh
cd /usr/src && make includes
cd /usr/src/lib/libc && make && make install
cd /usr/src/minix/servers/pm && make && make install
cd /usr/src/releasetools && make do-hdboot
reboot
```

Durante essa etapa enfrentei alguns contratempos:
* **Avisos em rosa na `libc`:** Ao compilar a `libc`, surgiram vários *warnings* em rosa de códigos antigos do próprio MINIX, mas nenhum erro fatal (`error:`).
* **`cc: not found`:** Ao tentar compilar o programa de teste com `cc`, descobri que o compilador nativo do MINIX 3.3.0 é o **`clang`**.
* **Corte de texto ao colar no SSH:** Ao colar vários comandos `cp` de uma vez no PuTTY para separar os arquivos, o buffer cortou parte do caminho; conferi com o comando `find` e copiei os arquivos faltantes um por vez.

![Compilação do PM e atualização do boot](https://i.ibb.co/4ZS800zs/compila-o-do-PM-e-atualiza-o-do-boot.png)

Depois que tudo funcionou no Windows, desliguei o sistema com `shutdown -p now` e exportei a máquina virtual completa no formato **`.ova`** para rodar de volta no VirtualBox do meu Linux e testar direto pelo terminal via `ssh -p 2222 root@127.0.0.1`.

---

## Execução e Validação

Para validar a syscall na prática, compilei `/root/teste_load.c` com o `clang` e comparei o resultado com a VM ociosa (**`0.03`**) e após gerar estresse de CPU por **20 segundos** (**`0.66`**):

```sh
# 1. Compilar e rodar com o sistema ocioso
clang /root/teste_load.c -o /root/teste_load
/root/teste_load

# 2. Gerar carga na CPU por 20 segundos e medir novamente
yes > /dev/null &
PID=$!
sleep 20
kill $PID
/root/teste_load
```

![Programa de teste e a carga subindo de 0.03 para 0.66](https://i.ibb.co/tTWpFyMN/programa-de-teste-e-a-carga-subindo.png)

---

## Autor

**Antoniel da Silva Alves** — Graduando em Ciência da Computação (UERN)
