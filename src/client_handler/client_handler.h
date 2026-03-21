#ifndef CLIENT_HANDLER_H
#define CLIENT_HANDLER_H

#include "../connection/connection.h"

int read_all(connection_t* connection);
int write_all(connection_t* connection);

#endif
