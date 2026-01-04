//
// Créé par arthur le 03/01/2026.
//
#ifndef REMOTE_TELNET_H
#define REMOTE_TELNET_H

#include "common.h"
#include "process.h"
#include <netinet/in.h>

/* Définition UNIQUE de la structure */
struct telnet_connection {
    int socket;
    struct sockaddr_in addr;
    int connected;
};

/* API TELNET */
int telnet_connect_machine(machine_t *machine, const config_t *cfg);
void telnet_fetch_processes(machine_t *machine);
void telnet_disconnect_machine(machine_t *machine);

#endif
