#include <stdio.h>
#include "remote.h"
//
//Créé par Arthur le 03/01/2026.
//
int main(void) {
    /*
    config_t cfg = {
        .remote_server = "localhost",
        .username = "arthur",
        .password = "TON_MOT_DE_PASSE",
        .port = 22
    };
    */
    const config_t cfg = {
        .remote_server = "localhost",
        .username = "arthur",
        .password = "arthur",
        .port = 22
    };

    machine_t machine;

    if (!ssh_connect_machine(&machine, &cfg)) {
        printf("❌ Connexion SSH échouée\n");
        return 1;
    }

    printf("✅ Connexion SSH OK\n");

    if (!ssh_fetch_processes(&machine)) {
        printf("❌ Récupération des processus échouée\n");
        return 1;
    }

    printf("✅ Processus récupérés : %zu\n", machine.list.count);

    for (int i = 0; i < machine.list.count; ++i) {
        process_info_t *p = &machine.list.processes[i];
        printf("%4d %-8s %c %6lu Bits %s\n",
        p->pid, p->user, p->state, p->memory, p->command);
    }


    ssh_disconnect_machine(&machine);
    return 0;
}

