#ifndef UTILS_H
#define UTILS_H

#include <stddef.h>

int set_fd_non_blocking(int fd);
unsigned long djb2_hash_func(const void* key, size_t str_len);
long long get_time_ms();
long get_time_sec();
int compare_keys(const void* key_1, size_t key_1_len, const void* key_2, size_t key_2_len);
void* copy_key(const void* key, size_t key_len);

#endif
