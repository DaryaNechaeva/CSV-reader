#pragma once
#include <stddef.h>

typedef struct {
  char *key;
  size_t value;
} HashMapEntry;

typedef struct {
  HashMapEntry *entries;
  size_t capacity;
  size_t size;
} HashMap;

void hashmap_init(HashMap *map);
void hashmap_free(HashMap *map);

int hashmap_set(HashMap *map, const char *key, size_t value);

size_t hashmap_get(const HashMap *map, const char *key);
