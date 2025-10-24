#ifndef CPU_H
#define CPU_H
#include "status_manager.h"

#define CPU_HIGH_USAGE_THRESHOLD 85.0

struct cpu_data {
    float usage_percent;
    unsigned long user;
    unsigned long system;
    unsigned long idle;
};

int collect_cpu(struct monitor_param *param);

int cpu_show_ubus_info(struct blob_buf *b, struct monitor_param *param);

#endif // CPU_H