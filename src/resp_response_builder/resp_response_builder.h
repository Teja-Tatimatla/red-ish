#ifndef RESP_RESPONSE_BUILDER_H
#define RESP_RESPONSE_BUILDER_H

#include "../resp_parser/resp_parser.h"
#include "../connection/connection.h"

int build_resp_response(connection_t* connection);
#endif
