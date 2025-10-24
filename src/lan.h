#ifndef LAN_H
#define LAN_H   

#include "status_manager.h"
struct lan_data {
    char interface[16];
    int link_up;
    unsigned long rx_bytes;
    unsigned long tx_bytes;
    int speed_mbps;
};

int collect_lan_status(struct monitor_param *param);

int lan_show_ubus_info(struct blob_buf *b, struct monitor_param *param);

#endif // LAN_H