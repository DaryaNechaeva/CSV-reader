#include "table.h"

typedef enum { ARG_NUM, ARG_REF } ArgKind;

typedef struct {
  ArgKind kind;
  int num;
  size_t ref_row_idx;
  size_t ref_col_idx;
} ParsedArg;

typedef struct {
  ParsedArg left;
  char op;
  ParsedArg right;
} ParsedFormula;

int compute_table(Table *table);
