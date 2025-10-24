#ifndef HSI_H
#define HSI_H
#include "status_manager.h" 

struct hsi_data {
    char status[8];        // "up" or "down"
    char target[64];       // Ping target
    int success_count;
    int fail_count;
    int total_pings;
    float avg_latency_ms;
    uint64_t last_check;
};

int collect_hsi_status(struct monitor_param *param);
int hsi_show_ubus_info(struct blob_buf *b, struct monitor_param *param);

#endif // HSI_H