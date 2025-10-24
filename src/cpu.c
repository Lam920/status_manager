#include "cpu.h"

int collect_cpu(struct monitor_param *param) {
    struct cpu_data *data = (struct cpu_data *)param->data;
    static unsigned long prev_user = 0, prev_system = 0, prev_idle = 0;
    FILE *f;
    char buf[256];
    unsigned long user, nice, system, idle;
    
    f = fopen("/proc/stat", "r");
    if (!f) return -1;
    
    if (fgets(buf, sizeof(buf), f)) {
        sscanf(buf, "cpu %lu %lu %lu %lu", &user, &nice, &system, &idle);
        
        unsigned long total_diff = (user + system + idle) - (prev_user + prev_system + prev_idle);
        unsigned long idle_diff = idle - prev_idle;
        
        if (total_diff > 0) {
            data->usage_percent = 100.0 * (1.0 - ((float)idle_diff / total_diff));
        }
        
        data->user = user;
        data->system = system;
        data->idle = idle;
        
        prev_user = user;
        prev_system = system;
        prev_idle = idle;
    }
    
    fclose(f);

    if (CPU_HIGH_USAGE_THRESHOLD < data->usage_percent) {
        printf("Warning: High CPU usage detected: %.2f%%\n", data->usage_percent);
        struct blob_buf b;
        blob_buf_init(&b, 0);
        blobmsg_add_double(&b, "cpu_usage_percent", data->usage_percent);
        ubus_send_event(ctx, "status_monitor.cpu", b.head);
        // Here you would normally send this notification via ubus or another mechanism
        blob_buf_free(&b);
    }   

    return 0;
}

int cpu_show_ubus_info(struct blob_buf *b, struct monitor_param *param) {
    struct cpu_data *data = (struct cpu_data *)param->data;
    
    blobmsg_add_double(b, "usage_percent", data->usage_percent);
    blobmsg_add_u32(b, "user", data->user);
    blobmsg_add_u32(b, "system", data->system);
    blobmsg_add_u32(b, "idle", data->idle);
    return 0;
}