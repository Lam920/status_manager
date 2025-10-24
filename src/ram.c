#include "ram.h"

int collect_ram(struct monitor_param *param) {
    struct ram_data *data = (struct ram_data *)param->data;
    FILE *f;
    char buf[256];
    
    f = fopen("/proc/meminfo", "r");
    if (!f) return -1;
    
    while (fgets(buf, sizeof(buf), f)) {
        if (sscanf(buf, "MemTotal: %lu kB", &data->total_kb) == 1) continue;
        if (sscanf(buf, "MemFree: %lu kB", &data->free_kb) == 1) continue;
        if (sscanf(buf, "MemAvailable: %lu kB", &data->available_kb) == 1) continue;
        if (sscanf(buf, "Cached: %lu kB", &data->cached_kb) == 1) continue;
    }
    
    if (data->total_kb > 0) {
        data->usage_percent = 100.0 * (1.0 - ((float)data->available_kb / data->total_kb));
    }
    
    fclose(f);
    return 0;
}

int ram_show_ubus_info(struct blob_buf *b, struct monitor_param *param) {
    struct ram_data *data = (struct ram_data *)param->data;

    blobmsg_add_u32(b, "total_kb", data->total_kb);
    blobmsg_add_u32(b, "free_kb", data->free_kb);
    blobmsg_add_u32(b, "available_kb", data->available_kb);
    blobmsg_add_u32(b, "cached_kb", data->cached_kb);   
    blobmsg_add_double(b, "usage_percent", data->usage_percent);
    
    return 0;
}