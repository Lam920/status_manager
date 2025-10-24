#ifndef MESH_H
#define MESH_H
#include "status_manager.h"

void handle_mesh_event_receive(struct ubus_context *ctx,
                                      struct ubus_event_handler *ev,
                                      const char *type,
                                      struct blob_attr *msg);

#endif // MESH_H