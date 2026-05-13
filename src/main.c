#include "calculate.h"
#include "parser.h"
#include "table.h"
#include <stdio.h>

int main(int argc, char *argv[]) {
  if (argc != 2) {
    fprintf(stderr, "Usage: %s <file.csv>\n", argv[0]);
    return 1;
  }

  Table table;

  if (csv_load(argv[1], &table) != 0) {
    return 1;
  }

  int ret = compute_table(&table);
  print_csv(&table);
  table_free(&table);
  return ret;
}
