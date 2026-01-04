//
// Créé par Yann le 05/12/2025.
// Modifier par alban le 16/12/2025
// Modifier par arthur le 03/01/2026
//

#ifndef REMOTE_H
#define REMOTE_H

#include <libssh/libssh.h>
#include "process.h"
#include "common.h"

struct ssh_connection {
    ssh_session session;
    int connected;
};

typedef struct ssh_connection ssh_connection_t;

/* API réseau */
int ssh_connect_machine(machine_t *machine, const config_t *cfg);
int ssh_fetch_processes(machine_t *machine);
void ssh_disconnect_machine(machine_t *machine);

#endif





