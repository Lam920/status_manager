#ifndef PROCESS_H
#define PROCESS_H

#include "status_manager.h"

struct process_data {
    int total;
    int running;
    int sleeping;
    int zombie;
};

int collect_process_status(struct monitor_param *param);
int process_show_ubus_info(struct blob_buf *b, struct monitor_param *param);

#endif // PROCESS_H
