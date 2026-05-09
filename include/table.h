#pragma once
#include <stddef.h>

typedef enum {
  CELL_SOURCE,
  CELL_COMPUTED,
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
