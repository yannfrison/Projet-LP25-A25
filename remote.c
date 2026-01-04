//
// Créé par Yann le 05/12/2025.
// Modifier par alban le 16/12/2025
// Modifier par arthur le 03/01/2026
//

#include "remote.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * Établissement de la session SSH :
 * 1. Création de la session (ssh_new)
 * 2. Définition des options (IP, User, Port)
 * 3. Connexion TCP (ssh_connect)
 * 4. Authentification par mot de passe (ssh_userauth_password)
 */
int ssh_connect_machine(machine_t *machine, const config_t *cfg) {
    ssh_session session = ssh_new();
    if (!session)
        return 0;

    ssh_options_set(session, SSH_OPTIONS_HOST, cfg->remote_server);
    ssh_options_set(session, SSH_OPTIONS_USER, cfg->username);
    ssh_options_set(session, SSH_OPTIONS_PORT, &cfg->port);

    if (ssh_connect(session) != SSH_OK) {
        fprintf(stderr, "SSH connect error: %s\n", ssh_get_error(session));
        ssh_free(session);
        return 0;
    }

    if (ssh_userauth_password(session, NULL, cfg->password)
        != SSH_AUTH_SUCCESS) {
        fprintf(stderr, "SSH auth error: %s\n", ssh_get_error(session));
        ssh_disconnect(session);
        ssh_free(session);
        return 0;
    }

    /* Initialisation machine */
    machine->is_local = 0;
    machine->ssh = malloc(sizeof(ssh_connection_t));
    if (!machine->ssh) {
        ssh_disconnect(session);
        ssh_free(session);
        return 0;
    }

    machine->ssh->session = session;
    machine->ssh->connected = 1;


    machine->conn_type = CONN_SSH; 
    /* Initialisation liste processus */
    machine->list.count = 0;
    machine->list.capacity = 128;
    machine->list.processes =
        malloc(machine->list.capacity * sizeof(process_info_t));

    if (!machine->list.processes) {
        ssh_disconnect_machine(machine);
        return 0;
    }

    return 1;
}



/*
 * Exécution d'une commande à distance via un canal SSH.
 * Commande : "ps -eo pid,user..."
 * Cette commande formate la sortie pour qu'elle soit facilement parsable
 * par notre client, évitant de devoir transférer des fichiers binaires.
 */

int ssh_fetch_processes(machine_t *machine)
{
    printf("[SSH] ssh_fetch_processes called\n");
    fflush(stdout);

    if (!machine || !machine->ssh || !machine->ssh->connected)
        return 0;

    ssh_channel channel = ssh_channel_new(machine->ssh->session);
    if (!channel)
        return 0;

    if (ssh_channel_open_session(channel) != SSH_OK)
        goto cleanup;

    if (ssh_channel_request_exec(
        channel,
        "ps -eo pid,user,state,%cpu,%mem,comm"
    ) != SSH_OK)
        goto cleanup;

    char buffer[1024];
    int n;

    while ((n = ssh_channel_read(channel, buffer, sizeof(buffer), 0)) > 0) {
        fwrite(buffer, 1, n, stdout);
    }

cleanup:
    ssh_channel_send_eof(channel);
    ssh_channel_close(channel);
    ssh_channel_free(channel);
    return 1;
}



/* Déconnexion propre */
void ssh_disconnect_machine(machine_t *machine) {
    if (!machine)
        return;

    if (machine->ssh) {
        if (machine->ssh->connected) {
            ssh_disconnect(machine->ssh->session);
            ssh_free(machine->ssh->session);
        }
        free(machine->ssh);
        machine->ssh = NULL;
    }

    if (machine->list.processes) {
        free(machine->list.processes);
        machine->list.processes = NULL;
    }

    machine->list.count = 0;
    machine->list.capacity = 0;
}



