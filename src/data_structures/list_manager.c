#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#include "list_manager.h"
#include "../config.h"

void destroy_list_node(list_node_t* list_node);
void destroy_linked_list(linked_list_t* linked_list);
void destroy_client_waiting_list_node(client_waiting_list_node_t* waiting_list_node);

linked_list_container_t*
init_linked_list_container() {
  linked_list_container_t* list_container = (linked_list_container_t *)malloc(sizeof(*list_container));
  if(list_container == NULL) {
    printf("Failed to initialize the linked list container for RPUSH: %s\n", strerror(errno));
    return NULL;
  }

  list_container->linked_lists = (linked_list_t **)malloc(INITIAL_NUMBER_OF_LISTS * sizeof(*list_container->linked_lists));
  if(list_container->linked_lists == NULL) {
    printf("failed to initialize linked list array: %s\n", strerror(errno));
    free(list_container);
    return NULL;
  }

  for(size_t i = 0; i < INITIAL_NUMBER_OF_LISTS; i++) {
    list_container->linked_lists[i] = NULL;
  }

  list_container->capacity = INITIAL_NUMBER_OF_LISTS;
  list_container->length = 0;

  return list_container;
}

void
destroy_linked_list_container(linked_list_container_t* list_container) {
  if(list_container == NULL) {
    return;
  }

  for(size_t i = 0; i < list_container->capacity; i++) {
    if(list_container->linked_lists[i] != NULL) {
      destroy_linked_list(list_container->linked_lists[i]);
    }
  }

  free(list_container->linked_lists);
  free(list_container);
}

linked_list_t*
init_linked_list(char* key, size_t key_len) {
  linked_list_t* linked_list = (linked_list_t *)malloc(sizeof(*linked_list));
  if(linked_list == NULL) {
    printf("Failed to allocate memory for linked list: %s\n", strerror(errno));
    return NULL;
  }

  linked_list->key = (char *)malloc(key_len + 1);
  if(linked_list->key == NULL) {
    printf("Failed to allocate memory for list key: %s\n", strerror(errno));
    free(linked_list);
    return NULL;
  }
  memcpy(linked_list->key, key, key_len);
  linked_list->key[key_len] = '\0';

  linked_list->key_len = key_len;
  linked_list->head = NULL;
  linked_list->tail = NULL;
  linked_list->length = 0;

  linked_list->client_waiting_list_head = NULL;
  linked_list->client_waiting_list_tail = NULL;
  linked_list->waiting_clients_len = 0;

  return linked_list;
}

void
destroy_linked_list(linked_list_t* linked_list) {
  if(linked_list == NULL) {
    return;
  }

  if(linked_list->key != NULL) {
    free(linked_list->key);
  }

  list_node_t* curr_list_node = linked_list->head;
  while(curr_list_node != NULL) {
    list_node_t* next = curr_list_node->next;
    destroy_list_node(curr_list_node);
    curr_list_node = next;
  }

  client_waiting_list_node_t* curr_waiting_list_node = linked_list->client_waiting_list_head;
  while(curr_waiting_list_node != NULL) {
    client_waiting_list_node_t* next = curr_waiting_list_node->next;
    destroy_client_waiting_list_node(curr_waiting_list_node);
    curr_waiting_list_node = next;
  }

  free(linked_list);
}

list_node_t*
init_list_node(char* value, size_t value_len) {
  list_node_t* list_node = (list_node_t *)malloc(sizeof(*list_node));
  if(list_node == NULL) {
    printf("Failed to allocate memory for linked list node: %s\n", strerror(errno));
    return NULL;
  }

  list_node->value = (char *)malloc(value_len + 1);
  if(list_node->value == NULL) {
    printf("Failed to allocate memory for node value: %s\n", strerror(errno));
    free(list_node);
    return NULL;
  }
  memcpy(list_node->value, value, value_len);
  list_node->value[value_len] = '\0';

  list_node->value_len = value_len;
  list_node->next = NULL;
  list_node->prev = NULL;

  return list_node;
}

void
destroy_list_node(list_node_t* list_node) {
  if(list_node == NULL) {
    return;
  }

  if(list_node->value != NULL) {
    free(list_node->value);
  }

  free(list_node);
  return;
}

client_waiting_list_node_t*
init_client_waiting_list(connection_t* client) {
  client_waiting_list_node_t* waiting_list_node = (client_waiting_list_node_t *)malloc(sizeof(*waiting_list_node));
  if(waiting_list_node == NULL) {
    printf("Failed to allocate memory for clinet waiting list node: %s\n", strerror(errno));
    return NULL;
  }

  waiting_list_node->client = client;
  waiting_list_node->next = NULL;
  waiting_list_node->prev = NULL;
  return waiting_list_node;
}

void
destroy_client_waiting_list_node(client_waiting_list_node_t* waiting_list_node) {
  if(waiting_list_node == NULL) {
    return;
  }

  if(waiting_list_node->client != NULL) {
    free(waiting_list_node->client);
  }

  free(waiting_list_node);
  return;
}

int
add_capacity_to_list_container(linked_list_container_t* list_container) {
  if(list_container == NULL) {
    return -1;
  }

  if(list_container->length < list_container->capacity) {
    return 0;
  }

  size_t new_capacity = list_container->capacity * 2;
  linked_list_t** expanded_linked_lsits = (linked_list_t **)realloc(list_container->linked_lists, new_capacity * sizeof(linked_list_t*));
  if(expanded_linked_lsits == NULL) {
    printf("Failed to re-allocate memory to link lists: %s\n", strerror(errno));
    return -1;
  } else {
    list_container->linked_lists = expanded_linked_lsits;
  }

  for(size_t i = list_container->capacity; i < new_capacity; i++) {
      expanded_linked_lsits[i] = NULL;
  }

  list_container->capacity *= 2;

  return 1;
}

linked_list_t*
add_element(linked_list_container_t* list_container, char* key, size_t key_len, char* value, size_t value_len, int append) {
  if(list_container == NULL || key == NULL) {
    return NULL;
  }

  linked_list_t** linked_lists = list_container->linked_lists;

  linked_list_t* linked_list = NULL;
  for(size_t i = 0; i < list_container->length; i++) {
    if(key_len == linked_lists[i]->key_len &&
      strncmp(key, linked_lists[i]->key, key_len) == 0) {
        linked_list = linked_lists[i];
        break;
    }
  }


  if(linked_list != NULL) {
    list_node_t* new_node = init_list_node(value, value_len);
    if(new_node == NULL) {
      return NULL;
    }

    // Rewrite, awkward and cluttered
    if(append == 1) {
      // Case when list has zero elements
      if(linked_list->length == 0) {
        linked_list->head = new_node;
        linked_list->tail = new_node;
        linked_list->length += 1;
        return linked_list;
      }

      new_node->prev = linked_list->tail;
      linked_list->tail->next = new_node;
      linked_list->tail = new_node;

      linked_list->length += 1;
      return linked_list;
    } else {
      // Case when list has zero elements
      if(linked_list->length == 0) {
        linked_list->head = new_node;
        linked_list->length += 1;
        return linked_list;
      }

      new_node->next = linked_list->head;
      linked_list->head->prev = new_node;
      linked_list->head = new_node;

      linked_list->length += 1;
      return linked_list;
    }
  }


  linked_list = init_linked_list(key, key_len);
  if(linked_list == NULL) {
    return NULL;
  }

  // check for insufficient capacity
  if(list_container->length == list_container->capacity) {
    int list_expansion_status = add_capacity_to_list_container(list_container);
    if(list_expansion_status == -1) {
      return NULL;
    }
  }

  // Refresh the local pointer array in case realloc moved it
  linked_lists = list_container->linked_lists;

  linked_lists[list_container->length] = linked_list;
  list_container->length += 1;

  list_node_t* first_node = init_list_node(value, value_len);
  if(first_node == NULL) {
    return NULL;
  }

  linked_list->head = first_node;
  linked_list->tail = first_node;
  linked_list->length += 1;

  return linked_list;
}

int
add_element_to_list(linked_list_t* linked_list, char* value, size_t value_len, int append) {
  if(linked_list == NULL || value == NULL) {
    return 0;
  }

  list_node_t* new_node = init_list_node(value, value_len);
  if(new_node == NULL) {
    return 0;
  }

  if(append == 1) {
    if(linked_list->tail == NULL) {
      linked_list->head->next = new_node;
      new_node->prev = linked_list->head;
      linked_list->tail = new_node;

      linked_list->length += 1;
      return 1;
    }
    new_node->prev = linked_list->tail;
    linked_list->tail->next = new_node;
    linked_list->tail = new_node;

    linked_list->length += 1;
    return 1;
  } else {
    new_node->next = linked_list->head;
    linked_list->head->prev = new_node;
    linked_list->head = new_node;

    linked_list->length += 1;
    return 1;
  }

}

// Implement getting elements from the list
// When return value is NULL send empty array *0\r\n
list_node_t*
get_list_elements(linked_list_container_t* list_container, char* key, size_t key_len, int start_index, int end_index, size_t* span) {
  if(list_container == NULL) {
    return NULL;
  }

  linked_list_t** linked_lists = list_container->linked_lists;
  linked_list_t* linked_list = NULL;
  for(size_t i = 0; i < list_container->length; i++) {
    if(linked_lists[i]->key_len == key_len &&
      strncmp(linked_lists[i]->key, key, key_len) == 0) {
      linked_list = linked_lists[i];
      break;
    }
  }

  if(linked_list == NULL || linked_list->length == 0) {
    return NULL;
  }

  // How LRANGE operates:
  // * When start_index is negative and goes beyond zero, it
  // sets start_index to zero. end_index that is negative must never go beyond zero. (This applies to -ve indices)
  // * When end_index is greater than length, the index is set to the last element. start_index should never
  // go beyond length - 1. (This applies to +ve in indices)
  // * end_index must always be greater than start_index (in case of negative indices, apply this rule after converting to +ve indices)
  if(end_index > (int)(linked_list->length - 1)) {
    printf("%zu list length\n", linked_list->length);
    end_index = linked_list->length - 1;
  }

  if(start_index > (int)(linked_list->length - 1)) {
    return NULL;
  }

  // Convert -ve start_index to +ve equivalent
  if(start_index < 0) {
    start_index += (int)linked_list->length;
    if(start_index < 0) {
      start_index = 0;
    }
  }

  // Convert -ve end_index to +ve equivalent
  if(end_index < 0) {
    end_index += (int)linked_list->length;
    if(end_index < 0) {
      return NULL;
    }
  }

  if(start_index > end_index) {
    return NULL;
  }

  *span = end_index - start_index;

  list_node_t* node = linked_list->head;
  for(size_t i = 0; i < start_index; i++) {
    node = node->next;
  }

  return node;
}
