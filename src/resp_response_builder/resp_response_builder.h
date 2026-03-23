#ifndef RESP_RESPONSE_BUILDER_H
#define RESP_RESPONSE_BUILDER_H

#include "../resp_parser/resp_parser.h"

uint8_t* build_resp_response(parsed_resp_data_t* resp_data, size_t* response_len);
#endif
