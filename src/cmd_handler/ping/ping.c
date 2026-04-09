#include "../../buffer/buffer.h"
#include "../../resp_parser/resp_parser.h"
#include "../../resp_response_builder/resp_response_builder_utils.h"

int
respond_to_ping(buffer_t* write_buffer, resp_data_t* resp_data) {
  if(resp_data->argc != 1) {
    build_error_response(write_buffer, "ERR incorrect number of arguments for 'PING'");
    return 1;
  }
  build_simple_string_response(write_buffer, "PONG", 4);
  return 1;
}
