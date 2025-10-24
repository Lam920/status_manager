#include "temperature.h"
int collect_temperature(struct monitor_param *param) {
    struct temp_data *data = (struct temp_data *)param->data;
    FILE *f;
    char buf[64];
    
    f = fopen("/sys/class/thermal/thermal_zone0/temp", "r");
    if (!f) {
        data->temp_celsius = -1;
        snprintf(data->zone_name, sizeof(data->zone_name), "thermal_zone0");
    }
    else {
        if (fgets(buf, sizeof(buf), f)) {
            data->temp_celsius = atoi(buf) / 1000;
            snprintf(data->zone_name, sizeof(data->zone_name), "thermal_zone0");
        }
        fclose(f);
    }
    return 0;
}

int temperature_show_ubus_info(struct blob_buf *b, struct monitor_param *param) {
    struct temp_data *data = (struct temp_data *)param->data;

    blobmsg_add_u32(b, "temperature", data->temp_celsius);
    blobmsg_add_string(b, "zone", data->zone_name);
    return 0;
}