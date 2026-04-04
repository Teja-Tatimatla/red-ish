//TODO: error handling (some errors crash the server)
//TODO: write accurate error messages
#include "data_manager/hash_map_manager.h"
#include "data_manager/list_manager.h"
#include "epoll_manager/epoll_manager.h"
#include "store/store.h"

int
main() {
  store.hash_map_store = init_hash_map();
  store.list_container = init_linked_list_container();
  return epoll_manager();
}
