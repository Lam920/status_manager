#ifndef STATUS_MANAGER_H
#define STATUS_MANAGER_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/wait.h>
#include <signal.h>

#include <libubox/uloop.h>
#include <libubox/blobmsg_json.h>
#include <libubus.h>

#include "cpu.h"
#include "temperature.h"
#include "ram.h"
#include "lan.h"
#include "process.h"
#include "hsi.h"
#include "mesh.h"

enum {
    PARAM_NAME,
    __PARAM_MAX
};

enum monitor_mode {
    MODE_INLINE, // Fast, run in uloop callback (< 10ms)
    MODE_FORKED, // Slow, fork() child process
};

enum param_ids {
    TEMPERATURE,
    CPU,
    RAM,
    PROCESS,    
    LAN,
    HSI,
    __PARAM_ID_MAX
};

typedef enum monitor_mode monitor_mode_t;
typedef enum param_ids param_ids_t;
typedef int (*collector_fn)(struct monitor_param *param);

struct monitor_param {
    const char *name;
    collector_fn collect;
    void *data;
    size_t data_size;
    int interval_ms;
    monitor_mode_t mode;
    struct uloop_timeout timeout;
    struct uloop_process process;  // For forked collectors
    int enabled;
    uint64_t last_update;
    int error_count;
    int collecting;                // Flag: collection in progress
    pid_t child_pid;               // PID of child process
    char temp_file[64];            // Temp file for IPC with child
};

#if 0
struct param_callback_map {
    param_ids_t id;
    const char *name;
    void (*show_ubus_info)(struct blob_buf *b, struct monitor_param *param);
};
#endif

struct monitor_list {
    param_ids_t id;
    const char *name;
    monitor_mode_t mode;
    int interval_ms;
    size_t data_size;
    void (*init_data)(void *data);
    collector_fn collect;
    void (*show_ubus_info)(struct blob_buf *b, struct monitor_param *param);
};

#define MONITOR_LIST(name, collect_fn, interval, data_struct, mode_enum) \
    { name, mode_enum, interval, sizeof(data_struct), NULL, collect_fn, NULL }

    #define MAX_PARAMS 32

extern struct monitor_param *registry[MAX_PARAMS];
extern int registry_count;
extern struct ubus_context *ctx;

#endif // STATUS_MANAGER_H