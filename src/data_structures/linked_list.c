#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#include "linked_list.h"

void destroy_list_node(list_node_t* list_node);
void destroy_linked_list(linked_list_t* linked_list);

linked_list_t*
init_linked_list(char* key, size_t key_len) {
  linked_list_t* linked_list = calloc(1, sizeof(*linked_list));
  if(linked_list == NULL) {
    printf("Failed to allocate memory for linked list: %s\n", strerror(errno));
    return NULL;
  }

  linked_list->key = calloc(key_len + 1, sizeof(char));
  if(linked_list->key == NULL) {
    printf("Failed to allocate memory for node value: %s\n", strerror(errno));
    free(linked_list);
    return NULL;
  }
  memcpy(linked_list->key, key, key_len);
  linked_list->key[key_len] = '\0';
  linked_list->key_len = key_len;

  linked_list->client_wait_list = calloc(1, sizeof(*linked_list->client_wait_list));
  if(linked_list->client_wait_list == NULL) {
    return NULL;
  }

  return linked_list;
}

void
destroy_linked_list(linked_list_t* linked_list) {
  if(linked_list == NULL) {
    return;
  }

  list_node_t* curr_list_node = linked_list->head;
  while(curr_list_node != NULL) {
    list_node_t* next = curr_list_node->next;
    destroy_list_node(curr_list_node);
    curr_list_node = next;
  }

  free(linked_list->key);
  free(linked_list);
}

static list_node_t*
init_list_node(void* value, size_t value_len, int ref) {
  list_node_t* list_node = calloc(1, sizeof(*list_node));
  if(list_node == NULL) {
    printf("Failed to allocate memory for linked list node: %s\n", strerror(errno));
    return NULL;
  }

  // If value is not reference type make a deep copy
  if(ref == 0) {
    list_node->value = calloc(value_len + 1, sizeof(*list_node->value));
    if(list_node->value == NULL) {
      printf("Failed to allocate memory for node value: %s\n", strerror(errno));
      free(list_node);
      return NULL;
    }
    memcpy(list_node->value, value, value_len);
    ((char *)list_node->value)[value_len] = '\0';
    list_node->value_len = value_len;
  } else {
    list_node->value = value;
  }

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

int
add_element(linked_list_t* linked_list, void* value, size_t value_len, int append, int ref) {
  if(value == NULL || linked_list == NULL) {
    return 0;
  }

  list_node_t* new_node = init_list_node(value, value_len, ref);
  if(new_node == NULL) {
    return 0;
  }

  // Rewrite, awkward and cluttered
  if(append == 1) {
    // Case when list has zero elements
    if(linked_list->length == 0) {
      linked_list->head = new_node;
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
    // Case when list has zero elements
    if(linked_list->length == 0) {
      linked_list->head = new_node;
      linked_list->tail = new_node;
      linked_list->length += 1;
      return 1;
    }

    new_node->next = linked_list->head;
    linked_list->head->prev = new_node;
    linked_list->head = new_node;

    linked_list->length += 1;
    return 1;
  }

  return 1;
}


// direction 1 is right (tail)
// direction 0 is left (head)
int
pop_elements_from_list(linked_list_t* linked_list, size_t span, int direction) {
  if(linked_list == NULL || linked_list->length == 0 || span == 0) {
    return 0;
  }

  if(span > linked_list->length) {
    span = linked_list->length;
  }

  if (span == linked_list->length) {
    list_node_t* curr = linked_list->head;
    while (curr != NULL) {
      list_node_t* next = curr->next;
      destroy_list_node(curr);
      curr = next;
    }
    linked_list->head = NULL;
    linked_list->tail = NULL;
    linked_list->length = 0;
    return 1;
  }

  if(direction == 0) {
    list_node_t* curr = linked_list->head;
    for(size_t i = 0; i < span && curr!= NULL; i++) {
      list_node_t* next = curr->next;
      destroy_list_node(curr);
      curr = next;
      linked_list->length--;
    }

    linked_list->head = curr;
    linked_list->head->prev = NULL;
    return 1;
  }

  list_node_t* curr = linked_list->tail;
  for(size_t i = 0; i < span && curr != NULL; i++) {
    list_node_t* prev = curr->prev;
    destroy_list_node(curr);
    curr = prev;
    linked_list->length--;
  }
  linked_list->tail = curr;
  linked_list->tail->next = NULL;
  return 1;
}

// Implement getting elements from the list
// When return value is NULL send empty array *0\r\n
list_node_t*
get_list_elements(linked_list_t* linked_list, char* key, size_t key_len, int start_index, int end_index, size_t* span) {
  if(key == NULL) {
    return NULL;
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
