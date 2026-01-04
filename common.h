//
// Créé par Yann le 05/12/2025.
// Modifier par alban le 16/12/2025
// Modifier par arthur le 03/01/2026
//

#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <sys/types.h>
#include <time.h>
#include <libssh/libssh.h>
#include <stdbool.h>
#include <stddef.h>



/* ===== TYPE DE CONNEXION ===== */
typedef enum {
    CONN_NONE = 0,
    CONN_SSH,
    CONN_TELNET
} conn_type_t;

typedef struct ssh_connection ssh_connection_t;
typedef struct telnet_connection telnet_connection_t;

/* ===== CONFIG ===== */
typedef struct {
    bool dry_run;
    bool show_all;

    char remote_server[256];
    char username[64];
    char password[64];
    int port;

    conn_type_t conn_type;

    char config_path[256];
} config_t;

int validate_config(const config_t *cfg);

/* ===== PROCESS ===== */
typedef struct {
    int pid;
    char user[32];
    char state;         // État du processus
    double cpu_usage;   // Pourcentage d'utilisation CPU (0.0 à 100%)
    unsigned long memory; // Utilisation mémoire résident en Kilo-octets (KB)
    char time_str[16];
    char command[256];
    int valid;
    int seen;
    unsigned long cpu_time; // Temps total passé par le CPU sur ce processus (en ticks)
    unsigned long last_cpu_time;
    double last_update;
} process_info_t;

typedef struct {
    process_info_t *processes;
    size_t count;
    size_t capacity;
} process_list_t;

// machine

typedef struct {
    char name[256];              
    bool is_local;
    int conn_type;                // CONN_NONE / CONN_SSH / CONN_TELNET
    process_list_t list;
    ssh_connection_t   *ssh;       // utilisé si CONN_SSH
    telnet_connection_t *telnet;   // utilisé si CONN_TELNET
} machine_t;

#endif

