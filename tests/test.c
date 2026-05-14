#include "calculate.h"
#include "hashmap.h"
#include "parser.h"
#include "table.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int passed = 0;
static int failed = 0;
static const char *current_test = "";
static int current_test_failed = 0;

#define CHECK(cond)                                                            \
  do {                                                                         \
    if (!(cond)) {                                                             \
      fprintf(stderr, "FAIL [%s:%d] %s\n", current_test, __LINE__, #cond);     \
      current_test_failed = 1;                                                 \
    }                                                                          \
  } while (0)

#define TEST(name) static void test_##name(void)

#define RUN(name)                                                              \
  do {                                                                         \
    current_test = #name;                                                      \
    current_test_failed = 0;                                                   \
    printf("  %-35s ", #name);                                                 \
    test_##name();                                                             \
    if (current_test_failed) {                                                 \
      failed++;                                                                \
      printf("FAIL\n");                                                        \
    } else {                                                                   \
      passed++;                                                                \
      printf("PASS\n");                                                        \
    }                                                                          \
  } while (0)

static char *dup_s(const char *s) {
  size_t l = strlen(s) + 1;
  char *p = malloc(l);
  if (p) {
    memcpy(p, s, l);
  }
  return p;
}

static void write_tmp_csv(const char *content) {
  FILE *f = fopen("tmp_test.csv", "w");
  if (f) {
    fputs(content, f);
    fclose(f);
  }
}

static Table make_table(size_t cols, const char **cn, size_t rows,
                        const size_t *ri, const char **src) {
  Table t;
  table_init(&t);
  t.num_cols = cols;
  t.num_rows = rows;
  t.row_cap = rows ? rows : 1;
  t.col_names = calloc(cols, sizeof(char *));
  t.row_ids = malloc(t.row_cap * sizeof(size_t));
  t.cells = calloc(t.row_cap, sizeof(Cell *));

  char kb[32];
  for (size_t j = 0; j < cols; j++) {
    t.col_names[j] = dup_s(cn[j]);
    hashmap_set(&t.col_map, cn[j], j);
  }
  for (size_t i = 0; i < rows; i++) {
    t.row_ids[i] = ri[i];
    snprintf(kb, sizeof(kb), "%zu", ri[i]);
    hashmap_set(&t.row_map, kb, i);
    t.cells[i] = calloc(cols, sizeof(Cell));
    for (size_t j = 0; j < cols; j++) {
      t.cells[i][j].source = dup_s(src[i * cols + j]);
      t.cells[i][j].state = CELL_SOURCE;
    }
  }
  return t;
}

TEST(hashmap_init_get_empty) {
  HashMap m;
  hashmap_init(&m);
  CHECK(hashmap_get(&m, "any") == SIZE_MAX);
  CHECK(m.size == 0 && m.capacity == 0);
  hashmap_free(&m);
}

TEST(hashmap_insert_and_get) {
  HashMap m;
  hashmap_init(&m);
  CHECK(hashmap_set(&m, "key", 16) == 0);
  CHECK(hashmap_get(&m, "key") == 16);
  CHECK(m.size == 1);
  hashmap_free(&m);
}

TEST(hashmap_missing_key) {
  HashMap m;
  hashmap_init(&m);
  hashmap_set(&m, "a", 1);
  CHECK(hashmap_get(&m, "b") == SIZE_MAX);
  hashmap_free(&m);
}

TEST(hashmap_rehash_survival) {
  HashMap m;
  hashmap_init(&m);
  char buf[16];
  for (int i = 0; i < 30; i++) {
    snprintf(buf, sizeof(buf), "c%d", i);
    CHECK(hashmap_set(&m, buf, i) == 0);
  }
  for (int i = 0; i < 30; i++) {
    snprintf(buf, sizeof(buf), "c%d", i);
    CHECK(hashmap_get(&m, buf) == (size_t)i);
  }
  hashmap_free(&m);
}

TEST(hashmap_null_safety) {
  CHECK(hashmap_get(NULL, "x") == SIZE_MAX);
  CHECK(hashmap_set(NULL, "x", 1) == -1);
  hashmap_free(NULL);
  CHECK(1);
}

TEST(parser_valid_basic) {
  write_tmp_csv(",A,B\n1,10,20\n");
  Table t;
  CHECK(csv_load("tmp_test.csv", &t) == 0);
  CHECK(t.num_cols == 2 && t.num_rows == 1);
  CHECK(strcmp(t.col_names[0], "A") == 0);
  CHECK(t.row_ids[0] == 1);
  table_free(&t);
  remove("tmp_test.csv");
}

TEST(parser_invalid_col_name) {
  write_tmp_csv(",A1,B\n1,10,20\n");
  Table t;
  CHECK(csv_load("tmp_test.csv", &t) != 0);
  remove("tmp_test.csv");
}

TEST(parser_invalid_row_id) {
  write_tmp_csv(",A\n-5,10\n");
  Table t;
  CHECK(csv_load("tmp_test.csv", &t) != 0);
  remove("tmp_test.csv");
}

TEST(parser_col_count_mismatch) {
  write_tmp_csv(",A,B\n1,10\n");
  Table t;
  CHECK(csv_load("tmp_test.csv", &t) != 0);
  remove("tmp_test.csv");
}

TEST(parser_duplicate_columns) {
  write_tmp_csv(",A,A\n1,10,20\n");
  Table t;
  CHECK(csv_load("tmp_test.csv", &t) != 0);
  remove("tmp_test.csv");
}

TEST(parser_duplicate_rows) {
  write_tmp_csv(",A\n1,10\n1,20\n");
  Table t;
  CHECK(csv_load("tmp_test.csv", &t) != 0);
  remove("tmp_test.csv");
}

TEST(compute_plain_integer) {
  const char *cols[] = {"A"};
  const size_t rows[] = {1};
  const char *src[] = {"-42"};
  Table t = make_table(1, cols, 1, rows, src);
  CHECK(compute_table(&t) == 0);
  CHECK(t.cells[0][0].value == -42 && t.cells[0][0].state == CELL_COMPUTED);
  table_free(&t);
}

TEST(compute_empty_cell) {
  const char *cols[] = {"X"};
  const size_t rows[] = {1};
  const char *src[] = {""};
  Table t = make_table(1, cols, 1, rows, src);
  CHECK(compute_table(&t) == 0);
  CHECK(t.cells[0][0].value == 0 && t.cells[0][0].state == CELL_COMPUTED);
  table_free(&t);
}

TEST(compute_add) {
  const char *cols[] = {"A", "B", "C"};
  const size_t rows[] = {1};
  const char *src[] = {"10", "5", "=A1+B1"};
  Table t = make_table(3, cols, 1, rows, src);
  CHECK(compute_table(&t) == 0);
  CHECK(t.cells[0][2].value == 15);
  table_free(&t);
}

TEST(compute_sub) {
  const char *cols[] = {"A", "B", "C"};
  const size_t rows[] = {1};
  const char *src[] = {"10", "3", "=A1-B1"};
  Table t = make_table(3, cols, 1, rows, src);
  CHECK(compute_table(&t) == 0);
  CHECK(t.cells[0][2].value == 7);
  table_free(&t);
}

TEST(compute_mul) {
  const char *cols[] = {"A", "B", "C"};
  const size_t rows[] = {1};
  const char *src[] = {"6", "7", "=A1*B1"};
  Table t = make_table(3, cols, 1, rows, src);
  CHECK(compute_table(&t) == 0);
  CHECK(t.cells[0][2].value == 42);
  table_free(&t);
}

TEST(compute_div) {
  const char *cols[] = {"A", "B", "C"};
  const size_t rows[] = {1};
  const char *src[] = {"20", "4", "=A1/B1"};
  Table t = make_table(3, cols, 1, rows, src);
  CHECK(compute_table(&t) == 0);
  CHECK(t.cells[0][2].value == 5);
  table_free(&t);
}

TEST(compute_literal_args) {
  const char *cols[] = {"A"};
  const size_t rows[] = {1};
  const char *src[] = {"=3+5"};
  Table t = make_table(1, cols, 1, rows, src);
  CHECK(compute_table(&t) == 0);
  CHECK(t.cells[0][0].value == 8);
  table_free(&t);
}

TEST(compute_chain_ref) {
  const char *cols[] = {"A", "B", "C"};
  const size_t rows[] = {1};
  const char *src[] = {"2", "=A1+3", "=B1*A1"};
  Table t = make_table(3, cols, 1, rows, src);
  CHECK(compute_table(&t) == 0);
  CHECK(t.cells[0][1].value == 5);
  CHECK(t.cells[0][2].value == 10);
  table_free(&t);
}

TEST(compute_cross_row) {
  const char *cols[] = {"A", "B"};
  const size_t rows[] = {30, 1};
  const char *src[] = {"0", "=B1+A1", "1", "5"};
  Table t = make_table(2, cols, 2, rows, src);
  CHECK(compute_table(&t) == 0);
  CHECK(t.cells[0][1].value == 6);
  table_free(&t);
}

TEST(compute_div_by_zero) {
  const char *cols[] = {"A"};
  const size_t rows[] = {1};
  const char *src[] = {"=5/0"};
  Table t = make_table(1, cols, 1, rows, src);
  CHECK(compute_table(&t) != 0);
  CHECK(t.cells[0][0].state == CELL_ERROR);
  table_free(&t);
}

TEST(compute_cycle) {
  const char *cols[] = {"A", "B"};
  const size_t rows[] = {1};
  const char *src[] = {"=B1+1", "=A1+1"};
  Table t = make_table(2, cols, 1, rows, src);
  CHECK(compute_table(&t) != 0);
  CHECK(t.cells[0][0].state == CELL_ERROR || t.cells[0][1].state == CELL_ERROR);
  table_free(&t);
}

TEST(compute_invalid_formula) {
  const char *cols[] = {"A"};
  const size_t rows[] = {1};
  const char *src[] = {"=garbage"};
  Table t = make_table(1, cols, 1, rows, src);
  CHECK(compute_table(&t) != 0);
  CHECK(t.cells[0][0].state == CELL_ERROR);
  table_free(&t);
}

TEST(compute_invalid_integer) {
  const char *cols[] = {"A"};
  const size_t rows[] = {1};
  const char *src[] = {"abc"};
  Table t = make_table(1, cols, 1, rows, src);
  CHECK(compute_table(&t) != 0);
  CHECK(t.cells[0][0].state == CELL_ERROR);
  table_free(&t);
}

TEST(compute_overflow_add) {
  const char *cols[] = {"A"};
  const size_t rows[] = {1};
  const char *src[] = {"=9223372036854775807+1"};
  Table t = make_table(1, cols, 1, rows, src);
  CHECK(compute_table(&t) != 0);
  CHECK(t.cells[0][0].state == CELL_ERROR);
  table_free(&t);
}

TEST(compute_overflow_mul) {
  const char *cols[] = {"A"};
  const size_t rows[] = {1};
  const char *src[] = {"=9223372036854775807*2"};
  Table t = make_table(1, cols, 1, rows, src);
  CHECK(compute_table(&t) != 0);
  CHECK(t.cells[0][0].state == CELL_ERROR);
  table_free(&t);
}

TEST(compute_error_propagation) {
  const char *cols[] = {"A", "B", "C"};
  const size_t rows[] = {1};
  const char *src[] = {"1", "=5/0", "=B1+1"};
  Table t = make_table(3, cols, 1, rows, src);
  CHECK(compute_table(&t) != 0);
  CHECK(t.cells[0][1].state == CELL_ERROR);
  CHECK(t.cells[0][2].state == CELL_ERROR);
  table_free(&t);
}

int main(void) {
  RUN(hashmap_init_get_empty);
  RUN(hashmap_insert_and_get);
  RUN(hashmap_missing_key);
  RUN(hashmap_rehash_survival);
  RUN(hashmap_null_safety);

  RUN(parser_valid_basic);
  RUN(parser_invalid_col_name);
  RUN(parser_invalid_row_id);
  RUN(parser_col_count_mismatch);
  RUN(parser_duplicate_columns);
  RUN(parser_duplicate_rows);

  RUN(compute_plain_integer);
  RUN(compute_empty_cell);
  RUN(compute_add);
  RUN(compute_sub);
  RUN(compute_mul);
  RUN(compute_div);
  RUN(compute_literal_args);
  RUN(compute_chain_ref);
  RUN(compute_cross_row);
  RUN(compute_div_by_zero);
  RUN(compute_cycle);
  RUN(compute_invalid_formula);
  RUN(compute_invalid_integer);
  RUN(compute_overflow_add);
  RUN(compute_overflow_mul);
  RUN(compute_error_propagation);

  printf("\n results: %d passed, %d failed\n\n", passed, failed);
  return failed > 0 ? 1 : 0;
}
