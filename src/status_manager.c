#include "status_manager.h"
#include "ubus.h"

/* ============================================
 * Signal Handlers
 * ============================================ */

static void cleanup_children(void) {
    // Kill any remaining child processes
    for (int i = 0; i < registry_count; i++) {
        if (registry[i]->child_pid > 0) {
            kill(registry[i]->child_pid, SIGTERM);
            waitpid(registry[i]->child_pid, NULL, 0);
        }
        if (registry[i]->mode == MODE_FORKED) {
            unlink(registry[i]->temp_file);
        }
    }
}

static void signal_handler(int sig) {
    if (sig == SIGTERM || sig == SIGINT) {
        cleanup_children();
        /* Quit uloop while loop */
        uloop_end();
    }
}

/* ============================================
 * Main
 * ============================================ */


int main(int argc, char **argv) {    
    // Set up signal handlers
    signal(SIGTERM, signal_handler);
    signal(SIGINT, signal_handler);
    signal(SIGCHLD, SIG_DFL); // Let uloop handle SIGCHLD
    
    status_manager_ubus_init(NULL);
    status_manager_ubus_event_init();
    
    printf("Status monitor started (process-based isolation)\n");
    printf("\nFast collectors (inline): temperature, cpu, ram\n");
    printf("Slow collectors (forked): process, lan_status, hsi_status\n");
    printf("\nUsage:\n");
    printf("  ubus call status_monitor list\n");
    printf("  ubus call status_monitor get '{\"name\":\"cpu\"}'\n");
    printf("  ubus call status_monitor get '{\"name\":\"hsi_status\"}'\n");
    
    // Run event loop
    uloop_run();
    
    // Cleanup
    cleanup_children();
    status_manager_ubus_done();
    
    return 0;
}
