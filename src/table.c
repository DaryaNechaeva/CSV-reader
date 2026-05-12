#include "table.h"
#include "hashmap.h"
#include <inttypes.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

void table_init(Table *table) {
  table->col_names = NULL;
  table->num_cols = 0;
  hashmap_init(&table->col_map);
  table->row_ids = NULL;
  table->num_rows = 0;
  hashmap_init(&table->row_map);
  table->cells = NULL;
  table->row_cap = 0;
}

void table_free(Table *table) {
  if (!table) {
    return;
  }
  hashmap_free(&table->col_map);
  hashmap_free(&table->row_map);
  if (table->cells) {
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
  }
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

void print_csv(const Table *table) {
  printf(",");
  for (size_t j = 0; j < table->num_cols; j++) {
    printf("%s", table->col_names[j]);
    if (j + 1 < table->num_cols)
      printf(",");
  }
  printf("\n");
  for (size_t i = 0; i < table->num_rows; i++) {
    printf("%zu", table->row_ids[i]);
    for (size_t j = 0; j < table->num_cols; j++) {
      Cell *c = &table->cells[i][j];
      printf(",");
      if (c->source == NULL || c->source[0] == '\0')
        continue;
      switch (c->state) {
      case CELL_COMPUTED:
        printf("%" PRId64, c->value);
        break;
      case CELL_ERROR:
      case CELL_COMPUTING:
      case CELL_SOURCE:
        printf("ERR");
        break;
      }
    }
    printf("\n");
  }
}
