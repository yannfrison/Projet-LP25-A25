//
// Créé par Yann le 05/12/2025.
// Modifier par alban le 16/12/2025
// Modifier par arthur le 30/12/2025
//

#ifndef UI_H
#define UI_H
#include "common.h"

typedef struct {
	int selected_row;  // Index visuel de la ligne sélectionnée
	int scroll_offset; // Nombre de lignes masquées en haut
	int current_tab;
	char search_query[64];
} ui_state_t;


// Initialise ncurses et configure le terminal
void ui_init(void);

// Affiche les informations a l'écran
void ui_display(const process_list_t *list);

// Gère les entrées clavier
int ui_handle_input(process_list_t *list);

// Nettoie l'écran
void ui_cleanup(void);
#endif
