#include "hsi.h"

int collect_hsi_status(struct monitor_param *param) {
    struct hsi_data *data = (struct hsi_data *)param->data;
    FILE *fp;
    char cmd[256];
    char line[256];
    int transmitted = 0, received = 0;
    float latency;
    
    strncpy(data->target, "8.8.8.8", sizeof(data->target));
    data->total_pings = 5;
    
    // Build ping command
    snprintf(cmd, sizeof(cmd), 
             "ping -c %d -W 1 -q %s 2>&1", 
             data->total_pings, data->target);
    
    // Execute ping (can take 5+ seconds in child process)
    fp = popen(cmd, "r");
    if (!fp) {
        strncpy(data->status, "down", sizeof(data->status));
        data->success_count = 0;
        data->fail_count = data->total_pings;
        return -1;
    }
    
    while (fgets(line, sizeof(line), fp) != NULL) {
        if (sscanf(line, "%d packets transmitted, %d received", 
                   &transmitted, &received) == 2) {
            data->success_count = received;
            data->fail_count = transmitted - received;
        }
        
        if (strstr(line, "rtt min/avg/max/mdev") != NULL) {
            char *avg_start = strchr(line, '/');
            if (avg_start) {
                avg_start++;
                avg_start = strchr(avg_start, '/');
                if (avg_start) {
                    avg_start++;
                    if (sscanf(avg_start, "%f/", &latency) == 1) {
                        data->avg_latency_ms = latency;
                    }
                }
            }
        }
    }
    
    pclose(fp);
    
    // Determine status (60% success rate threshold)
    if (data->success_count >= 3) {
        strncpy(data->status, "up", sizeof(data->status));
    } else {
        strncpy(data->status, "down", sizeof(data->status));
    }
    
    data->last_check = time(NULL);
    
    return (data->success_count >= 3) ? 0 : -1;
}

int hsi_show_ubus_info(struct blob_buf *b, struct monitor_param *param) {
    struct hsi_data *data = (struct hsi_data *)param->data;
    blobmsg_add_string(b, "status", data->status);
    blobmsg_add_string(b, "target", data->target);
    blobmsg_add_u32(b, "success_count", data->success_count);
    blobmsg_add_u32(b, "fail_count", data->fail_count);
    blobmsg_add_u32(b, "total_pings", data->total_pings);
    blobmsg_add_double(b, "avg_latency_ms", data->avg_latency_ms);
    blobmsg_add_u64(b, "last_check", data->last_check);
}