//
// Créé par Yann le 05/12/2025.
// Modifier par alban le 16/12/2025
// Modifier par arthur le 03/01/2026
//
#include <signal.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "remote.h"
#include "manager.h"
#include "process.h"
#include "ui.h"
#include "remote_telnet.h"
#include "common.h"

#define MAX_MACHINES 8

static machine_t machines[MAX_MACHINES];
static int machine_count = 1;
static volatile sig_atomic_t running = 1;

// Intercepte le signal SIGINT
void sigint_handler(int sig) {
    (void)sig;
    running = 0;
}

// Orchestre la boucle d'événements
void manager_run(const config_t *config) {
    int current_tab = 0;
    //int current_tab = (config->conn_type == CONN_TELNET) ? 1 : 0;
    
    // Initialisation machine locale
    strcpy(machines[0].name, "LOCAL");
    machines[0].is_local = true;

    // Initialise la liste dynamique pour stocker les processus
    process_init_list(&machines[0].list);
    
    //initialisation machine distantiel
    if (config->conn_type == CONN_SSH) {
    	strcpy(machines[1].name, config->remote_server);
    	machines[1].is_local = false;
        process_init_list(&machines[1].list);
    	ssh_connect_machine(&machines[1], config);
    	machine_count = 2;
    	current_tab = 1;
    } else if (config->conn_type == CONN_TELNET) {
        strcpy(machines[1].name, config->remote_server);
        machines[1].is_local = false;
        process_init_list(&machines[1].list);
        telnet_connect_machine(&machines[1], config);
        machine_count = 2;
        current_tab = 1;
    }

    process_list_t *list = &machines[current_tab].list;

    // Configure le gestionnaire de signal pour une fermeture propre
    struct sigaction sa;
    sa.sa_handler = sigint_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGINT, &sa, NULL);

    // Initialise la librairie ncurses
    if (!config->dry_run) {
        ui_init();
    }

    while (running) {
  
        printf("[DEBUG] current_tab=%d is_local=%d conn_type=%d\n",
        current_tab,
        machines[current_tab].is_local,
        machines[current_tab].conn_type);
  
        // Met à jour les données selon le type de machine
        if (machines[current_tab].is_local) {
            //Lecture du système de fichiers /proc
            process_update_list(&machines[current_tab].list);
        } else if (machines[current_tab].conn_type == CONN_TELNET) {
            telnet_fetch_processes(&machines[current_tab]);
        } else if (machines[current_tab].conn_type == CONN_SSH) {
            ssh_fetch_processes(&machines[current_tab]);
        }

        if (!config->dry_run) {
            // Dessine l'interface à l'écran
            ui_display(list);
            //Gère les touches clavier
            if (!ui_handle_input(list)) {
                running = 0;
            }
        } else {
            printf("[DRY-RUN] Récupération de %lu processus.\n", list->count);
            if (list->count > 0) {
                printf("Exemple : PID %d, CMD %s\n",
                       list->processes[0].pid,
                       list->processes[0].command);
            }
            sleep(1);
        }
    }

    if (!config->dry_run) {
        ui_cleanup();
    }

    // Nettoie l'interface et libère toute la mémoire allouée
    process_free_list(list);
}



