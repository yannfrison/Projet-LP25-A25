//
// Créé par Yann le 05/12/2025.
// Modifier par alban le 16/12/2025
// Modifier par arthur le 03/01/2026
//

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <ctype.h>
#include <unistd.h>
#include <pwd.h>
#include <sys/stat.h>
#include <time.h>
#include "process.h"

// Récupère le temps total de fonctionnement du système
static double get_system_uptime() {
    FILE *f = fopen("/proc/uptime", "r");
    double uptime = 0;
    if (f) {
        fscanf(f, "%lf", &uptime);
        fclose(f);
    }
    return uptime;
}

// Convertit les "ticks" processeur en format lisible HH:MM:SS
static void format_time(unsigned long total_ticks, char *buffer, size_t size) {
    long hertz = sysconf(_SC_CLK_TCK); // Récupère la fréquence du processeur
    unsigned long total_seconds = total_ticks / hertz;
    unsigned long h = total_seconds / 3600;
    unsigned long m = (total_seconds % 3600) / 60;
    unsigned long s = total_seconds % 60;
    snprintf(buffer, size, "%02lu:%02lu:%02lu", h, m, s);
}

static process_info_t *find_process(process_list_t *list, pid_t pid) {
    for (size_t i = 0; i < list->count; ++i) {
        if (list->processes[i].pid == pid)
            return &list->processes[i];
    }
    return NULL;
}



// Alloue la mémoire initiale pour la liste des processus
void process_init_list(process_list_t *list) {
	list->count = 0;
	list->capacity = 100;
	list->processes = malloc(list->capacity * sizeof(process_info_t));
	if (!list->processes) {
    	perror("malloc");
    	exit(EXIT_FAILURE);
	}
}

// Lit les métriques détaillées d'un processus spécifique

static void read_process_details(process_info_t *p) {
    char path[256];
    struct stat st;

    p->valid = 0;

    /* ===== USER ===== */
    snprintf(path, sizeof(path), "/proc/%d", p->pid);
    if (stat(path, &st) != 0)
        return;

    struct passwd *pw = getpwuid(st.st_uid);
    snprintf(p->user, sizeof(p->user), "%s", pw ? pw->pw_name : "?");

    /* ===== CPU : /proc/[pid]/stat ===== */
    snprintf(path, sizeof(path), "/proc/%d/stat", p->pid);
    FILE *f = fopen(path, "r");
    if (!f)
        return;

    char comm[256];
    char state;
    unsigned long utime, stime;
    if (fscanf(f, "%d (%255[^)]) %c", &p->pid, comm, &state) != 3) {
        fclose(f);
        return;
    }

    p->state = state;

    char junk[64];
    for (int i = 4; i <= 13; i++)
        fscanf(f, "%63s", junk);
    /*
    * Lecture de /proc/[pid]/stat pour récupérer les temps CPU.
    * On récupère :
    * - utime : temps utilisateur (ticks)
    * - stime : temps noyau (ticks)
    * La somme donne le temps total d'activité du processus.
    */
    if (fscanf(f, "%lu %lu", &utime, &stime) != 2) {
        fclose(f);
        return;
    }
    fclose(f);
    unsigned long new_cpu = utime + stime;
    double now = get_system_uptime();

    /*
     * Calcul de l'utilisation CPU instantanée :
     * 1. On calcule la différence de temps CPU processus (delta_cpu)
     * 2. On calcule la différence de temps système (delta_time)
     * 3. Formule : (delta_cpu / HERTZ) / delta_time * 100
     * sysconf(_SC_CLK_TCK) donne le nombre de ticks par seconde (Hertz).
     */

    if (p->last_update > 0) {
        double dt = now - p->last_update;
        unsigned long dcpu = new_cpu - p->last_cpu_time;
        if (dt > 0) {
            p->cpu_usage =
                (dcpu / (double)sysconf(_SC_CLK_TCK)) / dt * 100.0;
        } else {
            p->cpu_usage = 0.0;
        }
    } else {
        p->cpu_usage = 0.0;
    }

    p->cpu_time = new_cpu;
    p->last_cpu_time = new_cpu;
    p->last_update = now;

    format_time(new_cpu, p->time_str, sizeof(p->time_str));
    strncpy(p->command, comm, sizeof(p->command) - 1);
    p->command[sizeof(p->command) - 1] = '\0';

    /*
     * Lecture de /proc/[pid]/statm.
     * La 2e valeur est la mémoire résidente en nombre de pages.
     * On multiplie par la taille d'une page pour avoir des octets.
     */
    snprintf(path, sizeof(path), "/proc/%d/statm", p->pid);
    FILE *fm = fopen(path, "r");
    if (fm) {
        unsigned long total_pages, rss_pages;
        if (fscanf(fm, "%lu %lu", &total_pages, &rss_pages) == 2) {
            long page_size = sysconf(_SC_PAGESIZE);
            p->memory = (rss_pages * page_size) / 1024;
        } else {
            p->memory = 0;
        }
        fclose(fm);
    } else {
        p->memory = 0;
    }

    p->valid = 1;
}

/*
 * Parcourt le dossier /proc pour découvrir les nouveaux processus.
 * Utilise une stratégie de réallocation (realloc) si la capacité de la liste est atteinte
 * pour éviter de saturer la pile ou de limiter arbitrairement le nombre de processus.
 */
void process_update_list(process_list_t *list) {
    DIR *dir;
    struct dirent *entry;

    /* marquer tous les processus comme non vus */
    for (size_t i = 0; i < list->count; ++i) {
        list->processes[i].seen = 0;
    }

    dir = opendir("/proc");
    if (!dir)
        return;

    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_type != DT_DIR || !isdigit(entry->d_name[0]))
            continue;

        pid_t pid = atoi(entry->d_name);

        process_info_t *p = find_process(list, pid);

        if (!p) {
            // Gestion dynamique de la mémoire : double la capacité si plein
            if (list->count >= list->capacity) {
                list->capacity *= 2;
                process_info_t *tmp = realloc(
                    list->processes,
                    list->capacity * sizeof(process_info_t)
                );
                if (!tmp) {
                    perror("realloc");
                    closedir(dir);
                    return;
                }
                list->processes = tmp;
            }

            p = &list->processes[list->count++];
            memset(p, 0, sizeof(*p));
            p->pid = pid;
        }

        read_process_details(p);
        p->seen = 1;
    }

    closedir(dir);

    // Supprime les processus terminés
    size_t i = 0;
    while (i < list->count) {
        if (!list->processes[i].seen || !list->processes[i].valid) {
            /* remplacer par le dernier */
            list->processes[i] = list->processes[list->count - 1];
            list->count--;
        } else {
            i++;
        }
    }
}


void process_free_list(process_list_t *list) {
    if (list->processes) free(list->processes);
}
