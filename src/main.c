#include "calculate.h"
#include "parser.h"
#include "table.h"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[]) {
  if (argc != 2) {
    fprintf(stderr, "Usage: %s <file.csv>\n", argv[0]);
    return 1;
  }

  Table table;

  if (csv_load(argv[1], &table) != 0) {
    fprintf(stderr, "Failed to load CSV file.\n");
    return 1;
  }

  if (compute_table(&table) != 0) {
    fprintf(stderr, "Error during computation.\n");
    table_free(&table);
    return 1;
  }

  print_csv(&table);

  table_free(&table);
  return 0;
}
