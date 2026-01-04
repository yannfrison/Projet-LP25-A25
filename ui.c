//
// Créé par Yann le 05/12/2025.
// Modifier par alban le 16/12/2025
// Modifier par arthur le 30/12/2025
//

#include <ncurses.h>
#include <unistd.h>
#include <poll.h>
#include <signal.h>
#include <string.h>
#include <errno.h>
#include "ui.h"

// Variables d'état de l'interface utilisateur
static int selected_row = 0;
static int scroll_offset = 0;
static int current_tab = 0;       // Onglet actuel
static int num_tabs = 1;          //Le nombre d'ordinateur connecté
static char search_query[64] = "";
static bool show_help = false;
static char status_message[512] = "Prêt (F1 pour Aide)";


static int confirm_action(const char *msg) {
    int y, x;
    getmaxyx(stdscr, y, x);
    WINDOW *w = newwin(5, 40, y/2-2, x/2-20);
    box(w, 0, 0);
    mvwprintw(w, 2, 2, "%s (o/n)", msg);
    wrefresh(w);

    int ch;
    do { ch = getch(); } while (ch != 'o' && ch != 'n');

    delwin(w);
    return ch == 'o';
}


// Fonction utilitaire pour formater la mémoire dynamiquement (Ko, Mo, Go)
static void format_memory(unsigned long memory_kb, char *buffer, size_t size) {
    if (memory_kb < 1024) {
        snprintf(buffer, size, "%lu K", memory_kb);
    } else if (memory_kb < 1024 * 1024) {
        snprintf(buffer, size, "%.1f M", memory_kb / 1024.0);
    } else {
        snprintf(buffer, size, "%.2f G", memory_kb / (1024.0 * 1024.0));
    }
}

// Initialise ncurses et configure le terminal
void ui_init(void) {
    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE); // Active les fleches et les F...
    curs_set(0);
    start_color();
    
    // Palette de couleurs
    init_pair(1, COLOR_BLACK, COLOR_WHITE);  // Header
    init_pair(2, COLOR_WHITE, COLOR_BLACK);  // Titre Onglet Inactif
    init_pair(3, COLOR_BLACK, COLOR_WHITE); // Sélection ligne
    init_pair(4, COLOR_RED, COLOR_BLACK);   // Erreur
    init_pair(5, COLOR_GREEN, COLOR_BLACK); // Succès
}

// Retrouve le pointeur vers le processus correspondant à la ligne sélectionnée
static process_info_t* get_selected_process(process_list_t *list) {
    int visual_index = -1;
    
    for (size_t i = 0; i < list->count; ++i) {
        process_info_t *p = &list->processes[i];

        // Appliquer le filtre
        if (strlen(search_query) > 0 && strstr(p->command, search_query) == NULL) {
            continue; 
        }
        
        visual_index++;
        if (visual_index == selected_row) {
            return p;
        }
    }
    return NULL;
}

// Affichage des options possibles en bas de page
static void draw_help_window(void) {
    int max_y, max_x;
    getmaxyx(stdscr, max_y, max_x);
    WINDOW *win = newwin(16, 45, (max_y - 16) / 2, (max_x - 45) / 2);
    box(win, 0, 0);
    mvwprintw(win, 1, 2, "AIDE");
    mvwprintw(win, 3, 2, "F1 / h:                Fermer l'aide");
    mvwprintw(win, 4, 2, "F2 / fleche gauche:    Onglet Suivant");
    mvwprintw(win, 5, 2, "F3 / fleche droit:     Onglet Precedent");
    mvwprintw(win, 6, 2, "F4 / r:                Rechercher");
    mvwprintw(win, 7, 2, "F5 / p:                Pause (SIGSTOP)");
    mvwprintw(win, 8, 2, "F6 / s:                Arreter (SIGTERM)");
    mvwprintw(win, 9, 2, "F7 / k:                Tuer (SIGKILL)");
    mvwprintw(win, 10, 2, "F8 / a:               Redemarrer (SIGCONT)");
    mvwprintw(win, 11, 2, "F10 / q:              Quitter");
    mvwprintw(win, 13, 2, "Fleches HAUT/BAS pour naviguer");
    wrefresh(win);
    
    // Attente de F1 ou h pour fermer l'aide
    int ch;
    do { ch = getch(); } while (ch != KEY_F(1) && ch != 'h');
    delwin(win);
    show_help = false;
}

// Fonction de recherche
static void prompt_search(void) {
    int max_y = getmaxy(stdscr);
    echo();
    curs_set(1);
    move(max_y - 1, 0);
    clrtoeol();
    printw("Filtre: ");
    getnstr(search_query, 63);
    noecho();
    curs_set(0);
    selected_row = 0;
    scroll_offset = 0; // Reset du scroll lors d'une nouvelle recherche
}

// Affiche l'interface complète
void ui_display(const process_list_t *list) {
    clear();
    /*
     * Gestion du défilement:
     * On n'affiche que les processus dont l'index est compris entre
     * [scroll_offset] et [scroll_offset + hauteur_ecran].
     * Si l'utilisateur descend plus bas, scroll_offset est incrémenté.
    */
    int max_y = getmaxy(stdscr);
    int list_start_y = 4;
    int available_rows = max_y - 6; 
    if (available_rows < 1) available_rows = 1;

    // Compter le nombre de processus visibles (après filtre)
    int visible_count = 0;
    for (size_t i = 0; i < list->count; ++i) {
        process_info_t *p = &list->processes[i];
        if (!p->valid) continue;
        if (strlen(search_query) > 0 && strstr(p->command, search_query) == NULL) {
            continue;
        }
        visible_count++;
    }

    // Ajuster la sélection si nécessaire
    if (selected_row >= visible_count && visible_count > 0) {
        selected_row = visible_count - 1;
    }
    if (selected_row < 0) selected_row = 0;

    // Scroll automatique
    if (selected_row < scroll_offset) {
        scroll_offset = selected_row;
    }
    if (selected_row >= scroll_offset + available_rows) {
        scroll_offset = selected_row - available_rows + 1;
    }

    // Affiche les onglets
    move(0, 0);
    for (int i = 0; i < num_tabs; ++i) {
        if (i == current_tab) {
            attron(COLOR_PAIR(1) | A_BOLD);
            printw(" [ MACHINE %d ] ", i + 1);
            attroff(COLOR_PAIR(1) | A_BOLD);
        } else {
            attron(COLOR_PAIR(2));
            printw(" [ Machine %d ] ", i + 1);
            attroff(COLOR_PAIR(2));
        }
        printw(" ");
    }
    
    printw(" Total: %lu (Visible: %d) | %s", 
           list->count, visible_count, search_query[0] ? "FILTRE ACTIF" : "");

    // Affichage de l'en-tête
    attron(A_BOLD);
    mvprintw(2, 0, "%-7s %-10s %-6s %-6s %-10s %-10s %-10s %s", 
             "PID", "USER", "STATE", "CPU%", "MEM", "TIME", "TICKS", "COMMAND");
    attroff(A_BOLD);
    mvprintw(3, 0, "--------------------------------------------------------------------------------");

    int display_row = 0; 
    int visual_index = 0;

    // Affiche la liste filtrée et scrollée
    for (size_t i = 0; i < list->count; ++i) {
        process_info_t *p = &list->processes[i];
        
        if (!p->valid) {
            continue;
        }

        // Filtre
        if (strlen(search_query) > 0 && strstr(p->command, search_query) == NULL) {
            continue;
        }

        // Affichage si dans la zone de scroll
        if (visual_index >= scroll_offset && display_row < available_rows) {
            
            if (visual_index == selected_row) attron(COLOR_PAIR(3));

            char mem_str[16];
            format_memory(p->memory, mem_str, sizeof(mem_str));

            mvprintw(list_start_y + display_row, 0, 
                     "%-7d %-10s %c      %-6.1f %-10s %-10s %-10lu %s", 
                     p->pid, 
                     p->user, 
                     p->state, 
                     p->cpu_usage,
                     mem_str,       
                     p->time_str,
                     p->cpu_time,
                     p->command);

            if (visual_index == selected_row) attroff(COLOR_PAIR(3));

            display_row++;
        }
        
        visual_index++;
    }

    // Affichage du bas de page
    mvprintw(max_y - 2, 0, "Statut: %s", status_message);
    mvprintw(max_y - 1, 0, "F1/h:Aide F2/F3:Onglets F4/r:Rech F5/p:Pause F6/s:Stop F7/k:Kill F8/a:Redem F10/q:Quitter");
    
    refresh();
}

// Envoie un signal système à un processus
void send_signal(process_info_t *p, int sig, const char *name) {
    if (p && kill(p->pid, sig) == 0) {
        snprintf(status_message, sizeof(status_message), "Succes: %s envoye a %d (%.50s)", name, p->pid, p->command);
    } else {
        snprintf(status_message, sizeof(status_message), "Erreur: %s", strerror(errno));
    }
}

/*
 * Utilisation de poll() avec un timeout de 500ms.
 * Cela permet de rafraîchir les données (update_list) même si
 * l'utilisateur n'appuie sur aucune touche, rendant l'interface réactive.
 */
int ui_handle_input(process_list_t *list) {
    if (show_help) { draw_help_window(); return 1; }
    
    struct pollfd fds[1];
    fds[0].fd = STDIN_FILENO;
    fds[0].events = POLLIN;

    if (poll(fds, 1, 500) > 0) {
        int ch = getch();
        process_info_t *target = get_selected_process(list);

        switch (ch) {
            case KEY_RESIZE: break;

            // F1 : Afficher l'aide
            case KEY_F(1):
            case 'h': show_help = true; break;

            // F2 : Passer à l'onglet suivant
            case KEY_F(2): 
            case KEY_LEFT:
                current_tab = (current_tab + 1) % num_tabs;
                snprintf(status_message, sizeof(status_message), "Onglet %d actif", current_tab + 1);
                break;

            // F3 : Revenir à l'onglet précédent
            case KEY_F(3): 
            case KEY_RIGHT:
                current_tab = (current_tab - 1 + num_tabs) % num_tabs;
                snprintf(status_message, sizeof(status_message), "Onglet %d actif", current_tab + 1);
                break;

            // F4 : Rechercher un processus
            case KEY_F(4):
            case 'r': prompt_search(); break;
            
            // F5 : Mettre un processus en pause
            case KEY_F(5):
            case 'p': if(target) send_signal(target, SIGSTOP, "PAUSE"); break;

            // F6 : Arrêter un processus
            case KEY_F(6):
            case 's': if(target) send_signal(target, SIGTERM, "TERM"); break;

            // F7 : Tuer un processus
            case KEY_F(7):
            case 'k':
   		 if (target && confirm_action("Tuer ce processus ?")) {
   		     send_signal(target, SIGKILL, "KILL");
    		}
   		 break;

            // F8 : Redémarrer un processus
            case KEY_F(8):
            case 'a': if(target) send_signal(target, SIGCONT, "CONT"); break;

            // F10: Quitter
            case KEY_F(10): 
            case 'q':
                return 0;

            case KEY_UP: 
                if (selected_row > 0) selected_row--; 
                break;
            case KEY_DOWN: 
                selected_row++; 
                break;
        }
    }
    return 1;
}

// Renvoie l'utilisateur dans le terminal
void ui_cleanup(void) { endwin(); }
