#include "mesh.h"
void handle_mesh_event_receive(struct ubus_context *ctx,
                                      struct ubus_event_handler *ev,
                                      const char *type,
                                      struct blob_attr *msg) {
    // Handle mesh events if needed
    // For now, just print event received
    printf("Received mesh event: %s\n", type);
}