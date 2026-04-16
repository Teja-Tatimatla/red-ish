#include <time.h>
#include <string.h>
#include <stdlib.h>
#include <fcntl.h>
#include <stdio.h>
#include <errno.h>


int
set_fd_non_blocking(int fd) {
    int flags, status;

    flags = fcntl(fd, F_GETFL, 0);
    if(flags == -1) {
        printf("failed to get fd flags: %s\n", strerror(errno));
        return -1;
    }

    status = fcntl(fd, F_SETFL, flags | O_NONBLOCK);
    if(status == -1) {
        printf("Failed to set non block flag on fd: %s\n", strerror(errno));
        return -1;
    }

    flags = fcntl(fd, F_GETFD, 0);
    if(flags == -1) {
        printf("failed to get fd flags: %s\n", strerror(errno));
        return -1;
    }

    status = fcntl(fd, F_SETFD, flags | FD_CLOEXEC);
    if(status == -1) {
        printf("Failed to set close on exec flag on fd: %s\n", strerror(errno));
        return -1;
    }

    return status;
}

unsigned long
djb2_hash_func(const void* key, size_t str_len) {
  char* str = (char *)key;
  unsigned long hash = 5381;

  for (size_t i = 0; i < str_len; i++) {
    // (hash << 5) + hash = hash * 33
    hash = ((hash << 5) + hash) + str[i];
  }

  return hash;
}

long long
get_time_ms() {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);

  return (long long)ts.tv_sec * 1000LL + (long long)(ts.tv_nsec / 1000000LL);
}

long
get_time_sec() {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);

  return (long)ts.tv_sec;
}

int
compare_keys(const void* key_1, size_t key_1_len, const void* key_2, size_t key_2_len) {
  if(key_1_len == key_2_len && strncmp((char *)key_1, (char *)key_2, key_2_len) == 0) {
    return 1;
  }

  return 0;
}

void*
copy_key(const void* key, size_t key_len) {
  void* key_copy = malloc(key_len);
  if(key_copy == NULL) {
    return NULL;
  }

  memcpy(key_copy, key, key_len);
  return key_copy;
}
