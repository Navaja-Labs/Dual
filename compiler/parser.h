#ifndef DUAL_PARSER_H
#define DUAL_PARSER_H

#include "lexer.h"
#include <stddef.h>
#include <stdint.h>

#define DUAL_PARSER_MAX_TOKENS 4096
#define DUAL_PARSER_MAX_NODES  4096
#define DUAL_PARSER_MAX_VARS   512

typedef enum {
    DUAL_AST_PROGRAM,
    DUAL_AST_TASK,
    DUAL_AST_LET,
    DUAL_AST_PRINT,
    DUAL_AST_INTEGER,
    DUAL_AST_NAME,
    DUAL_AST_UNARY,
    DUAL_AST_BINARY
} DualAstKind;

typedef struct {
    DualAstKind kind;
    DualSpan span;
    int first_child;
    int next_sibling;
    int64_t integer;
    char op[4];
} DualAstNode;

typedef struct {
    DualAstNode nodes[DUAL_PARSER_MAX_NODES];
    size_t node_count;
    int root;
    size_t errors;
} DualAst;

typedef struct {
    const DualSource *source;
    DualLexer lexer;
    DualToken tokens[DUAL_PARSER_MAX_TOKENS];
    size_t token_count, position;
    size_t errors;
    const char *diagnostic;
    uint32_t error_line, error_column;
    DualAst ast;
} DualParser;

void dual_parser_init(DualParser *parser, const DualSource *source);
int dual_parser_parse(DualParser *parser);
const char *dual_ast_kind_name(DualAstKind kind);

#endif
