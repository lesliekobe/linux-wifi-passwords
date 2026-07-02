/*
 * WiFi Saved Password Viewer for Linux
 * Retrieve passwords of WiFi networks previously connected on this system
 * 
 * Compile: gcc wifi_pass.c -o wifi_pass
 * Run: sudo ./wifi_pass              (show all saved networks)
 *      sudo ./wifi_pass <SSID>       (show specific network password)
 *      sudo ./wifi_pass --list       (list network names only)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <ctype.h>

#define NM_PATH "/etc/NetworkManager/system-connections"
#define WPA_PATH "/etc/wpa_supplicant.conf"
#define CONNMAN_PATH "/etc/connman"

int is_root() {
    return (geteuid() == 0);
}

/* Parse NetworkManager connection files */
int parse_nm_connection(const char *filename, const char *target_ssid) {
    FILE *fp;
    char filepath[512];
    char line[512];
    char ssid[256] = "";
    char psk[256] = "";
    char hidden_ssid[16] = "";
    int found_ssid = 0;
    int found_psk = 0;
    int print_all = (target_ssid == NULL || strlen(target_ssid) == 0);
    
    snprintf(filepath, sizeof(filepath), "%s/%s", NM_PATH, filename);
    
    fp = fopen(filepath, "r");
    if (!fp) {
        return -1;
    }
    
    while (fgets(line, sizeof(line), fp)) {
        /* Remove newline */
        line[strcspn(line, "\n")] = 0;
        
        /* Parse SSID */
        if (strncmp(line, "ssid=", 5) == 0) {
            strncpy(ssid, line + 5, sizeof(ssid) - 1);
            ssid[sizeof(ssid) - 1] = '\0';
            
            /* Remove quotes if present */
            if (ssid[0] == '"') {
                memmove(ssid, ssid + 1, strlen(ssid));
                char *end = strchr(ssid, '"');
                if (end) *end = '\0';
            }
            
            if (strcmp(ssid, target_ssid) == 0) {
                found_ssid = 1;
            }
        }
        
        /* Parse PSK (password) */
        if (strncmp(line, "psk=", 4) == 0) {
            strncpy(psk, line + 4, sizeof(psk) - 1);
            psk[sizeof(psk) - 1] = '\0';
            
            /* Remove quotes if present */
            if (psk[0] == '"') {
                memmove(psk, psk + 1, strlen(psk));
                char *end = strchr(psk, '"');
                if (end) *end = '\0';
            }
            
            if (found_ssid) {
                found_psk = 1;
            }
        }
        
        /* Hidden network flag */
        if (strncmp(line, "hidden=", 7) == 0) {
            strncpy(hidden_ssid, line + 7, sizeof(hidden_ssid) - 1);
        }
    }
    
    fclose(fp);
    
    /* Print result if matches */
    if (found_ssid && found_psk) {
        printf("\n");
        printf("  ╔══════════════════════════════════════════════╗\n");
        printf("  ║ 📶 SSID: %-36s ║\n", ssid);
        printf("  ║ 🔑 Password: %-31s ║\n", psk);
        printf("  ║ 📁 File: %-35s ║\n", filename);
        printf("  ╚══════════════════════════════════════════════╝\n");
        return 1;
    }
    
    /* Print all networks if no target specified */
    if (print_all && strlen(ssid) > 0) {
        const char *visible = (strcmp(hidden_ssid, "true") == 0) ? " (hidden)" : "";
        printf("  📶 %s%s\n", ssid, visible);
    }
    
    return 0;
}

/* List NetworkManager saved networks */
void list_nm_networks(const char *target_ssid) {
    DIR *dir;
    struct dirent *entry;
    int count = 0;
    int found = 0;
    
    printf("\n");
    printf("╔══════════════════════════════════════════════════════════════╗\n");
    printf("║        📡 WiFi Networks (from NetworkManager)                ║\n");
    printf("╚══════════════════════════════════════════════════════════════╝\n");
    
    dir = opendir(NM_PATH);
    if (!dir) {
        perror("  Cannot access " NM_PATH);
        printf("  (Run with sudo to access saved WiFi passwords)\n");
        return;
    }
    
    /* Print header if listing all */
    if (target_ssid == NULL || strlen(target_ssid) == 0) {
        printf("\n  Saved WiFi Networks:\n");
    }
    
    while ((entry = readdir(dir)) != NULL) {
        /* Skip . and .. */
        if (entry->d_name[0] == '.') continue;
        
        if (parse_nm_connection(entry->d_name, target_ssid) > 0) {
            found++;
        }
        count++;
    }
    
    closedir(dir);
    
    if (target_ssid && strlen(target_ssid) > 0 && !found) {
        printf("\n  ❌ Network '%s' not found in saved connections.\n", target_ssid);
        printf("  💡 Use --list to see all saved networks.\n");
    } else if (!found && count > 0) {
        printf("\n  (No passwords displayed - use --list to see all networks)\n");
    }
}

/* Parse wpa_supplicant.conf */
void parse_wpa_conf(const char *target_ssid) {
    FILE *fp;
    char line[512];
    char ssid[256] = "";
    char psk[256] = "";
    int in_network = 0;
    int print_all = (target_ssid == NULL || strlen(target_ssid) == 0);
    
    fp = fopen(WPA_PATH, "r");
    if (!fp) {
        /* Try alternate location */
        fp = fopen("/etc/wpa_supplicant/wpa_supplicant.conf", "r");
        if (!fp) return;
    }
    
    printf("\n");
    printf("╔══════════════════════════════════════════════════════════════╗\n");
    printf("║        📡 WiFi Networks (from wpa_supplicant.conf)           ║\n");
    printf("╚══════════════════════════════════════════════════════════════╝\n");
    
    while (fgets(line, sizeof(line), fp)) {
        /* Remove newline */
        line[strcspn(line, "\n")] = 0;
        
        /* Remove comments */
        char *comment = strchr(line, '#');
        if (comment) *comment = '\0';
        
        /* Check for network block */
        if (strstr(line, "network=")) {
            in_network = 1;
            ssid[0] = psk[0] = '\0';
            continue;
        }
        
        if (in_network) {
            if (strncmp(line, "ssid=", 5) == 0) {
                strncpy(ssid, line + 5, sizeof(ssid) - 1);
                /* Remove quotes */
                if (ssid[0] == '"') {
                    memmove(ssid, ssid + 1, strlen(ssid));
                    char *end = strchr(ssid, '"');
                    if (end) *end = '\0';
                }
            }
            else if (strncmp(line, "psk=", 4) == 0) {
                strncpy(psk, line + 4, sizeof(psk) - 1);
                if (psk[0] == '"') {
                    memmove(psk, psk + 1, strlen(psk));
                    char *end = strchr(psk, '"');
                    if (end) *end = '\0';
                }
            }
            else if (line[0] == '}') {
                /* End of network block */
                if (strlen(ssid) > 0 && strlen(psk) > 0) {
                    if (print_all) {
                        printf("\n  📶 SSID: %s\n", ssid);
                        printf("  🔑 Password: %s\n", psk);
                    } else if (strcmp(ssid, target_ssid) == 0) {
                        printf("\n");
                        printf("  ╔══════════════════════════════════════════════╗\n");
                        printf("  ║ 📶 SSID: %-36s ║\n", ssid);
                        printf("  ║ 🔑 Password: %-31s ║\n", psk);
                        printf("  ╚══════════════════════════════════════════════╝\n");
                    }
                }
                in_network = 0;
            }
        }
    }
    
    fclose(fp);
}

/* Get WiFi interface name */
void get_wifi_interface(char *iface, size_t len) {
    DIR *dir;
    struct dirent *entry;
    
    strcpy(iface, "wlan0");  /* Default */
    
    dir = opendir("/sys/class/net");
    if (!dir) return;
    
    while ((entry = readdir(dir)) != NULL) {
        /* Check if it's a wireless interface */
        char path[256];
        snprintf(path, sizeof(path), "/sys/class/net/%s/wireless", entry->d_name);
        
        if (access(path, F_OK) == 0) {
            strncpy(iface, entry->d_name, len - 1);
            iface[len - 1] = '\0';
            closedir(dir);
            return;
        }
    }
    
    closedir(dir);
}

/* Show current connection info */
void show_current_connection() {
    FILE *fp;
    char iface[32];
    char cmd[256];
    char line[512];
    
    get_wifi_interface(iface, sizeof(iface));
    
    printf("\n");
    printf("╔══════════════════════════════════════════════════════════════╗\n");
    printf("║        📶 Current WiFi Connection                            ║\n");
    printf("╚══════════════════════════════════════════════════════════════╝\n");
    
    /* Get current SSID from iwconfig */
    snprintf(cmd, sizeof(cmd), "iwconfig %s 2>/dev/null | grep 'ESSID'", iface);
    fp = popen(cmd, "r");
    if (fp) {
        if (fgets(line, sizeof(line), fp)) {
            char *essid = strstr(line, "ESSID:\"");
            if (essid) {
                essid += 7;
                char *end = strchr(essid, '"');
                if (end) *end = '\0';
                printf("\n  Current Network: %s\n", essid);
            }
        }
        pclose(fp);
    }
    
    /* Get signal strength */
    snprintf(cmd, sizeof(cmd), "cat /proc/net/wireless | grep %s", iface);
    fp = popen(cmd, "r");
    if (fp) {
        if (fgets(line, sizeof(line), fp)) {
            int qual = 0, level = 0;
            sscanf(line + 5, "%d %*s %d", &qual, &level);
            if (level != 0) {
                printf("  Signal Level: %d dBm (%d%%)\n", level, (level + 100) * 2);
            }
        }
        pclose(fp);
    }
}

/* Print usage */
void print_usage(const char *prog) {
    printf("\n");
    printf("╔══════════════════════════════════════════════════════════════╗\n");
    printf("║        📡 WiFi Saved Password Viewer for Linux                ║\n");
    printf("╚══════════════════════════════════════════════════════════════╝\n");
    printf("\n");
    printf("Usage:\n");
    printf("  %s                  Show all saved WiFi networks\n", prog);
    printf("  %s --list           List network names only (no passwords)\n", prog);
    printf("  %s <SSID>           Show password for specific network\n", prog);
    printf("  %s --current        Show current WiFi connection\n", prog);
    printf("  %s --help           Show this help message\n", prog);
    printf("\n");
    printf("Note: Requires root privileges to read stored passwords.\n");
    printf("      Run with: sudo %s\n", prog);
    printf("\n");
    printf("Password Sources:\n");
    printf("  • NetworkManager: %s\n", NM_PATH);
    printf("  • wpa_supplicant: %s\n", WPA_PATH);
    printf("\n");
}

int main(int argc, char *argv[]) {
    char *target_ssid = NULL;
    int list_only = 0;
    int show_current = 0;
    
    /* Check root */
    if (!is_root()) {
        printf("\n");
        printf("╔══════════════════════════════════════════════════════════════╗\n");
        printf("║                    ⚠️  Permission Denied                      ║\n");
        printf("╠══════════════════════════════════════════════════════════════╣\n");
        printf("║ This program needs root privileges to read stored passwords. ║\n");
        printf("║                                                              ║\n");
        printf("║ Please run with: sudo %s                          ║\n", argv[0]);
        printf("╚══════════════════════════════════════════════════════════════╝\n");
        printf("\n");
        return 1;
    }
    
    /* Parse arguments */
    if (argc > 1) {
        if (strcmp(argv[1], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        }
        else if (strcmp(argv[1], "--list") == 0) {
            list_only = 1;
        }
        else if (strcmp(argv[1], "--current") == 0) {
            show_current = 1;
        }
        else {
            target_ssid = argv[1];
        }
    }
    
    printf("\n");
    printf("╔══════════════════════════════════════════════════════════════╗\n");
    printf("║           📡 WiFi Password Viewer for Linux                 ║\n");
    printf("╚══════════════════════════════════════════════════════════════╝\n");
    printf("\n");
    printf("🔍 Reading saved WiFi networks...\n");
    
    if (show_current) {
        show_current_connection();
    } else {
        /* Show passwords for NetworkManager */
        list_nm_networks(target_ssid);
        
        /* Show passwords from wpa_supplicant */
        parse_wpa_conf(target_ssid);
    }
    
    if (!list_only && !show_current) {
        printf("\n");
        printf("═══════════════════════════════════════════════════════════════\n");
        printf("💡 Tips:\n");
        printf("   • Passwords are stored encrypted on your system\n");
        printf("   • Use 'nm-connection-editor' to manage WiFi profiles\n");
        printf("   • Use 'nmcli con show' to see all connections\n");
        printf("═══════════════════════════════════════════════════════════════\n");
    }
    
    printf("\n");
    return 0;
}
