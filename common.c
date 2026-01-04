//
// Créé par Yann le 05/12/2025.
// Modifier par alban le 16/12/2025
// Modifier par arthur le 03/01/2026
//
 
#include <stdio.h>  // Ajouté pour fprintf, stderr
#include <string.h> // Ajouté pour strlen
#include <stdarg.h>
#include "common.h"

// Fonction de validation de la configuration

int validate_config(const config_t *cfg)
{
    if (!cfg)
        return 0;

    /* Si serveur distant renseigné → mode SSH */
    if (strlen(cfg->remote_server) > 0) {

        if (cfg->port <= 0 || cfg->port > 65535) {
            fprintf(stderr, "Port SSH invalide\n");
            return 0;
        }

        if (strlen(cfg->username) == 0) {
            fprintf(stderr, "Nom d'utilisateur manquant\n");
            return 0;
        }

        /* mot de passe peut être vide si auth par clé plus tard */
    }

    return 1;
}

int safe_fscanf(FILE *stream, const char *format, ...) {
    va_list args;
    va_start(args, format);
    int result = vfscanf(stream, format, args);
    va_end(args);
    if (result == EOF) {
        // Si une erreur se produit, afficher un message d'erreur et retourner 0
        fprintf(stderr, "Erreur de lecture avec fscanf\n");
        return 0;  // Signaler une erreur
    }
    return result;
}




