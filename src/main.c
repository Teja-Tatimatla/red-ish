//TODO: error handling (some errors crash the server)
//TODO: write accurate error messages
#include "data_structures/hash_map.h"
#include "data_structures/list_manager.h"
#include "epoll_manager/epoll_manager.h"
#include "store/store.h"
#include "./cmd_handler/set_get/set_get.h"

int
main() {
  store.map_container = init_hash_map(djb2_hash_func, compare_keys,
                                      free_key, free_value, copy_key,
                                      copy_value);
  store.list_container = init_linked_list_container();
  return epoll_manager();
}
