#include <stdlib.h>

#include "wait_handler.h"

blpop_wait_manager_t*
init_blpop_wait_manager() {
  blpop_wait_manager_t* blpop_wait_manger = calloc(1, sizeof(*blpop_wait_manger));
  if(blpop_wait_manger == NULL) {
    return NULL;
  }

  if((blpop_wait_manger->ready_lists = init_linked_list("blpop", 5)) == NULL) {
    return NULL;
  }

  return blpop_wait_manger;
}
