#ifndef MS_PARSER_H
#define MS_PARSER_H

#include <stddef.h>

typedef enum {
    MS_TOKEN_IDENTIFIER,
    MS_TOKEN_LPAREN,
    MS_TOKEN_RPAREN,
    MS_TOKEN_COMMA,
    MS_TOKEN_SEMICOLON,
    MS_TOKEN_ASTERISK,
    MS_TOKEN_VALUES,
    MS_TOKEN_TABLE,
    MS_TOKEN_CREATE,
    MS_TOKEN_INSERT,
    MS_TOKEN_SELECT,
    MS_TOKEN_INTO,
    MS_TOKEN_FROM,
    MS_TOKEN_UNKNOWN,
    MS_TOKEN_EOF
} MsTokenType;

typedef struct {
    MsTokenType type;
    const char *lexeme;
    size_t length;
} MsToken;

typedef enum {
    MS_STMT_CREATE_TABLE,
    MS_STMT_INSERT,
    MS_STMT_SELECT
} MsStatementType;

typedef struct MsCreateTable {
    const char *name;
    const char **columns;
    const char **types;
    size_t column_count;
} MsCreateTable;

typedef struct MsInsert {
    const char *table_name;
    const char **values;
    size_t value_count;
} MsInsert;

typedef struct MsSelect {
    const char *table_name;
} MsSelect;

typedef struct {
    MsStatementType type;
    union {
        MsCreateTable create_table;
        MsInsert insert;
        MsSelect select;
    } as;
} MsStatement;

typedef struct {
    MsStatement statement;
    char *message;
    int ok;
} MsParseResult;

MsParseResult ms_parse(const char *input);
void ms_free_statement(MsStatement *stmt);

#endif /* MS_PARSER_H */
