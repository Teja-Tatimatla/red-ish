// TODO: Work on thsi API, this is revealing too much
// TODO: Implement opaque pointer
// TODO: Make the linked list generic
#ifndef LIST_MANAGER_H
#define LIST_MANAGER_H

#include <stddef.h>

#include "../data_structures/hash_map.h"

typedef struct connection_t connection_t;
typedef struct linked_list_t linked_list_t;

typedef void* (*copy_list_value_t)(void* value, int ref);
typedef void* (*free_list_value_t)(void* value, int ref);

typedef struct list_node_t {
  void* value;
  size_t value_len;
  struct list_node_t* next;
  struct list_node_t* prev;
} list_node_t;


typedef struct linked_list_t {
  list_node_t* head;
  list_node_t* tail;
  char* key;
  size_t key_len;
  size_t length;
  linked_list_t* client_wait_list;
} linked_list_t;

void destroy_linked_list_container(linked_list_t* list_container);
linked_list_t* init_linked_list(char* key, size_t key_len);
linked_list_t* init_linked_list_empty();
void destroy_linked_list(linked_list_t* linked_list);
list_node_t* add_element(linked_list_t* linked_list, void* value, size_t value_len, int append, int ref);
list_node_t* get_list_elements(linked_list_t* linked_list, char* key, size_t key_len, int start_index, int end_index, size_t* span);
int pop_elements_from_list(linked_list_t* linked_list, size_t span, int direction);
int pop_at_index(linked_list_t* linked_list, size_t index);

// Used in resp_response_builder_utils -> API shouldn't expose this, bad design
void destroy_list_node(list_node_t* list_node);
#endif
