#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <stdbool.h>

#include "../connection/connection.h"
#include "../config.h"

int
init_connection_state(connection_state* connection_state) {
  if(connection_state == NULL) {
    return 0;
  }

  connection_state->clinet_blocking_resp_req = (uint8_t *)malloc(MAX_BLOCKING_CMD_LENGTH * sizeof(*connection_state->clinet_blocking_resp_req));
  if(connection_state->clinet_blocking_resp_req == NULL) {
    printf("Failed to allocate memory for client's blocking resp request: %s\n", strerror(errno));
    return 0;
  }
  connection_state->req_len = 0;

  connection_state->is_blocked = false;
  for(size_t i = 0; i < MAX_BLOCKED_ON_LISTS; i++) {
    //connection_state->blocked_on_lists[i] = NULL;
  }
  //connection_state->list_len = 0;
  connection_state->cmd = REDIS_CMD_UNKNOWN;

  return 1;
}

void
destroy_connection_state(connection_state* connection_state) {
  if(connection_state == NULL) {
    return;
  }

  free(connection_state->clinet_blocking_resp_req);
  //free(connection_state->blocked_on_lists);
  return;
}
