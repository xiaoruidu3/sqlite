#include "ms_parser.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int ms_stricmp(const char *a, const char *b) {
    unsigned char ca, cb;
    while (*a && *b) {
        ca = (unsigned char)tolower((unsigned char)*a);
        cb = (unsigned char)tolower((unsigned char)*b);
        if (ca != cb) {
            return (int)ca - (int)cb;
        }
        ++a;
        ++b;
    }
    return (int)(unsigned char)tolower((unsigned char)*a) - (int)(unsigned char)tolower((unsigned char)*b);
}

static char *ms_strndup(const char *src, size_t n) {
    char *out = (char *)malloc(n + 1);
    if (!out) {
        return NULL;
    }
    memcpy(out, src, n);
    out[n] = '\0';
    return out;
}

static char *ms_strdup(const char *src) {
    return ms_strndup(src, strlen(src));
}

typedef struct {
    MsToken *data;
    size_t count;
    size_t capacity;
} MsTokenArray;

static int ms_token_array_push(MsTokenArray *arr, MsToken token) {
    if (arr->count == arr->capacity) {
        size_t new_cap = arr->capacity == 0 ? 16 : arr->capacity * 2;
        MsToken *new_data = (MsToken *)realloc(arr->data, new_cap * sizeof(MsToken));
        if (!new_data) {
            return 0;
        }
        arr->data = new_data;
        arr->capacity = new_cap;
    }
    arr->data[arr->count++] = token;
    return 1;
}

static void ms_token_array_free(MsTokenArray *arr) {
    if (!arr) return;
    for (size_t i = 0; i < arr->count; ++i) {
        free((char *)arr->data[i].lexeme);
    }
    free(arr->data);
    arr->data = NULL;
    arr->count = 0;
    arr->capacity = 0;
}

static MsTokenType keyword_token_type(const char *lexeme) {
    if (ms_stricmp(lexeme, "CREATE") == 0) return MS_TOKEN_CREATE;
    if (ms_stricmp(lexeme, "TABLE") == 0) return MS_TOKEN_TABLE;
    if (ms_stricmp(lexeme, "INSERT") == 0) return MS_TOKEN_INSERT;
    if (ms_stricmp(lexeme, "INTO") == 0) return MS_TOKEN_INTO;
    if (ms_stricmp(lexeme, "VALUES") == 0) return MS_TOKEN_VALUES;
    if (ms_stricmp(lexeme, "SELECT") == 0) return MS_TOKEN_SELECT;
    if (ms_stricmp(lexeme, "FROM") == 0) return MS_TOKEN_FROM;
    return MS_TOKEN_IDENTIFIER;
}

static int ms_lex(const char *input, MsTokenArray *out_tokens) {
    const char *p = input;
    while (*p) {
        if (isspace((unsigned char)*p)) {
            ++p;
            continue;
        }
        if (*p == '(' || *p == ')' || *p == ',' || *p == ';' || *p == '*') {
            MsTokenType type = MS_TOKEN_UNKNOWN;
            switch (*p) {
                case '(': type = MS_TOKEN_LPAREN; break;
                case ')': type = MS_TOKEN_RPAREN; break;
                case ',': type = MS_TOKEN_COMMA; break;
                case ';': type = MS_TOKEN_SEMICOLON; break;
                case '*': type = MS_TOKEN_ASTERISK; break;
            }
            MsToken tok = {type, ms_strndup(p, 1), 1};
            if (!tok.lexeme || !ms_token_array_push(out_tokens, tok)) return 0;
            ++p;
            continue;
        }
        if (isalnum((unsigned char)*p) || *p == '_') {
            const char *start = p;
            while (isalnum((unsigned char)*p) || *p == '_') {
                ++p;
            }
            size_t len = (size_t)(p - start);
            char *lexeme = ms_strndup(start, len);
            if (!lexeme) return 0;
            MsTokenType type = keyword_token_type(lexeme);
            MsToken tok = {type, lexeme, len};
            if (!ms_token_array_push(out_tokens, tok)) {
                free(lexeme);
                return 0;
            }
            continue;
        }
        return 0; /* unsupported character */
    }
    MsToken eof = {MS_TOKEN_EOF, ms_strndup("", 0), 0};
    if (!eof.lexeme) return 0;
    if (!ms_token_array_push(out_tokens, eof)) {
        free((char *)eof.lexeme);
        return 0;
    }
    return 1;
}

typedef struct {
    MsToken *tokens;
    size_t count;
    size_t index;
    char *error;
} Parser;

static MsToken *current(Parser *p) {
    if (p->index >= p->count) return &p->tokens[p->count - 1];
    return &p->tokens[p->index];
}

static int match(Parser *p, MsTokenType type) {
    if (current(p)->type == type) {
        ++p->index;
        return 1;
    }
    return 0;
}

static MsToken *consume(Parser *p, MsTokenType type, const char *message) {
    if (current(p)->type == type) {
        MsToken *tok = &p->tokens[p->index];
        ++p->index;
        return tok;
    }
    if (!p->error) {
        p->error = ms_strdup(message);
    }
    return NULL;
}

static char *copy_token_lexeme(const MsToken *tok) {
    return ms_strndup(tok->lexeme, tok->length);
}

static int grow_pointer_array(const char ***array, size_t *capacity, size_t count) {
    if (*array != NULL && count < *capacity) {
        return 1;
    }
    size_t new_cap = (*capacity == 0) ? 4 : (*capacity * 2);
    const char **new_array = (const char **)realloc((void *)(*array), new_cap * sizeof(char *));
    if (!new_array) {
        return 0;
    }
    if (new_cap > *capacity) {
        size_t old_cap = *capacity;
        for (size_t i = old_cap; i < new_cap; ++i) {
            new_array[i] = NULL;
        }
    }
    *array = new_array;
    *capacity = new_cap;
    return 1;
}

static MsStatement parse_create_table(Parser *p) {
    MsStatement stmt;
    memset(&stmt, 0, sizeof(stmt));
    stmt.type = MS_STMT_CREATE_TABLE;

    MsToken *table_name = consume(p, MS_TOKEN_IDENTIFIER, "expected table name after TABLE");
    if (!table_name) return stmt;
    stmt.as.create_table.name = copy_token_lexeme(table_name);
    if (!stmt.as.create_table.name) return stmt;

    if (!consume(p, MS_TOKEN_LPAREN, "expected '(' after table name")) return stmt;

    size_t col_capacity = 0;
    size_t type_capacity = 0;
    const char **columns = NULL;
    const char **types = NULL;
    size_t count = 0;

    do {
        MsToken *col_name = consume(p, MS_TOKEN_IDENTIFIER, "expected column name");
        if (!col_name) break;
        MsToken *col_type = consume(p, MS_TOKEN_IDENTIFIER, "expected column type");
        if (!col_type) break;
        if (!grow_pointer_array(&columns, &col_capacity, count)) break;
        if (!grow_pointer_array(&types, &type_capacity, count)) break;
        columns[count] = copy_token_lexeme(col_name);
        types[count] = copy_token_lexeme(col_type);
        if (!columns[count] || !types[count]) break;
        ++count;
    } while (match(p, MS_TOKEN_COMMA));

    if (!consume(p, MS_TOKEN_RPAREN, "expected ')' after column list")) {
        /* error already recorded */
    }

    stmt.as.create_table.columns = columns;
    stmt.as.create_table.types = types;
    stmt.as.create_table.column_count = count;
    return stmt;
}

static MsStatement parse_insert(Parser *p) {
    MsStatement stmt;
    memset(&stmt, 0, sizeof(stmt));
    stmt.type = MS_STMT_INSERT;

    MsToken *table_name = consume(p, MS_TOKEN_IDENTIFIER, "expected table name after INTO");
    if (!table_name) return stmt;
    stmt.as.insert.table_name = copy_token_lexeme(table_name);
    if (!stmt.as.insert.table_name) return stmt;

    if (!consume(p, MS_TOKEN_VALUES, "expected VALUES keyword")) return stmt;
    if (!consume(p, MS_TOKEN_LPAREN, "expected '(' after VALUES")) return stmt;

    size_t capacity = 0;
    const char **values = NULL;
    size_t count = 0;

    do {
        MsToken *value = consume(p, MS_TOKEN_IDENTIFIER, "expected literal value");
        if (!value) break;
        if (!grow_pointer_array(&values, &capacity, count)) break;
        values[count] = copy_token_lexeme(value);
        if (!values[count]) break;
        ++count;
    } while (match(p, MS_TOKEN_COMMA));

    if (!consume(p, MS_TOKEN_RPAREN, "expected ')' after value list")) {
        /* error already recorded */
    }

    stmt.as.insert.values = values;
    stmt.as.insert.value_count = count;
    return stmt;
}

static MsStatement parse_select(Parser *p) {
    MsStatement stmt;
    memset(&stmt, 0, sizeof(stmt));
    stmt.type = MS_STMT_SELECT;

    if (!consume(p, MS_TOKEN_ASTERISK, "only SELECT * is supported")) return stmt;
    if (!consume(p, MS_TOKEN_FROM, "expected FROM after '*'")) return stmt;
    MsToken *table_name = consume(p, MS_TOKEN_IDENTIFIER, "expected table name after FROM");
    if (!table_name) return stmt;
    stmt.as.select.table_name = copy_token_lexeme(table_name);
    return stmt;
}

static int append_text(char **buffer, size_t *capacity, size_t *length, const char *text) {
    size_t needed = strlen(text);
    if (*length + needed + 1 > *capacity) {
        size_t new_cap = *capacity;
        while (*length + needed + 1 > new_cap) {
            new_cap *= 2;
        }
        char *new_buf = (char *)realloc(*buffer, new_cap);
        if (!new_buf) {
            return 0;
        }
        *buffer = new_buf;
        *capacity = new_cap;
    }
    memcpy(*buffer + *length, text, needed);
    *length += needed;
    (*buffer)[*length] = '\0';
    return 1;
}

static char *render_statement(const MsStatement *stmt) {
    size_t capacity = 128;
    size_t length = 0;
    char *buffer = (char *)malloc(capacity);
    if (!buffer) return NULL;
    buffer[0] = '\0';

    int ok = 1;
    switch (stmt->type) {
        case MS_STMT_CREATE_TABLE:
            ok &= append_text(&buffer, &capacity, &length, "CREATE TABLE ");
            ok &= append_text(&buffer, &capacity, &length, stmt->as.create_table.name ? stmt->as.create_table.name : "<null>");
            ok &= append_text(&buffer, &capacity, &length, " (");
            for (size_t i = 0; i < stmt->as.create_table.column_count && ok; ++i) {
                if (i) ok &= append_text(&buffer, &capacity, &length, ", ");
                ok &= append_text(&buffer, &capacity, &length, stmt->as.create_table.columns[i]);
                ok &= append_text(&buffer, &capacity, &length, " ");
                ok &= append_text(&buffer, &capacity, &length, stmt->as.create_table.types[i]);
            }
            ok &= append_text(&buffer, &capacity, &length, ")");
            break;
        case MS_STMT_INSERT:
            ok &= append_text(&buffer, &capacity, &length, "INSERT INTO ");
            ok &= append_text(&buffer, &capacity, &length, stmt->as.insert.table_name);
            ok &= append_text(&buffer, &capacity, &length, " VALUES (");
            for (size_t i = 0; i < stmt->as.insert.value_count && ok; ++i) {
                if (i) ok &= append_text(&buffer, &capacity, &length, ", ");
                ok &= append_text(&buffer, &capacity, &length, stmt->as.insert.values[i]);
            }
            ok &= append_text(&buffer, &capacity, &length, ")");
            break;
        case MS_STMT_SELECT:
            ok &= append_text(&buffer, &capacity, &length, "SELECT * FROM ");
            ok &= append_text(&buffer, &capacity, &length, stmt->as.select.table_name);
            break;
    }

    if (!ok) {
        free(buffer);
        return NULL;
    }
    return buffer;
}

MsParseResult ms_parse(const char *input) {
    MsParseResult result;
    memset(&result, 0, sizeof(result));

    MsTokenArray tokens = {0};
    if (!ms_lex(input, &tokens)) {
        result.ok = 0;
        result.message = ms_strdup("lexing error");
        ms_token_array_free(&tokens);
        return result;
    }

    Parser parser = {tokens.data, tokens.count, 0, NULL};
    MsStatement stmt;
    memset(&stmt, 0, sizeof(stmt));

    if (match(&parser, MS_TOKEN_CREATE)) {
        if (!consume(&parser, MS_TOKEN_TABLE, "expected TABLE keyword")) goto parse_fail;
        stmt = parse_create_table(&parser);
    } else if (match(&parser, MS_TOKEN_INSERT)) {
        if (!consume(&parser, MS_TOKEN_INTO, "expected INTO keyword")) goto parse_fail;
        stmt = parse_insert(&parser);
    } else if (match(&parser, MS_TOKEN_SELECT)) {
        stmt = parse_select(&parser);
    } else {
        parser.error = ms_strdup("unsupported statement");
        goto parse_fail;
    }

    if (parser.error) goto parse_fail;

    if (match(&parser, MS_TOKEN_SEMICOLON)) {
        /* optional terminator */
    }

    if (current(&parser)->type != MS_TOKEN_EOF) {
        parser.error = ms_strdup("unexpected tokens after statement");
        goto parse_fail;
    }

    result.statement = stmt;
    result.message = render_statement(&stmt);
    result.ok = 1;
    ms_token_array_free(&tokens);
    free(parser.error);
    return result;

parse_fail:
    result.ok = 0;
    result.message = parser.error ? parser.error : ms_strdup("parse error");
    parser.error = NULL;
    ms_free_statement(&stmt);
    ms_token_array_free(&tokens);
    return result;
}

void ms_free_statement(MsStatement *stmt) {
    if (!stmt) return;
    switch (stmt->type) {
        case MS_STMT_CREATE_TABLE:
            free((char *)stmt->as.create_table.name);
            for (size_t i = 0; i < stmt->as.create_table.column_count; ++i) {
                free((char *)stmt->as.create_table.columns[i]);
                free((char *)stmt->as.create_table.types[i]);
            }
            free((void *)stmt->as.create_table.columns);
            free((void *)stmt->as.create_table.types);
            break;
        case MS_STMT_INSERT:
            free((char *)stmt->as.insert.table_name);
            for (size_t i = 0; i < stmt->as.insert.value_count; ++i) {
                free((char *)stmt->as.insert.values[i]);
            }
            free((void *)stmt->as.insert.values);
            break;
        case MS_STMT_SELECT:
            free((char *)stmt->as.select.table_name);
            break;
    }
    memset(stmt, 0, sizeof(*stmt));
}

