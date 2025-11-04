#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ms_database.h"
#include "ms_parser.h"
#include "ms_vm.h"

static void trim(char *line) {
    if (!line) return;
    size_t len = strlen(line);
    while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r' || line[len - 1] == ' ' || line[len - 1] == '\t')) {
        line[--len] = '\0';
    }
    size_t start = 0;
    while (line[start] == ' ' || line[start] == '\t') {
        ++start;
    }
    if (start > 0) {
        memmove(line, line + start, len - start + 1);
    }
}

int main(void) {
    MsDatabase db;
    ms_db_init(&db);

    char *line = NULL;
    size_t cap = 0;

    printf("MiniSQLite> ");
    while (getline(&line, &cap, stdin) != -1) {
        trim(line);
        if (line[0] == '\0') {
            printf("MiniSQLite> ");
            continue;
        }
        if (strcmp(line, ".exit") == 0) {
            break;
        }

        MsParseResult result = ms_parse(line);
        if (!result.ok) {
            fprintf(stderr, "[parser] error: %s\n", result.message ? result.message : "unknown");
            free(result.message);
            printf("MiniSQLite> ");
            continue;
        }

        printf("[parser] statement: %s\n", result.message ? result.message : "<unknown>");
        free(result.message);

        if (!ms_execute(&db, &result.statement)) {
            fprintf(stderr, "[exec] execution failed\n");
        }

        ms_free_statement(&result.statement);
        printf("MiniSQLite> ");
    }

    free(line);
    ms_db_destroy(&db);
    printf("\n");
    return 0;
}

