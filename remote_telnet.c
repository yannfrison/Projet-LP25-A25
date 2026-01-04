//
// Créé par arthur le 03/01/2026.
//
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include "remote_telnet.h"
#include "common.h"

// Connecte la machine via un socket TCP brut
int telnet_connect_machine(machine_t *machine, const config_t *cfg) {
    telnet_connection_t *conn = malloc(sizeof(*conn));
    if (!conn) return 0;

    conn->socket = socket(AF_INET, SOCK_STREAM, 0);
    if (conn->socket < 0) {
        free(conn);
        return 0;
    }

    conn->addr.sin_family = AF_INET;
    conn->addr.sin_port = htons(cfg->port);
    conn->addr.sin_addr.s_addr = inet_addr(cfg->remote_server);

    if (connect(conn->socket,
                (struct sockaddr *)&conn->addr,
                sizeof(conn->addr)) < 0) {
        close(conn->socket);
        free(conn);
        return 0;
    }

    conn->connected = 1;
    machine->telnet = conn;
    machine->conn_type = CONN_TELNET;
    machine->is_local = false;

    return 1;
}

/*
 * Implémentation différente du mode SSH.
 * Ici, nous agissons comme une sonde qui envoie ses métriques locales
 * vers un serveur de collecte via une socket TCP brute.
 * Le format envoyé est texte : "PID=... USER=..."
 */
void telnet_fetch_processes(machine_t *machine)
{
    if (!machine || !machine->telnet)
        return;

    telnet_connection_t *conn = machine->telnet;

    /* Mise à jour des processus LOCAUX */
    process_update_list(&machine->list);

    char buffer[512];

    for (size_t i = 0; i < machine->list.count; i++) {

        process_info_t *p = &machine->list.processes[i];

        int len = snprintf(buffer, sizeof(buffer),
            "PID=%d USER=%s STATE=%c MEM=%ld CMD=%s\r\n",
            p->pid,
            p->user,
            p->state,
            p->memory,
            p->command
        );

        send(conn->socket, buffer, len, 0);
    }

    send(conn->socket, "---- END ----\r\n", 15, 0);

    printf("[TELNET] %lu processus envoyés\n", machine->list.count);

    sleep(2);
}



void telnet_disconnect_machine(machine_t *machine) {
    if (!machine->telnet)
        return;

    close(machine->telnet->socket);
    free(machine->telnet);
    machine->telnet = NULL;
}


