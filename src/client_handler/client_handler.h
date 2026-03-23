#ifndef CLIENT_HANDLER_H
#define CLIENT_HANDLER_H

#include "../connection/connection.h"
#include "../resp_parser/resp_parser.h"

int read_all(connection_t* connection);
int write_all(connection_t* connection, parsed_resp_data_t* resp_data);
#endif
