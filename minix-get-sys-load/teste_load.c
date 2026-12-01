#include <stdio.h>
#include <unistd.h>

int main(void) {
    double load = get_sys_load();
    if (load < 0) {
        perror("Erro ao chamar get_sys_load");
        return 1;
    }
    printf("Carga media do sistema (1 min): %.2f\n", load);
    return 0;
}
