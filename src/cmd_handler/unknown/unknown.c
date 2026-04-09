#include "../../buffer/buffer.h"
#include "../../resp_response_builder/resp_response_builder_utils.h"

int
respond_to_unknown_cmd(buffer_t* write_buffer) {
  build_error_response(write_buffer, "ERR unknown command");
  return 1;
}
