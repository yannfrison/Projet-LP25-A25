//
// Créé par Yann le 05/12/2025.
// Modifier par alban le 16/12/2025
// Modifier par arthur le 03/01/2026
//

#ifndef PROCESS_H
#define PROCESS_H
#include "common.h"

// Initialise la liste des processus
void process_init_list(process_list_t *list);

/*static process_info_t *find_process(process_list_t *list, pid_t pid);*/ 


// Met à jour la liste des processus
void process_update_list(process_list_t *list);

// Libère la mémoire de la liste des processus
void process_free_list(process_list_t *list);

#endif
