#include "ubus.h"


struct ubus_context *ctx;
struct monitor_param *registry[MAX_PARAMS];
int registry_count = 0;

struct monitor_list monitors_params_list[] = {
    { TEMPERATURE, "temperature", MODE_INLINE, 5000, sizeof(struct temp_data), NULL, collect_temperature, temperature_show_ubus_info },
    { CPU, "cpu", MODE_INLINE, 1000, sizeof(struct cpu_data), NULL, collect_cpu, cpu_show_ubus_info },
    { RAM, "ram", MODE_INLINE, 2000, sizeof(struct ram_data), NULL, collect_ram, ram_show_ubus_info },
    { PROCESS, "process", MODE_FORKED, 3000, sizeof(struct process_data), NULL, collect_process_status, process_show_ubus_info },
    { LAN, "lan", MODE_FORKED, 2000, sizeof(struct lan_data), NULL, collect_lan_status, lan_show_ubus_info },
    { HSI, "hsi", MODE_FORKED, 30000, sizeof(struct hsi_data), NULL, collect_hsi_status, hsi_show_ubus_info },
    { __PARAM_ID_MAX, NULL, 0, 0, 0, NULL, NULL, NULL }
};

#if 0
struct param_callback_map param_callbacks[] = {
    { TEMPERATURE, "temperature", temperature_show_ubus_info },
    { CPU, "cpu", cpu_show_ubus_info },
    { RAM, "ram", ram_show_ubus_info },
    { PROCESS, "process", process_show_ubus_info },
    { LAN, "lan", lan_show_ubus_info },
    { HSI, "hsi", hsi_show_ubus_info },
    { __PARAM_ID_MAX, NULL, NULL }
};
#endif

static int found_param_callback_id_by_name(const char *name) {
    for (int i = 0; monitors_params_list[i].name != NULL; i++) {
        if (strcmp(monitors_params_list[i].name, name) == 0) {
            return monitors_params_list[i].id;
        }
    }
    return -1; // Not found
}

static int ubus_list_params(struct ubus_context *ctx, struct ubus_object *obj,
                           struct ubus_request_data *req, const char *method,
                           struct blob_attr *msg) {
    struct blob_buf b = {};
    void *arr;
    
    blob_buf_init(&b, 0);
    arr = blobmsg_open_array(&b, "params");
    
    for (int i = 0; i < registry_count; i++) {
        void *tbl = blobmsg_open_table(&b, NULL);
        blobmsg_add_string(&b, "name", registry[i]->name);
        blobmsg_close_table(&b, tbl);
    }
    
    blobmsg_close_array(&b, arr);
    ubus_send_reply(ctx, req, b.head);
    blob_buf_free(&b);
    
    return UBUS_STATUS_OK;
}

/* ============================================
 * Forked Collection Process Handler
 * ============================================ */

// Child process: collect data and write to temp file
static void forked_collector_child(struct monitor_param *param) {
    FILE *f;
    
    // Collect data
    int result = param->collect(param);
    
    // Write result to temp file
    f = fopen(param->temp_file, "w");
    if (f) {
        fwrite(&result, sizeof(int), 1, f);
        fwrite(param->data, param->data_size, 1, f);
        fclose(f);
    }
    else {
        printf("Cannot open file to write for child\n");
    }
    
    // Child exits here
    exit(result == 0 ? 0 : 1);
}

// Parent process: child finished, read results
static void forked_collector_done(struct uloop_process *proc, int ret) {
    struct monitor_param *param = container_of(proc, struct monitor_param, process);
    FILE *f;
    int result;
    
    param->collecting = 0;
    param->child_pid = 0;
    
    // Check if child exited normally
    if (WIFEXITED(ret)) {
        int exit_code = WEXITSTATUS(ret);
        
        // Read data from temp file
        f = fopen(param->temp_file, "r");
        if (f) {
            fread(&result, sizeof(int), 1, f);
            fread(param->data, param->data_size, 1, f);
            fclose(f);
            unlink(param->temp_file); // Clean up temp file
            
            if (exit_code == 0) {
                param->last_update = time(NULL);
                param->error_count = 0;
            } else {
                param->error_count++;
                fprintf(stderr, "Collector %s failed (errors: %d)\n", 
                        param->name, param->error_count);
            }
        }
    } else if (WIFSIGNALED(ret)) {
        // Child was killed by signal
        param->error_count++;
        fprintf(stderr, "Collector %s killed by signal %d\n", 
                param->name, WTERMSIG(ret));
        unlink(param->temp_file);
    }
}

/* ============================================
 * Timer Callback
 * ============================================ */

static void param_timeout_cb(struct uloop_timeout *timeout) {
    struct monitor_param *param = container_of(timeout, struct monitor_param, timeout);
    pid_t pid;
    
    if (!param->enabled) {
        uloop_timeout_set(&param->timeout, param->interval_ms);
        return;
    }
    
    if (param->collecting) {
        // Previous collection still running, skip this cycle
        fprintf(stderr, "Skipping %s - previous collection still running\n", param->name);
        uloop_timeout_set(&param->timeout, param->interval_ms);
        return;
    }
    
    if (param->mode == MODE_INLINE) {
        // Fast collector - run directly in callback
        if (param->collect(param) == 0) {
            param->last_update = time(NULL);
            param->error_count = 0;
        } else {
            param->error_count++;
            fprintf(stderr, "Failed to collect %s (errors: %d)\n", 
                    param->name, param->error_count);
        }
    } else {
        // Slow collector - fork child process
        param->collecting = 1;
        
        pid = fork();
        if (pid == 0) {
            // Child process
            forked_collector_child(param);
            // Never returns
        } else if (pid > 0) {
            // Parent process
            /* Add child process info to manage */
            param->child_pid = pid;
            param->process.pid = pid;
            param->process.cb = forked_collector_done;
            uloop_process_add(&param->process);
        } else {
            // Fork failed
            param->collecting = 0;
            param->error_count++;
            fprintf(stderr, "Failed to fork for %s: %s\n", 
                    param->name, strerror(errno));
        }
    }
    
    // Re-schedule timer
    uloop_timeout_set(&param->timeout, param->interval_ms);
}

/* ============================================
 * Monitor Parameter Registry System
 * ============================================ */
int monitor_register(const char *name, collector_fn collect, 
                           int interval_ms, void *data, size_t data_size,
                            monitor_mode_t mode) {
    if (registry_count >= MAX_PARAMS) {
        fprintf(stderr, "Registry full, cannot add %s\n", name);
        return -1;
    }
    
    struct monitor_param *param = calloc(1, sizeof(struct monitor_param));
    if (!param) return -1;
    
    param->name = strdup(name);
    param->collect = collect;
    param->data = data;
    param->data_size = data_size;
    param->interval_ms = interval_ms;
    param->mode = mode;
    param->enabled = 1;
    param->timeout.cb = param_timeout_cb;
    
    // Create temp file path for IPC
    if (mode == MODE_FORKED) {
        snprintf(param->temp_file, sizeof(param->temp_file), 
                 "/tmp/monitor_%s.tmp", name);
    }
    
    registry[registry_count++] = param;
    
    // Start timer
    uloop_timeout_set(&param->timeout, 100);
    
    printf("Registered monitor: %s (interval: %dms, mode: %s)\n", 
           name, interval_ms, mode == MODE_INLINE ? "inline" : "forked");
    return 0;
}

static struct monitor_param *monitor_find(const char *name) {
    for (int i = 0; i < registry_count; i++) {
        if (strcmp(registry[i]->name, name) == 0) {
            return registry[i];
        }
    }
    return NULL;
}

/* ============================================
 * UBUS Interface
 * ============================================ */

static const struct blobmsg_policy param_policy[] = {
    [PARAM_NAME] = { .name = "name", .type = BLOBMSG_TYPE_STRING },
};

static int ubus_get_param(struct ubus_context *ctx, struct ubus_object *obj,
                         struct ubus_request_data *req, const char *method,
                         struct blob_attr *msg) {
    struct blob_attr *tb[__PARAM_MAX];
    struct blob_buf b = {};
    const char *param_name;
    struct monitor_param *param;
    
    blobmsg_parse(param_policy, __PARAM_MAX, tb, blob_data(msg), blob_len(msg));
    
    if (!tb[PARAM_NAME]) {
        return UBUS_STATUS_INVALID_ARGUMENT;
    }
    
    param_name = blobmsg_get_string(tb[PARAM_NAME]);
    param = monitor_find(param_name);
    
    if (!param) {
        return UBUS_STATUS_NOT_FOUND;
    }
    
    blob_buf_init(&b, 0);
    
    param_ids_t param_id = found_param_callback_id_by_name(param_name);
    if (param_id == -1 || param_id >= __PARAM_ID_MAX || monitors_params_list[param_id].show_ubus_info == NULL) {
        blob_buf_free(&b);
        return UBUS_STATUS_NOT_FOUND;
    }

    monitors_params_list[param_id].show_ubus_info(&b, param);
    
    blobmsg_add_u64(&b, "last_update", param->last_update);
    blobmsg_add_u8(&b, "collecting", param->collecting);
    if (param->child_pid > 0) {
        blobmsg_add_u32(&b, "child_pid", param->child_pid);
    }
    
    ubus_send_reply(ctx, req, b.head);
    blob_buf_free(&b);
    
    return UBUS_STATUS_OK;
}


struct ubus_method status_methods[] = {
    UBUS_METHOD("get", ubus_get_param, param_policy),
    UBUS_METHOD_NOARG("list", ubus_list_params),
};

struct ubus_object_type status_object_type =
    UBUS_OBJECT_TYPE("status_monitor", status_methods);

struct ubus_object status_object = {
    .name = "status_monitor",
    .type = &status_object_type,
    .methods = status_methods,
    .n_methods = ARRAY_SIZE(status_methods),
};

static void status_manager_add_object(struct ubus_object *obj) {
    if (ubus_add_object(ctx, obj)) {
        fprintf(stderr, "Failed to add ubus object\n");
    }
}

int status_manager_ubus_init(const char *path) {
    uloop_init();
    // Connect to ubus
    ctx = ubus_connect(path);
    if (!ctx) {
        fprintf(stderr, "Failed to connect to ubus\n");
        return -1;
    }

    ubus_add_uloop(ctx);

    // Register all monitors from monitors_params_list
    for (size_t i = 0; i < sizeof(monitors_params_list)/sizeof(monitors_params_list[0]) - 1; i++) {
        void *data = calloc(1, monitors_params_list[i].data_size);
        monitor_register(
            monitors_params_list[i].name,
            monitors_params_list[i].collect,
            monitors_params_list[i].interval_ms,
            data,
            monitors_params_list[i].data_size,
            monitors_params_list[i].mode
        );
    }

    // Register ubus object
    status_manager_add_object(&status_object);

    return 0;
}

/* ============================================
 * Event handlers and Callbacks
 * ============================================ */

static struct ubus_event_handler mesh_event_handler = {
    .cb = handle_mesh_event_receive,
};

int status_manager_ubus_event_init() {
    const char *event = "status_monitor.mesh";
    int ret = 0;

    ret = ubus_register_event_handler(ctx, &mesh_event_handler, event);
    if (ret) {
        fprintf(stderr, "Failed to register ubus event handler: %d\n", ret);
        return ret;
    }

    return 0;
}

void status_manager_ubus_done() {
    ubus_free(ctx);
}