#include "table.h"
#include <stddef.h>

void table_init(Table *table) {
  table->col_names = NULL;
  table->num_cols = 0;
  table->row_ids = NULL;
  table->num_rows = 0;
  table->cells = NULL;
  table->row_cap = 0;
}

void table_free(Table *table) {
  if (!table) {
    return;
  }
  for (size_t i = 0; i < table->num_rows; i++) {
    Cell *row = table->cells[i];
    if (row) {
      for (size_t j = 0; j < table->num_cols; j++) {
        free(row[j].source);
      }
      free(row);
    }
  }
  free(table->cells);
  free(table->row_ids);
  if (table->col_names) {
    for (size_t i = 0; i < table->num_cols; i++) {
      free(table->col_names[i]);
    }
    free(table->col_names);
  }
  table->col_names = NULL;
  table->num_cols = 0;
  table->row_ids = NULL;
  table->num_rows = 0;
  table->cells = NULL;
  table->row_cap = 0;
}
