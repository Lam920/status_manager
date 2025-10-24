#ifndef TEMPERATURE_H
#define TEMPERATURE_H
#include "status_manager.h"

struct temp_data {
    int temp_celsius;
    char zone_name[32];
};

int collect_temperature(struct monitor_param *param);
int temperature_show_ubus_info(struct blob_buf *b, struct monitor_param *param);

#endif // TEMPERATURE_H