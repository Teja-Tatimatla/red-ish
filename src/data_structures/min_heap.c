#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "min_heap.h"
#include "../config.h"


typedef struct heap_ops_t {
  comapre_heap_nodes_t compare_nodes;
} heap_ops_t;

struct min_heap_t{
  void** min_heap;
  size_t capacity;
  size_t length;
  heap_ops_t heap_ops;
};

min_heap_t*
init_min_heap(comapre_heap_nodes_t compare_nodes) {
  min_heap_t* min_heap = calloc(1, sizeof(*min_heap));
  if(min_heap == NULL) {
    return 0;
  }

  min_heap->min_heap = calloc(INITIAL_MIN_HEAP_CAPACITY, sizeof(*min_heap->min_heap));
  if(min_heap->min_heap == NULL) {
    free(min_heap);
    return 0;
  }

  min_heap->capacity = INITIAL_MIN_HEAP_CAPACITY;
  min_heap->heap_ops.compare_nodes = compare_nodes;
  min_heap->length = 1;
  return min_heap;
}

void
destroy_min_heap(min_heap_t* min_heap) {
  if(min_heap == NULL) {
    return;
  }

  if(min_heap->min_heap != NULL) {
    free(min_heap->min_heap);
  }
  free(min_heap);
}

int
check_heap_resize(min_heap_t* min_heap) {
  if(min_heap == NULL) {
    return 0;
  }

  if(min_heap->length < min_heap->capacity) {
    return 1;
  }

  size_t new_capacity = min_heap->capacity * 2;
  void** new_min_heap = realloc(min_heap->min_heap, new_capacity * sizeof(*new_min_heap));
  if(new_min_heap == NULL) {
    return 0;
  }

  memset(new_min_heap + min_heap->capacity, 0, (new_capacity - min_heap->capacity) * sizeof(void*));

  min_heap->min_heap = new_min_heap;
  min_heap->capacity = new_capacity;
  return 1;
}

int
push_min_heap(min_heap_t* min_heap, void* node) {
  if(min_heap == NULL || node == NULL) {
    return 0;
  }

  if(check_heap_resize(min_heap) == 0) {
    return 0;
  }

  size_t index = min_heap->length;
  void** heap = min_heap->min_heap;
  heap[index] = node;

  while(index > 1) {
    size_t parent_index = index >> 1;
    if(min_heap->heap_ops.compare_nodes(heap[parent_index], heap[index]) == 0) {
      break;
    }

    void* temp = heap[parent_index];
    heap[parent_index] = heap[index];
    heap[index] = temp;
    index = parent_index;
  }

  min_heap->length++;
  return 1;
}

void*
pop_min_heap(min_heap_t* min_heap) {
  if(min_heap == NULL) {
    return NULL;
  }

  if(min_heap->length == 1) {
    return NULL;
  }

  void* root = min_heap->min_heap[1];
  if(min_heap->length == 2) {
    min_heap->min_heap[1] = NULL;
    min_heap->length--;
    return root;
  }

  void** heap = min_heap->min_heap;
  void* last_node = heap[min_heap->length - 1];
  heap_ops_t map_ops = min_heap->heap_ops;
  heap[1] = last_node;
  heap[min_heap->length - 1] = NULL;
  min_heap->length--;
  size_t index = 1;

  // compare_nodes return 1 if node 1 >= node 2
  while(2 * index < min_heap->length) {
    if((2 * index + 1) < min_heap->length &&
        map_ops.compare_nodes(heap[2 * index], heap[2 * index + 1]) &&
        map_ops.compare_nodes(heap[index], heap[2 * index + 1])) {
      void* temp = heap[index];
      heap[index] = heap[2 * index +1];
      heap[2 * index + 1] = temp;
      index = 2 * index + 1;
    } else if(map_ops.compare_nodes(heap[index], heap[index * 2])) {
      void* temp = heap[index];
      heap[index] = heap[2 * index];
      heap[2 * index] = temp;
      index = 2 * index;
    } else {
      break;
    }
  }

  return root;
}

void*
get_min(min_heap_t* min_heap) {
  return min_heap->min_heap[1];
}

size_t
get_min_heap_len(min_heap_t* min_heap) {
  return min_heap->length;
}
