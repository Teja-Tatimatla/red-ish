#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#include "resp_response_builder.h"
#include "../connection/connection.h"
#include "../store/store.h"
#include "../data_structures/hash_map.h"
#include "../data_structures/linked_list.h"

#include "../cmd_handler/ping/ping.h"
#include "../cmd_handler/echo/echo.h"
#include "../cmd_handler/set_get/set_get.h"
#include "../cmd_handler/lpush_rpush/lpush_rpush.h"
#include "../cmd_handler/lrange/lrange.h"
#include "../cmd_handler/llen/llen.h"
#include "../cmd_handler/lpop/lpop.h"
#include "../cmd_handler/blpop_brpop/blpop_brpop.h"
#include "../cmd_handler/unknown/unknown.h"
#include "../store/store.h"

int
build_resp_response(connection_t* connection) {
  if(connection == NULL || connection->resp_data == NULL) {
    return 0;
  }

  buffer_t* write_buffer = connection->write_buffer;
  resp_data_t* resp_data = connection->resp_data;
  hash_map_container_t* map_container = store.map_container;
  hash_map_container_t* list_container = store.list_container;

  switch(resp_data->cmd) {
    case REDIS_CMD_PING:
      return respond_to_ping(write_buffer, resp_data);

    case REDIS_CMD_ECHO:
      return respond_to_echo(write_buffer, resp_data);

    case REDIS_CMD_SET:
      return respond_to_set(write_buffer, resp_data, map_container);

    case REDIS_CMD_GET:
      return respond_to_get(write_buffer, resp_data, map_container);

    case REDIS_CMD_RPUSH:
      return respond_to_rpush_lpush(write_buffer, list_container, resp_data, 1);

    case REDIS_CMD_LPUSH:
      return respond_to_rpush_lpush(write_buffer, list_container, resp_data, 0);

    case REDIS_CMD_LRANGE:
      return respond_to_lrange(write_buffer, resp_data, list_container);

    case REDIS_CMD_LLEN:
      return respond_to_llen(write_buffer, resp_data, list_container);

    case REDIS_CMD_LPOP:
      return respond_to_lpop(write_buffer, resp_data, list_container);

    case REDIS_CMD_BLPOP:
      return respond_to_blpop_brpop(connection, resp_data, list_container, 0);

    case REDIS_CMD_BRPOP:
      return respond_to_blpop_brpop(connection, resp_data, list_container, 1);

    case REDIS_CMD_UNKNOWN:
    default:
      return respond_to_unknown_cmd(write_buffer);
  }

  return 0;
}
