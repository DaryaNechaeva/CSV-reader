#pragma once
#include "hashmap.h"
#include <stddef.h>
#include <stdint.h>

#define MAX_COL_NAME 256
#define MAX_LINE_LEN 1024
#define MAX_TOKENS 256
#define START_CAPACITY 8

typedef enum {
  CELL_SOURCE,
  CELL_COMPUTED,
  CELL_COMPUTING,
  CELL_ERROR,
} CellState;

typedef struct {
  char *source;
  int64_t value;
  CellState state;
} Cell;

typedef struct {
  char **col_names;
  size_t num_cols;
  HashMap col_map;
  size_t *row_ids;
  size_t num_rows;
  HashMap row_map;
  Cell **cells;
  size_t row_cap;
} Table;

void table_init(Table *table);
void table_free(Table *table);
void print_csv(const Table *table);
