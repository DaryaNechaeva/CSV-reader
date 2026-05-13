#include "calculate.h"
#include "hashmap.h"
#include "table.h"

#include <ctype.h>
#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum { ARG_NUM, ARG_REF } ArgKind;

typedef struct {
  ArgKind kind;
  int64_t num;
  size_t ref_row_idx;
  size_t ref_col_idx;
} ParsedArg;

typedef struct {
  ParsedArg left;
  char op;
  ParsedArg right;
} ParsedFormula;

static int check_add(int64_t a, int64_t b) {
  if (b > 0 && a > INT64_MAX - b)
    return -1;
  if (b < 0 && a < INT64_MIN - b)
    return -1;
  return 0;
}

static int check_sub(int64_t a, int64_t b) {
  if (b < 0 && a > INT64_MAX + b)
    return -1;
  if (b > 0 && a < INT64_MIN + b)
    return -1;
  return 0;
}

static int check_mul(int64_t a, int64_t b) {
  if (a == -1)
    return b == INT64_MIN ? -1 : 0;
  if (b == -1)
    return a == INT64_MIN ? -1 : 0;
  if (a > 0 && b > 0 && a > INT64_MAX / b)
    return -1;
  if (a < 0 && b < 0 && a < INT64_MAX / b)
    return -1;
  if (a > 0 && b < 0 && b < INT64_MIN / a)
    return -1;
  if (a < 0 && b > 0 && a < INT64_MIN / b)
    return -1;
  return 0;
}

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
  errno = 0;
  unsigned long long num = strtoull(addr + i, &endptr, 10);
  if (errno == ERANGE || endptr == addr + i || *endptr != '\0' || num == 0)
    return -1;
  *row_num = (size_t)num;
  return 0;
}

static size_t find_col_index(const Table *t, const char *name) {
  return hashmap_get(&t->col_map, name);
}

static size_t find_row_index(const Table *t, size_t row_id) {
  char key_buf[32];
  snprintf(key_buf, sizeof(key_buf), "%zu", row_id);
  return hashmap_get(&t->row_map, key_buf);
}

static int parse_arg(const char **cursor, Table *table, ParsedArg *out) {
  while (**cursor == ' ')
    (*cursor)++;
  if (**cursor == '\0')
    return -1;

  const char *start = *cursor;

  char *end;
  errno = 0;
  int64_t val = strtoll(start, &end, 10);
  if (end != start && errno != ERANGE &&
      (*end == '\0' || *end == ' ' || strchr("+-*/", *end))) {
    out->kind = ARG_NUM;
    out->num = val;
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

  char buf[MAX_COL_NAME];
  if (len >= sizeof(buf))
    return -1;
  memcpy(buf, start, len);
  buf[len] = '\0';

  char col_name[MAX_COL_NAME];
  size_t row_num;
  if (parse_addr(buf, col_name, sizeof(col_name), &row_num) != 0)
    return -1;

  size_t col_idx = find_col_index(table, col_name);
  if (col_idx == SIZE_MAX)
    return -1;

  size_t row_idx = find_row_index(table, row_num);
  if (row_idx == SIZE_MAX)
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
    return -1;
  }
  cursor++;

  if (parse_arg(&cursor, table, &out->left) != 0) {
    return -1;
  }

  while (*cursor == ' ')
    cursor++;
  if (*cursor == '\0' || !strchr("+-*/", *cursor)) {
    return -1;
  }
  out->op = *cursor;
  cursor++;

  if (parse_arg(&cursor, table, &out->right) != 0) {
    return -1;
  }

  while (*cursor == ' ')
    cursor++;
  if (*cursor != '\0') {
    return -1;
  }
  return 0;
}

static int compute_cell(Cell *cell, Table *table, size_t row_idx,
                        size_t col_idx) {
  if (cell->state == CELL_COMPUTED)
    return 0;
  if (cell->state == CELL_COMPUTING) {
    cell->state = CELL_ERROR;
    fprintf(stderr, "Error: cell %s%zu has circular reference\n",
            table->col_names[col_idx], table->row_ids[row_idx]);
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
    errno = 0;
    int64_t val = strtoll(cell->source, &end, 10);
    if (*end != '\0' || errno == ERANGE) {
      cell->state = CELL_ERROR;
      fprintf(stderr, "Error: cell %s%zu has invalid integer value: '%s'\n",
              table->col_names[col_idx], table->row_ids[row_idx], cell->source);
      return -1;
    }
    cell->value = val;
    cell->state = CELL_COMPUTED;
    return 0;
  }

  ParsedFormula f;
  if (parse_formula(cell->source, table, &f) != 0) {
    cell->state = CELL_ERROR;
    fprintf(stderr, "Error: cell %s%zu has invalid formula: '%s'\n",
            table->col_names[col_idx], table->row_ids[row_idx], cell->source);

    return -1;
  }
  cell->state = CELL_COMPUTING;

  int64_t left_val, right_val;
  if (f.left.kind == ARG_NUM) {
    left_val = f.left.num;
  } else {
    Cell *ref = &table->cells[f.left.ref_row_idx][f.left.ref_col_idx];
    if (compute_cell(ref, table, f.left.ref_row_idx, f.left.ref_col_idx) != 0) {
      cell->state = CELL_ERROR;
      return -1;
    }
    left_val = ref->value;
  }
  if (f.right.kind == ARG_NUM) {
    right_val = f.right.num;
  } else {
    Cell *ref = &table->cells[f.right.ref_row_idx][f.right.ref_col_idx];
    if (compute_cell(ref, table, f.right.ref_row_idx, f.right.ref_col_idx) !=
        0) {
      cell->state = CELL_ERROR;
      return -1;
    }
    right_val = ref->value;
  }

  int64_t result;
  switch (f.op) {
  case '+':
    if (check_add(left_val, right_val) != 0) {
      cell->state = CELL_ERROR;
      fprintf(stderr, "Error: cell %s%zu has integer overflow\n",
              table->col_names[col_idx], table->row_ids[row_idx]);
      return -1;
    }
    result = left_val + right_val;
    break;
  case '-':
    if (check_sub(left_val, right_val) != 0) {
      cell->state = CELL_ERROR;
      fprintf(stderr, "Error: cell %s%zu has integer overflow\n",
              table->col_names[col_idx], table->row_ids[row_idx]);
      return -1;
    }
    result = left_val - right_val;
    break;
  case '*':
    if (check_mul(left_val, right_val) != 0) {
      cell->state = CELL_ERROR;
      fprintf(stderr, "Error: cell %s%zu has integer overflow\n",
              table->col_names[col_idx], table->row_ids[row_idx]);
      return -1;
    }
    result = left_val * right_val;
    break;
  case '/':
    if (right_val == 0) {
      cell->state = CELL_ERROR;
      fprintf(stderr, "Error: cell %s%zu has division by zero\n",
              table->col_names[col_idx], table->row_ids[row_idx]);
      return -1;
    }
    if (left_val == INT64_MIN && right_val == -1) {
      cell->state = CELL_ERROR;
      fprintf(stderr, "Error: cell %s%zu has integer overflow\n",
              table->col_names[col_idx], table->row_ids[row_idx]);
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
  int status = 0;
  for (size_t i = 0; i < table->num_rows; i++) {
    for (size_t j = 0; j < table->num_cols; j++) {
      if (compute_cell(&table->cells[i][j], table, i, j) != 0)
        status = 1;
    }
  }
  return status;
}
