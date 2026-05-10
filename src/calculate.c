#include "calculate.h"
#include "table.h"

#include <ctype.h>
#include <stddef.h>
#include <stdio.h>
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

  if (parse_addr(addr, col_name, sizeof(col_name), &row_num) != 0) {
    return NULL;
  }
  size_t col_idx;
  for (col_idx = 0; col_idx < table->num_cols; col_idx++) {
    if (strcmp(table->col_names[col_idx], col_name) == 0) {
      break;
    }
  }
  if (col_idx == table->num_cols) {
    return NULL;
  }

  size_t row_idx;
  for (row_idx = 0; row_idx < table->num_rows; row_idx++) {
    if (table->row_ids[row_idx] == row_num) {
      break;
    }
  }
  if (row_idx == table->num_rows) {
    return NULL;
  }
  return &table->cells[row_idx][col_idx];
}

static int parse_arg(const char **cursor, Table *table, ParsedArg *out) {
  while (**cursor == ' ')
    (*cursor)++;
  if (**cursor == '\0')
    return -1;

  const char *start = *cursor;

  char *end;
  long val = strtol(start, &end, 10);
  if (end != start && (*end == '\0' || *end == ' ' || strchr("+-*/", *end))) {
    out->kind = ARG_NUM;
    out->num = (int)val;
    *cursor = end;
    return 0;
  }

  while (isalpha((unsigned char)**cursor))
    (*cursor)++;
  if (*cursor == start)
    return -1;

  while (isdigit((unsigned char)**cursor))
    (*cursor)++;
  size_t len = *cursor - start;
  if (len == 0)
    return -1;

  char buf[256];
  if (len >= sizeof(buf))
    return -1;
  memcpy(buf, start, len);
  buf[len] = '\0';

  char col_name[256];
  size_t row_num;
  if (parse_addr(buf, col_name, sizeof(col_name), &row_num) != 0)
    return -1;

  size_t col_idx;
  for (col_idx = 0; col_idx < table->num_cols; col_idx++)
    if (strcmp(table->col_names[col_idx], col_name) == 0)
      break;
  if (col_idx == table->num_cols)
    return -1;

  size_t row_idx;
  for (row_idx = 0; row_idx < table->num_rows; row_idx++)
    if (table->row_ids[row_idx] == row_num)
      break;
  if (row_idx == table->num_rows)
    return -1;

  out->kind = ARG_REF;
  out->ref_col_idx = col_idx;
  out->ref_row_idx = row_idx;
  return 0;
}

static int parse_formula(const char *source, Table *table, ParsedFormula *out) {
  const char *cursor = source;
  while (*cursor == ' ')
    cursor++;
  if (*cursor != '=') {
    fprintf(stderr, "Error: formula must start with '='\n");
    return -1;
  }
  cursor++;

  if (parse_arg(&cursor, table, &out->left) != 0) {
    fprintf(stderr, "Error: invalid left argument\n");
    return -1;
  }

  while (*cursor == ' ')
    cursor++;
  if (*cursor == '\0' || !strchr("+-*/", *cursor)) {
    fprintf(stderr, "Error: expected operator + - * /\n");
    return -1;
  }
  out->op = *cursor;
  cursor++;

  if (parse_arg(&cursor, table, &out->right) != 0) {
    fprintf(stderr, "Error: invalid right argument\n");
    return -1;
  }

  while (*cursor == ' ')
    cursor++;
  if (*cursor != '\0') {
    fprintf(stderr, "Error: unexpected characters after formula\n");
    return -1;
  }
  return 0;
}

int compute_cell(Cell *cell, Table *table) {
  if (cell->state == CELL_COMPUTED)
    return 0;
  if (cell->state == CELL_COMPUTING) {
    cell->state = CELL_ERROR;
    return -1;
  }
  if (cell->state == CELL_ERROR) {
    return -1;
  }

  if (cell->source == NULL || cell->source[0] == '\0') {
    cell->value = 0;
    cell->state = CELL_COMPUTED;
    return 0;
  }

  if (cell->source[0] != '=') {
    char *end;
    long val = strtol(cell->source, &end, 10);
    if (*end != '\0') {
      cell->state = CELL_ERROR;
      return -1;
    }
    cell->value = (int)val;
    cell->state = CELL_COMPUTED;
    return 0;
  }

  ParsedFormula f;
  if (parse_formula(cell->source, table, &f) != 0) {
    cell->state = CELL_ERROR;
    return -1;
  }
  cell->state = CELL_COMPUTING;

  int left_val, right_val;
  if (f.left.kind == ARG_NUM) {
    left_val = f.left.num;
  } else {
    Cell *ref = &table->cells[f.left.ref_row_idx][f.left.ref_col_idx];
    if (compute_cell(ref, table) != 0) {
      cell->state = CELL_ERROR;
      return -1;
    }
    left_val = ref->value;
  }
  if (f.right.kind == ARG_NUM) {
    right_val = f.right.num;
  } else {
    Cell *ref = &table->cells[f.right.ref_row_idx][f.right.ref_col_idx];
    if (compute_cell(ref, table) != 0) {
      cell->state = CELL_ERROR;
      return -1;
    }
    right_val = ref->value;
  }

  int result;
  switch (f.op) {
  case '+':
    result = left_val + right_val;
    break;
  case '-':
    result = left_val - right_val;
    break;
  case '*':
    result = left_val * right_val;
    break;
  case '/':
    if (right_val == 0) {
      cell->state = CELL_ERROR;
      return -1;
    }
    result = left_val / right_val;
    break;
  default:
    cell->state = CELL_ERROR;
    return -1;
  }
  cell->value = result;
  cell->state = CELL_COMPUTED;
  return 0;
}

int compute_table(Table *table) {
  for (size_t i = 0; i < table->num_rows; i++) {
    for (size_t j = 0; j < table->num_cols; j++) {
      Cell *cell = &table->cells[i][j];
      if (cell->source != NULL) {
        compute_cell(cell, table);
      }
    }
  }
  return 0;
}
