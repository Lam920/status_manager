#include "lan.h"

int collect_lan_status(struct monitor_param *param) {
    struct lan_data *data = (struct lan_data *)param->data;
    FILE *f;
    char buf[256];
    char path[128];
    
    strncpy(data->interface, "eth0", sizeof(data->interface));
    
    snprintf(path, sizeof(path), "/sys/class/net/%s/operstate", data->interface);
    f = fopen(path, "r");
    if (f) {
        if (fgets(buf, sizeof(buf), f)) {
            data->link_up = (strncmp(buf, "up", 2) == 0);
        }
        fclose(f);
    }
    
    snprintf(path, sizeof(path), "/sys/class/net/%s/statistics/rx_bytes", data->interface);
    f = fopen(path, "r");
    if (f) {
        fscanf(f, "%lu", &data->rx_bytes);
        fclose(f);
    }
    
    snprintf(path, sizeof(path), "/sys/class/net/%s/statistics/tx_bytes", data->interface);
    f = fopen(path, "r");
    if (f) {
        fscanf(f, "%lu", &data->tx_bytes);
        fclose(f);
    }
    
    snprintf(path, sizeof(path), "/sys/class/net/%s/speed", data->interface);
    f = fopen(path, "r");
    if (f) {
        fscanf(f, "%d", &data->speed_mbps);
        fclose(f);
    }
    
    return 0;
}

int lan_show_ubus_info(struct blob_buf *b, struct monitor_param *param) {
    struct lan_data *data = (struct lan_data *)param->data;

    blobmsg_add_string(b, "interface", data->interface);
    blobmsg_add_u8(b, "link_up", data->link_up);
    blobmsg_add_u64(b, "rx_bytes", data->rx_bytes);
    blobmsg_add_u64(b, "tx_bytes", data->tx_bytes);
    blobmsg_add_u32(b, "speed_mbps", data->speed_mbps);
    
    return 0;
}