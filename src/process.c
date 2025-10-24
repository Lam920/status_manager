#include "process.h"


int collect_process_status(struct monitor_param *param) {
    struct process_data *data = (struct process_data *)param->data;
    FILE *f;
    char buf[256];
    
    memset(data, 0, sizeof(struct process_data));
    
    f = fopen("/proc/stat", "r");
    if (!f) return -1;
    
    while (fgets(buf, sizeof(buf), f)) {
        if (sscanf(buf, "processes %d", &data->total) == 1) continue;
        if (sscanf(buf, "procs_running %d", &data->running) == 1) continue;
    }
    fclose(f);
    
    data->sleeping = 0;
    
    return 0;
}

int process_show_ubus_info(struct blob_buf *b, struct monitor_param *param) {
    struct process_data *data = (struct process_data *)param->data;

    blobmsg_add_u32(b, "total", data->total);
    blobmsg_add_u32(b, "running", data->running);
    blobmsg_add_u32(b, "sleeping", data->sleeping);
    return 0;
}