#pragma once
#include <stddef.h>

typedef enum {
  CELL_SOURCE,
  CELL_COMPUTED,
  CELL_COMPUTING,
  CELL_ERROR,
} CellState;

typedef struct {
  char *source;
  int value;
  CellState state;
} Cell;

typedef struct {
  char **col_names;
  size_t num_cols;
  size_t *row_ids;
  size_t num_rows;
  Cell **cells;
  size_t row_cap;
} Table;

void table_init(Table *table);

void table_free(Table *table);

void print_csv(const Table *table);
