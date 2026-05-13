#include "parser.h"
#include "hashmap.h"

#include "table.h"
#include <ctype.h>
#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int is_valid_col_name(const char *name) {
  if (!name || *name == '\0') {
    return 0;
  }
  for (size_t i = 0; name[i] != '\0'; i++) {
    if (!isalpha((unsigned char)name[i]))
      return 0;
  }
  return 1;
}

static int is_valid_row_id(const char *str) {
  if (!str || *str == '\0') {
    return 0;
  }
  for (const char *p = str; *p != '\0'; ++p) {
    if (!isdigit((unsigned char)*p))
      return 0;
  }
  char *endptr;
  errno = 0;
  uint64_t val = strtoull(str, &endptr, 10);
  if (errno == ERANGE || val == 0)
    return 0;
  return 1;
}

static size_t split_csv_line(char *str, char **tokens, size_t max_tokens) {
  if (!str || !tokens || max_tokens == 0) {
    return 0;
  }
  char *cursor = str;
  size_t count = 0;
  while (count < max_tokens) {
    char *end = strchr(cursor, ',');
    if (end) {
      *end = '\0';
      tokens[count] = cursor;
      cursor = end + 1;
    } else {
      tokens[count] = cursor;
      count++;
      break;
    }
    count++;
  }
  return count;
}

int csv_load(const char *filepath, Table *table) {
  table_init(table);

  FILE *fptr = fopen(filepath, "r");
  if (!fptr) {
    fprintf(stderr, "Error opening file\n");
    return 1;
  }

  char line[MAX_LINE_LEN];
  if (!fgets(line, sizeof(line), fptr)) {
    fprintf(stderr, "Error reading file\n");
    fclose(fptr);
    return 1;
  }
  line[strcspn(line, "\r\n")] = '\0';

  char *header_ptr = line;
  if (header_ptr[0] == ',') {
    header_ptr++;
  }

  char *tokens[MAX_TOKENS];
  size_t col_count = split_csv_line(header_ptr, tokens, MAX_TOKENS);
  if (col_count == 0) {
    fprintf(stderr, "Error: header does not contain columns\n");
    fclose(fptr);
    return 1;
  }

  table->num_cols = col_count;
  table->col_names = calloc(col_count, sizeof(char *));
  if (!table->col_names) {
    fprintf(stderr, "Error allocate memory\n");
    table_free(table);
    fclose(fptr);
    return 1;
  }

  for (size_t i = 0; i < col_count; i++) {
    if (!is_valid_col_name(tokens[i])) {
      fprintf(stderr, "Error: invalid column name '%s'\n", tokens[i]);
      table_free(table);
      fclose(fptr);
      return 1;
    }

    size_t len = strlen(tokens[i]) + 1;
    table->col_names[i] = malloc(len);
    if (!table->col_names[i]) {
      fprintf(stderr, "Error allocate memory\n");
      table_free(table);
      fclose(fptr);
      return 1;
    }
    memcpy(table->col_names[i], tokens[i], len);

    if (hashmap_get(&table->col_map, table->col_names[i]) != SIZE_MAX) {
      fprintf(stderr, "Error: duplicate column name '%s'\n",
              table->col_names[i]);
      table_free(table);
      fclose(fptr);
      return 1;
    }
    if (hashmap_set(&table->col_map, table->col_names[i], i) != 0) {
      fprintf(stderr, "Error allocate memory\n");
      table_free(table);
      fclose(fptr);
      return 1;
    }
  }

  table->row_cap = START_CAPACITY;
  table->row_ids = malloc(table->row_cap * sizeof(size_t));
  table->cells = malloc(table->row_cap * sizeof(Cell *));
  if (!table->row_ids || !table->cells) {
    fprintf(stderr, "Error allocate memory\n");
    table_free(table);
    fclose(fptr);
    return 1;
  }

  char key_buf[32];

  while (fgets(line, sizeof(line), fptr)) {
    line[strcspn(line, "\r\n")] = '\0';
    if (line[0] == '\0') {
      continue;
    }

    size_t field_count = split_csv_line(line, tokens, MAX_TOKENS);
    if (field_count != table->num_cols + 1) {
      fprintf(stderr, "Error: invalid column count in data row %zu\n",
              table->num_rows + 1);
      table_free(table);
      fclose(fptr);
      return 1;
    }

    if (table->num_rows == table->row_cap) {
      size_t new_cap = table->row_cap * 2;
      size_t *new_ids = realloc(table->row_ids, new_cap * sizeof(size_t));
      if (!new_ids) {
        table_free(table);
        fclose(fptr);
        return 1;
      }
      table->row_ids = new_ids;

      Cell **new_cells = realloc(table->cells, new_cap * sizeof(Cell *));
      if (!new_cells) {
        table_free(table);
        fclose(fptr);
        return 1;
      }
      table->cells = new_cells;
      table->row_cap = new_cap;
    }

    if (!is_valid_row_id(tokens[0])) {
      fprintf(stderr, "Error: incorrect row number '%s'\n", tokens[0]);
      table_free(table);
      fclose(fptr);
      return 1;
    }

    size_t row_id = (size_t)strtoull(tokens[0], NULL, 10);
    snprintf(key_buf, sizeof(key_buf), "%zu", row_id);
    if (hashmap_get(&table->row_map, key_buf) != SIZE_MAX) {
      fprintf(stderr, "Error: duplicate row id %zu\n", row_id);
      table_free(table);
      fclose(fptr);
      return 1;
    }

    table->row_ids[table->num_rows] = row_id;
    table->cells[table->num_rows] = malloc(table->num_cols * sizeof(Cell));
    if (!table->cells[table->num_rows]) {
      table_free(table);
      fclose(fptr);
      return 1;
    }

    for (size_t j = 0; j < table->num_cols; j++) {
      size_t len = strlen(tokens[j + 1]) + 1;
      table->cells[table->num_rows][j].source = malloc(len);
      if (!table->cells[table->num_rows][j].source) {
        table_free(table);
        fclose(fptr);
        return 1;
      }
      memcpy(table->cells[table->num_rows][j].source, tokens[j + 1], len);
      table->cells[table->num_rows][j].state = CELL_SOURCE;
      table->cells[table->num_rows][j].value = 0;
    }

    if (hashmap_set(&table->row_map, key_buf, table->num_rows) != 0) {
      fprintf(stderr, "Error allocate memory\n");
      table_free(table);
      fclose(fptr);
      return 1;
    }

    table->num_rows++;
  }

  fclose(fptr);
  return 0;
}
