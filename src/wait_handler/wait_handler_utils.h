#ifndef WAIT_HANDLER_UTILS_H
#define WAIT_HANDLER_UTILS_H

#include "../connection/connection.h"

int init_connection_state(connection_state* connection_state);
void destroy_connection_state(connection_state* connection_state);

#endif
