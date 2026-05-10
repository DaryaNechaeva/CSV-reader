#include "hashmap.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define HASHMAP_INIT_CAPACITY 16
#define HASHMAP_LOAD_FACTOR_NUM 3
#define HASHMAP_LOAD_FACTOR_DEN 4

static size_t hash_djb2(const char *key) {
  size_t hash = 5381;
  int c;
  while ((c = (unsigned char)*key++)) {
    hash = ((hash << 5) + hash) + c;
  }
  return hash;
}

void hashmap_init(HashMap *map) {
  map->entries = NULL;
  map->capacity = 0;
  map->size = 0;
}

void hashmap_free(HashMap *map) {
  if (!map)
    return;
  for (size_t i = 0; i < map->capacity; i++) {
    free(map->entries[i].key);
  }
  free(map->entries);
  map->entries = NULL;
  map->capacity = 0;
  map->size = 0;
}

static int insert_entry(HashMapEntry *entries, size_t capacity, const char *key,
                        size_t value) {
  size_t idx = hash_djb2(key) % capacity;
  while (entries[idx].key != NULL) {
    if (strcmp(entries[idx].key, key) == 0) {
      entries[idx].value = value;
      return 0;
    }
    idx = (idx + 1) % capacity;
  }

  size_t len = strlen(key) + 1;
  char *key_copy = malloc(len);
  if (!key_copy)
    return -1;
  memcpy(key_copy, key, len);

  entries[idx].key = key_copy;
  entries[idx].value = value;
  return 0;
}

static int hashmap_rehash(HashMap *map) {
  size_t new_cap =
      map->capacity == 0 ? HASHMAP_INIT_CAPACITY : map->capacity * 2;
  HashMapEntry *new_entries = calloc(new_cap, sizeof(HashMapEntry));
  if (!new_entries)
    return -1;

  for (size_t i = 0; i < map->capacity; i++) {
    if (map->entries[i].key != NULL) {
      if (insert_entry(new_entries, new_cap, map->entries[i].key,
                       map->entries[i].value) != 0) {
        for (size_t j = 0; j < new_cap; j++) {
          free(new_entries[j].key);
        }
        free(new_entries);
        return -1;
      }
    }
  }

  for (size_t i = 0; i < map->capacity; i++) {
    free(map->entries[i].key);
  }
  free(map->entries);
  map->entries = new_entries;
  map->capacity = new_cap;
  return 0;
}

int hashmap_set(HashMap *map, const char *key, size_t value) {
  if (!map)
    return -1;
  if (map->size * HASHMAP_LOAD_FACTOR_DEN >=
      map->capacity * HASHMAP_LOAD_FACTOR_NUM) {
    if (hashmap_rehash(map) != 0)
      return -1;
  }
  size_t idx = hash_djb2(key) % map->capacity;
  while (map->entries[idx].key != NULL) {
    if (strcmp(map->entries[idx].key, key) == 0) {
      map->entries[idx].value = value;
      return 0;
    }
    idx = (idx + 1) % map->capacity;
  }
  if (insert_entry(map->entries, map->capacity, key, value) != 0)
    return -1;
  map->size++;
  return 0;
}

size_t hashmap_get(const HashMap *map, const char *key) {
  if (!map)
    return SIZE_MAX;
  if (map->capacity == 0)
    return SIZE_MAX;

  size_t idx = hash_djb2(key) % map->capacity;
  while (map->entries[idx].key != NULL) {
    if (strcmp(map->entries[idx].key, key) == 0)
      return map->entries[idx].value;
    idx = (idx + 1) % map->capacity;
  }
  return SIZE_MAX;
}
