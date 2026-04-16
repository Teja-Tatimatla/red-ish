//TODO: error handling (some errors crash the server)
//TODO: write accurate error messages
#include "data_structures/hash_map.h"
#include "epoll_manager/epoll_manager.h"
#include "store/store.h"
#include "./cmd_handler/set_get/set_get.h"
#include "./cmd_handler/lpush_rpush/lpush_rpush.h"
#include "./cmd_handler/blpop_brpop/blpop_brpop.h"
#include "utils/utils.h"

// TODO: Change to gloabl hash map
static const map_operations_t DEFAULT_MAP_OPS = {
    .hash_function = djb2_hash_func,
    .compare_keys  = compare_keys,
    .free_key      = free_key,
    .free_value    = free_value,
    .copy_key      = copy_key,
    .copy_value    = copy_value
};

static const map_operations_t LIST_OPS = {
    .hash_function = djb2_hash_func,
    .compare_keys  = compare_keys,
    .free_key      = free_key,
    .free_value    = free_list_value,
    .copy_key      = copy_key,
    .copy_value    = return_list_value
};

int
main() {

  store.map_container = init_hash_map(&DEFAULT_MAP_OPS);
  store.list_container = init_hash_map(&LIST_OPS);
  store.blpop_wait_manager = init_blpop_wait_manager(&DEFAULT_MAP_OPS);

  if(store.map_container == NULL || store.list_container == NULL || store.blpop_wait_manager == NULL) {
    return 0;
  }
  return epoll_manager();
}
