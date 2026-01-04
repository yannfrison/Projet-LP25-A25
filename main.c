//
// Créé par Yann le 05/12/2025.
// Modifier par alban le 16/12/2025
// Modifier par arthur le 03/01/2026
//

#include <stdio.h>
#include <stdlib.h>
#include <getopt.h>
#include <string.h>
#include "manager.h"
#include "common.h"

int main(int argc, char *argv[]) {
    // Configuration par défaut
    config_t config = {
        .dry_run = false,
        .show_all = false,
        .port = -1,
        .conn_type = CONN_NONE
    };

    // Initialisation des chaînes
    config.config_path[0] = '\0';
    config.remote_server[0] = '\0';
    config.username[0] = '\0';
    config.password[0] = '\0';

    // Définition des options de getopt
    struct option long_options[] = {
        {"help", no_argument, 0, 'h'},
        {"dry-run", no_argument, 0, 1000},
        {"remote-config", required_argument, 0, 'c'},
        {"connexion-type", required_argument, 0, 't'},
        {"port", required_argument, 0, 'P'},
        {"login", required_argument, 0, 'l'},
        {"remote-server", required_argument, 0, 's'},
        {"username", required_argument, 0, 'u'},
        {"password", required_argument, 0, 'p'},
        {"all", no_argument, 0, 'a'},
        {0, 0, 0, 0}
    };

    int opt;
    int option_index = 0;

    // Analyse des arguments passés au programme
    while ((opt = getopt_long(argc, argv, "hc:t:P:l:s:u:p:a", long_options, &option_index)) != -1) {
        switch (opt) {
            case 'h': // Aide
                printf("Usage: %s [OPTIONS]\n", argv[0]);
                printf("  -h, --help            Aide\n");
                printf("  --dry-run             Test sans affichage\n");
                printf("  -c, --remote-config   Fichier de configuration\n");
                printf("  -s, --remote-server   Serveur distant (IP/DNS)\n");
                printf("  -t, --connexion-type  ssh ou telnet\n");
                printf("  -P, --port            Port de connexion\n");
                printf("  -u, --username        Nom d'utilisateur\n");
                printf("  -p, --password        Mot de passe\n");
                printf("  -l, --login           user@host\n");
                printf("  -a, --all             Local + Distant\n");
                exit(EXIT_SUCCESS);
                break;

            case 1000:
                config.dry_run = true;
                break;

            case 'c':
                strncpy(config.config_path, optarg, 255);
                break;

            case 't':
                if (strcmp(optarg, "ssh") == 0) {
                    config.conn_type = CONN_SSH;
                } else if (strcmp(optarg, "telnet") == 0) {
                    config.conn_type = CONN_TELNET;
                }else {
                    fprintf(stderr, "Type de connexion invalide: %s\n", optarg);
                    exit(EXIT_FAILURE);
                }
                break;

            case 'P':
                config.port = atoi(optarg);
                break;

            case 'l':
                {
                    char *at = strchr(optarg, '@');
                    if (at) {
                        *at = '\0'; // Coupe la chaîne
			snprintf(config.username, sizeof(config.username), "%s", optarg);
                        strncpy(config.remote_server, at + 1, 255);
                    }
                }
                break;

            case 's':
                strncpy(config.remote_server, optarg, 255);
                break;

            case 'u':
                strncpy(config.username, optarg, 63);
                break;

            case 'p':
                strncpy(config.password, optarg, 63);
                break;

            case 'a':
                config.show_all = true;
                break;

            default:
                fprintf(stderr, "Option invalide. Voir -h.\n");
                exit(EXIT_FAILURE);
        }
    }

    // Vérifie la cohérence des paramètres
    if (!validate_config(&config)) {
    exit(EXIT_FAILURE);
    }

    // Transfère le contrôle au gestionnaire principal
    manager_run(&config);

    return 0;
}
