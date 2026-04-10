#ifndef LIST_MANAGER_H
#define LIST_MANAGER_H

#include <stddef.h>

#include "../data_structures/hash_map.h"

typedef struct list_node_t list_node_t;
typedef struct connection_t connection_t;
typedef struct client_waiting_list_node_t client_waiting_list_node_t;

typedef struct list_node_t {
  char* value;
  size_t value_len;
  list_node_t* next;
  list_node_t* prev;
} list_node_t;

typedef struct linked_list_t {
  list_node_t* head;
  list_node_t* tail;
  size_t length;
  hash_map_container_t* client_wait_list;
} linked_list_t;

/*
typedef struct client_waiting_list_node_t {
  client_waiting_list_node_t* next;
  client_waiting_list_node_t* prev;
  connection_t* client;
} client_waiting_list_node_t;
 */

//linked_list_container_t* init_linked_list_container();
void destroy_linked_list_container(linked_list_t* list_container);
linked_list_t* init_linked_list();
void destroy_linked_list(linked_list_t* linked_list);
list_node_t* init_list_node(char* value, size_t value_len);
void destroy_list_node(list_node_t* list_node);
linked_list_t* add_element(linked_list_t* linked_list, char* value, size_t value_len, int append);
int add_element_to_list(linked_list_t* linked_list, char* value, size_t value_len, int append);
list_node_t* get_list_elements(linked_list_t* linked_list, char* key, size_t key_len, int start_index, int end_index, size_t* span);
//client_waiting_list_node_t* init_client_waiting_list(connection_t* client);
//void destroy_client_waiting_list_node(client_waiting_list_node_t* waiting_list_node);

#endif
