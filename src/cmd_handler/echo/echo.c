#include "../../buffer/buffer.h"
#include "../../resp_parser/resp_parser.h"
#include "../../resp_response_builder/resp_response_builder_utils.h"


int
respond_to_echo(buffer_t* write_buffer, resp_data_t* resp_data) {
  if(resp_data->argc != 2) {
    build_error_response(write_buffer, "ERR incorrect number of arguments for 'ECHO'");
    return 1;
  }
  build_bulk_string_response(write_buffer, resp_data->argv[1], resp_data->argv_len[1]);
  return 1;
}
