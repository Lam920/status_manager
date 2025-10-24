#ifndef UBUS_H
#define UBUS_H
#include "status_manager.h"

extern int registry_count;
extern struct monitor_param *registry[MAX_PARAMS];

int status_manager_ubus_init(const char *path);
void status_manager_ubus_done();
int status_manager_ubus_event_init();
int monitor_register(const char *name, collector_fn collect, 
                           int interval_ms, void *data, size_t data_size,
                            monitor_mode_t mode);

#endif // UBUS_H