#ifndef RAM_H
#define RAM_H
#include "status_manager.h"

struct ram_data {
    unsigned long total_kb;
    unsigned long free_kb;
    unsigned long available_kb;
    unsigned long cached_kb;
    float usage_percent;
};

int collect_ram(struct monitor_param *param);
int ram_show_ubus_info(struct blob_buf *b, struct monitor_param *param);

#endif // RAM_H