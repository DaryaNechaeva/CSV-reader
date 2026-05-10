#include "calculate.h"
#include "table.h"
#include <ctype.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

static int parse_addr(const char *addr, char *col_name, size_t col_name_size,
                      size_t *row_num) {
  size_t i = 0;
  while (addr[i] && isalpha((unsigned char)addr[i])) {
    i++;
  }
  if (i == 0 || addr[i] == '\0') {
    return -1;
  }
  if (i >= col_name_size) {
    return -1;
  }
  memcpy(col_name, addr, i);
  col_name[i] = '\0';
  char *endptr;
  unsigned long num = strtoul(addr + i, &endptr, 10);
  if (endptr == addr + i || *endptr != '\0' || num == 0) {
    return -1;
  }
  *row_num = (size_t)num;
  return 0;
}

Cell *find_cell(Table *table, const char *addr) {
  char col_name[256];
  size_t row_num;

  if (!parse_addr(addr, col_name, sizeof(col_name), &row_num)) {
    return NULL;
  }
  size_t col_idx;
  for (col_idx = 0; col_idx < table->num_cols; col_idx++) {
    if (strcmp(table->col_names[col_idx], col_name) == 0) {
      col_idx = col_idx;
      break;
    }
  }
  if (col_idx == table->num_cols) {
    return NULL;
  }

  size_t row_idx;
  for (row_idx = 0; row_idx < table->num_rows; row_idx++) {
    if (table->row_ids[row_idx] == row_num) {
      row_idx = row_idx;
      break;
    }
  }
  if (row_idx == table->num_rows) {
    return NULL;
  }
  return &table->cells[row_idx][col_idx];
}

static int parse_formula()
